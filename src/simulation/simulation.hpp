#pragma once
#include <algorithm>
#include <cmath>
#include <vector>

#include "peztool/utils/grid.hpp"
#include "peztool/utils/number_generator.hpp"

#include "./cell.hpp"


struct Simulation
{
    /// Poisson/Laplace relaxation steps per frame
    static int32_t constexpr potential_iterations = 30;
    /// How strongly |E| biases leader growth
    static float constexpr growth_eta = 1.5f;
    /// Minimum |E| to consider a neighbor for breakdown
    static float constexpr breakdown_threshold = 0.02f;
    /// Leader steps attempted per update
    static int32_t constexpr growths_per_update = 2;
    /// Frames to hold the bright flash after a strike
    static int32_t constexpr strike_hold_frames = 40;
    /// Weak charge bleed from electrodes into adjacent air
    static float constexpr charge_inject_rate = 0.15f;

    pez::Grid<Cell>                 grid;
    pez::RealNumberGenerator<float> rng;

    [[nodiscard]]
    bool isStriking() const
    {
        return m_strike_timer > 0;
    }

    explicit
    Simulation(Vec2i const size)
        : grid{size.x, size.y}
    {
        // Top row: cloud (negative). Bottom row: ground (positive).
        // Both are infinite reservoirs and fixed-potential electrodes.
        for (int32_t x = 0; x < grid.width; ++x) {
            Cell& cloud = grid.get(x, 0);
            cloud.infinite_charge = true;
            cloud.conductive      = true;
            cloud.charge          = -1.0f;
            cloud.potential       = -1.0f;

            Cell& ground = grid.get(x, grid.height - 1);
            ground.infinite_charge = true;
            ground.conductive      = true;
            ground.charge          = 1.0f;
            ground.potential       = 1.0f;
        }
    }

    void update(float const dt)
    {
        if (m_strike_timer > 0) {
            --m_strike_timer;
            if (m_strike_timer == 0) {
                neutralizeChannel();
                clearChannel();
            }
            return;
        }

        solvePotential();
        computeField();
        injectCharge(dt);

        bool struck = false;
        for (int32_t i = 0; i < growths_per_update; ++i) {
            struck = growLeader() || struck;
        }

        if (struck) {
            // Keep the channel lit; neutralize only when the flash ends.
            m_strike_timer = strike_hold_frames;
        }
    }

private:
    int32_t m_strike_timer = 0;

    void solvePotential()
    {
        // Jacobi-style Laplace solve on free air; conductive cells keep fixed potential.
        for (int32_t iter = 0; iter < potential_iterations; ++iter) {
            for (int32_t y = 0; y < grid.height; ++y) {
                for (int32_t x = 0; x < grid.width; ++x) {
                    Cell& cell = grid.get(x, y);
                    if (cell.conductive) {
                        continue;
                    }

                    float sum   = 0.0f;
                    int   count = 0;
                    if (x > 0) {
                        sum += grid.get(x - 1, y).potential;
                        ++count;
                    }
                    if (x + 1 < grid.width) {
                        sum += grid.get(x + 1, y).potential;
                        ++count;
                    }
                    if (y > 0) {
                        sum += grid.get(x, y - 1).potential;
                        ++count;
                    }
                    if (y + 1 < grid.height) {
                        sum += grid.get(x, y + 1).potential;
                        ++count;
                    }
                    cell.potential = sum / static_cast<float>(count);
                }
            }
        }
    }

    void computeField()
    {
        for (int32_t y = 0; y < grid.height; ++y) {
            for (int32_t x = 0; x < grid.width; ++x) {
                float const left  = grid.get(std::max(x - 1, 0), y).potential;
                float const right = grid.get(std::min(x + 1, grid.width - 1), y).potential;
                float const up    = grid.get(x, std::max(y - 1, 0)).potential;
                float const down  = grid.get(x, std::min(y + 1, grid.height - 1)).potential;

                float const ex = 0.5f * (left - right);
                float const ey = 0.5f * (up - down);
                grid.get(x, y).field = std::sqrt(ex * ex + ey * ey);
            }
        }
    }

    void injectCharge(float const dt)
    {
        // Soft bleed from electrodes so charge coloring shows buildup.
        float const amount = charge_inject_rate * dt;
        for (int32_t y = 1; y < grid.height - 1; ++y) {
            for (int32_t x = 0; x < grid.width; ++x) {
                Cell& cell = grid.get(x, y);
                if (cell.conductive) {
                    continue;
                }

                float inject = 0.0f;
                if (grid.get(x, y - 1).infinite_charge) {
                    inject += grid.get(x, y - 1).charge;
                }
                if (grid.get(x, y + 1).infinite_charge) {
                    inject += grid.get(x, y + 1).charge;
                }
                if (x > 0 && grid.get(x - 1, y).infinite_charge) {
                    inject += grid.get(x - 1, y).charge;
                }
                if (x + 1 < grid.width && grid.get(x + 1, y).infinite_charge) {
                    inject += grid.get(x + 1, y).charge;
                }

                if (inject != 0.0f) {
                    cell.charge = std::clamp(cell.charge + inject * amount, -1.0f, 1.0f);
                }
            }
        }
    }

    /// Grows the negative leader one cell. Returns true if it touched ground.
    bool growLeader()
    {
        struct Candidate
        {
            int32_t x = 0;
            int32_t y = 0;
            float   weight = 0.0f;
        };

        std::vector<Candidate> candidates;
        float                  weight_sum = 0.0f;

        auto const tryAdd = [&](int32_t const x, int32_t const y, Cell const& from) {
            if (x < 0 || x >= grid.width || y < 0 || y >= grid.height) {
                return;
            }
            Cell const& cell = grid.get(x, y);
            if (cell.conductive) {
                return;
            }
            // Only advance from the negative electrode / leader.
            if (from.potential > 0.0f) {
                return;
            }
            float const e = cell.field;
            if (e < breakdown_threshold) {
                return;
            }
            float const w = std::pow(e, growth_eta);
            candidates.push_back({x, y, w});
            weight_sum += w;
        };

        for (int32_t y = 0; y < grid.height; ++y) {
            for (int32_t x = 0; x < grid.width; ++x) {
                Cell const& cell = grid.get(x, y);
                if (!cell.conductive || cell.potential > 0.0f) {
                    continue;
                }
                tryAdd(x - 1, y, cell);
                tryAdd(x + 1, y, cell);
                tryAdd(x, y - 1, cell);
                tryAdd(x, y + 1, cell);
            }
        }

        if (candidates.empty() || weight_sum <= 0.0f) {
            return false;
        }

        float pick = rng.getUnder(weight_sum);
        Candidate const* chosen = &candidates.front();
        for (Candidate const& c : candidates) {
            pick -= c.weight;
            if (pick <= 0.0f) {
                chosen = &c;
                break;
            }
        }

        Cell& cell = grid.get(chosen->x, chosen->y);
        cell.conductive = true;
        cell.potential  = -1.0f;
        cell.charge     = std::clamp(cell.charge - 0.2f, -1.0f, 1.0f);

        // Strike if this cell touches the positive ground electrode.
        auto const touchesGround = [&](int32_t const x, int32_t const y) {
            if (x < 0 || x >= grid.width || y < 0 || y >= grid.height) {
                return false;
            }
            Cell const& n = grid.get(x, y);
            return n.conductive && n.potential > 0.0f;
        };

        return touchesGround(chosen->x - 1, chosen->y)
            || touchesGround(chosen->x + 1, chosen->y)
            || touchesGround(chosen->x, chosen->y - 1)
            || touchesGround(chosen->x, chosen->y + 1);
    }

    void neutralizeChannel()
    {
        for (int32_t y = 1; y < grid.height - 1; ++y) {
            for (int32_t x = 0; x < grid.width; ++x) {
                Cell& cell = grid.get(x, y);
                if (cell.conductive) {
                    cell.charge = 0.0f;
                }
            }
        }
    }

    void clearChannel()
    {
        for (int32_t y = 1; y < grid.height - 1; ++y) {
            for (int32_t x = 0; x < grid.width; ++x) {
                Cell& cell = grid.get(x, y);
                if (cell.conductive) {
                    cell.conductive = false;
                }
            }
        }
    }
};
