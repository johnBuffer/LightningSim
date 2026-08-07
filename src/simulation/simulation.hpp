#pragma once
#include <algorithm>
#include <cmath>
#include <vector>

#include "./cell.hpp"
#include "peztool/utils/grid.hpp"
#include "peztool/utils/number_generator.hpp"


struct Simulation
{
    /// Poisson/Laplace relaxation steps per frame
    static int32_t constexpr potential_iterations = 30;
    /// How strongly |E| biases leader growth
    static float constexpr growth_eta = 1.5f;
    /// Minimum |E| to consider a neighbor for breakdown
    static float constexpr breakdown_threshold = 0.02f;
    /// Conductivity assigned to an established leader channel
    static float constexpr leader_conductivity = 1.0f;
    /// Conductivity above which a cell belongs to the leader
    static float constexpr leader_threshold = 0.5f;
    static float constexpr cloud_potential  = -1.0f;
    static float constexpr ground_potential = 1.0f;
    /// Normalized electrical/thermal material constants
    static float constexpr air_conductivity = 1.0e-8f;
    static float constexpr volumetric_heat_capacity = 1.0e-8f;
    static float constexpr cooling_time = 0.35f;
    static float constexpr conductivity_decay_time = 5.0f;
    static float constexpr max_temperature = 40000.0f;
    static float constexpr max_charge_density = 10.0f;
    static int32_t constexpr electrical_substeps = 4;
    /// Leader steps attempted per update
    static int32_t constexpr growths_per_update = 1;
    /// Frames to hold the bright flash after a strike
    static int32_t constexpr strike_hold_frames = 40;
    /// Weak charge bleed from electrodes into adjacent air
    static float constexpr charge_inject_rate = 0.15f;

    pez::Grid<AirCell>              grid;
    pez::RealNumberGenerator<float> rng;

    explicit Simulation(Vec2i const size)
        : grid{size.x, size.y}
    {
        grid.forEachCell([](int32_t, int32_t, AirCell& cell) {
            cell.breakdown_field = breakdown_threshold;
            cell.curr_data.conductivity = air_conductivity;
            cell.next_data = cell.curr_data;
        });

        // Top row: cloud (negative). Bottom row: ground (positive).
        // Both are infinite reservoirs and fixed-potential electrodes.
        for (int32_t x = 0; x < grid.width; ++x) {
            AirCell& cloud                 = grid.get(x, 0);
            cloud.infinite_charge          = true;
            cloud.curr_data.charge_density = -1.0f;
            cloud.curr_data.potential      = cloud_potential;
            cloud.curr_data.conductivity   = leader_conductivity;
            cloud.next_data                = cloud.curr_data;

            AirCell& ground                 = grid.get(x, grid.height - 1);
            ground.infinite_charge          = true;
            ground.curr_data.charge_density = 1.0f;
            ground.curr_data.potential      = ground_potential;
            ground.curr_data.conductivity   = leader_conductivity;
            ground.next_data                = ground.curr_data;
        }
    }

    void update(float const dt)
    {
        solvePotential();
        computeField();

        for (int32_t growth = 0; growth < growths_per_update; ++growth) {
            if (!growLeader()) {
                break;
            }
            // The new conductive geometry changes both potential and field.
            solvePotential();
            computeField();
        }

        float const safe_dt = std::clamp(dt, 0.0f, 0.05f);
        float const electrical_dt =
            safe_dt / static_cast<float>(electrical_substeps);
        for (int32_t step = 0; step < electrical_substeps; ++step) {
            transferCurrentAndHeat(electrical_dt);
            relaxMaterial(electrical_dt);
            solvePotential();
            computeField();
        }
    }

private:
    void solvePotential()
    {
        // Conductivity-weighted Jacobi solve. An open leader relaxes toward the
        // cloud potential; after attachment, voltage drops along the channel.
        for (int32_t iter = 0; iter < potential_iterations; ++iter) {
            grid.forEachCell([this](int32_t x, int32_t y, AirCell& cell) {
                cell.next_data = cell.curr_data;
                if (cell.infinite_charge) {
                    return;
                }

                float weighted_potential = 0.0f;
                float total_conductance  = 0.0f;

                if (x > 0) {
                    AirCell const& neighbor = grid.get(x - 1, y);
                    float const conductance = edgeConductance(cell, neighbor);
                    weighted_potential +=
                        conductance * neighbor.curr_data.potential;
                    total_conductance += conductance;
                }
                if (x + 1 < grid.width) {
                    AirCell const& neighbor = grid.get(x + 1, y);
                    float const conductance = edgeConductance(cell, neighbor);
                    weighted_potential +=
                        conductance * neighbor.curr_data.potential;
                    total_conductance += conductance;
                }
                if (y > 0) {
                    AirCell const& neighbor = grid.get(x, y - 1);
                    float const conductance = edgeConductance(cell, neighbor);
                    weighted_potential +=
                        conductance * neighbor.curr_data.potential;
                    total_conductance += conductance;
                }
                if (y + 1 < grid.height) {
                    AirCell const& neighbor = grid.get(x, y + 1);
                    float const conductance = edgeConductance(cell, neighbor);
                    weighted_potential +=
                        conductance * neighbor.curr_data.potential;
                    total_conductance += conductance;
                }

                if (total_conductance > 0.0f) {
                    // Scaling the source by baseline air conductivity preserves
                    // the previous normalized Poisson term in ordinary air.
                    cell.next_data.potential =
                        (weighted_potential +
                         cell.curr_data.charge_density * air_conductivity) /
                        total_conductance;
                }
            });

            grid.forEachCell([](int32_t, int32_t, AirCell& cell) {
                std::swap(cell.curr_data, cell.next_data);
            });
        }
    }

    void computeField()
    {
        grid.forEachCell([this](int32_t x, int32_t y, AirCell& cell) {
            float const left  = grid.get(std::max(x - 1, 0), y).curr_data.potential;
            float const right = grid.get(std::min(x + 1, grid.width - 1), y).curr_data.potential;
            float const up    = grid.get(x, std::max(y - 1, 0)).curr_data.potential;
            float const down  = grid.get(x, std::min(y + 1, grid.height - 1)).curr_data.potential;

            cell.curr_data.electric_field = {
                0.5f * (left - right),
                0.5f * (up - down),
            };
        });
    }

    static float edgeConductance(
        AirCell const& first,
        AirCell const& second
    )
    {
        float const conductivity_sum =
            first.curr_data.conductivity + second.curr_data.conductivity;
        if (conductivity_sum <= 0.0f) {
            return 0.0f;
        }
        return 2.0f *
            first.curr_data.conductivity *
            second.curr_data.conductivity /
            conductivity_sum;
    }

    void transferCurrentAndHeat(float const dt)
    {
        grid.forEachCell([](int32_t, int32_t, AirCell& cell) {
            cell.next_data = cell.curr_data;
        });

        auto const transfer_edge = [dt](AirCell& first, AirCell& second) {
            CellData const& first_data = first.curr_data;
            CellData const& second_data = second.curr_data;
            float const conductance = edgeConductance(first, second);
            if (conductance <= 0.0f) {
                return;
            }
            float const voltage_difference =
                first_data.potential - second_data.potential;
            float const current = conductance * voltage_difference;
            float const transferred_charge = current * dt;

            if (!first.infinite_charge) {
                first.next_data.charge_density -= transferred_charge;
            }
            if (!second.infinite_charge) {
                second.next_data.charge_density += transferred_charge;
            }

            // P = I ΔV = G ΔV². Reservoir heating is outside the simulated air,
            // so the modeled cells share all energy deposited on this edge.
            int32_t const heated_cells =
                static_cast<int32_t>(!first.infinite_charge) +
                static_cast<int32_t>(!second.infinite_charge);
            if (heated_cells == 0) {
                return;
            }

            float const energy =
                conductance * voltage_difference * voltage_difference * dt;
            float const temperature_gain =
                energy /
                (volumetric_heat_capacity * static_cast<float>(heated_cells));
            if (!first.infinite_charge) {
                first.next_data.temperature += temperature_gain;
            }
            if (!second.infinite_charge) {
                second.next_data.temperature += temperature_gain;
            }
        };

        for (int32_t y = 0; y < grid.height; ++y) {
            for (int32_t x = 0; x < grid.width; ++x) {
                if (x + 1 < grid.width) {
                    transfer_edge(grid.get(x, y), grid.get(x + 1, y));
                }
                if (y + 1 < grid.height) {
                    transfer_edge(grid.get(x, y), grid.get(x, y + 1));
                }
            }
        }

        grid.forEachCell([](int32_t, int32_t, AirCell& cell) {
            if (!cell.infinite_charge) {
                cell.next_data.charge_density = std::clamp(
                    cell.next_data.charge_density,
                    -max_charge_density,
                    max_charge_density
                );
                cell.next_data.temperature = std::clamp(
                    cell.next_data.temperature,
                    CellData::ambient_temperature,
                    max_temperature
                );
            }
            std::swap(cell.curr_data, cell.next_data);
        });
    }

    void relaxMaterial(float const dt)
    {
        float const cooling_factor = std::exp(-dt / cooling_time);
        float const conductivity_factor =
            std::exp(-dt / conductivity_decay_time);

        grid.forEachCell(
            [cooling_factor, conductivity_factor](
                int32_t,
                int32_t,
                AirCell& cell
            ) {
                cell.next_data = cell.curr_data;
                if (cell.infinite_charge) {
                    return;
                }

                cell.next_data.temperature =
                    CellData::ambient_temperature +
                    (cell.curr_data.temperature -
                     CellData::ambient_temperature) *
                        cooling_factor;
                cell.next_data.conductivity =
                    air_conductivity +
                    (cell.curr_data.conductivity - air_conductivity) *
                        conductivity_factor;
            }
        );

        grid.forEachCell([](int32_t, int32_t, AirCell& cell) {
            std::swap(cell.curr_data, cell.next_data);
        });
    }

    bool growLeader()
    {
        struct Candidate
        {
            int32_t x;
            int32_t y;
            float   weight;
        };

        bool leader_exists = false;
        grid.forEachCell([&leader_exists](int32_t, int32_t, AirCell const& cell) {
            if (!cell.infinite_charge && cell.curr_data.conductivity >= leader_threshold) {
                leader_exists = true;
            }
        });

        std::vector<Candidate> candidates;
        float                  total_weight = 0.0f;

        for (int32_t y = 0; y < grid.height; ++y) {
            for (int32_t x = 0; x < grid.width; ++x) {
                AirCell const& cell = grid.get(x, y);
                if (cell.infinite_charge || cell.curr_data.conductivity >= leader_threshold) {
                    continue;
                }

                bool connected = false;
                for (int32_t dy = -1; dy <= 1 && !connected; ++dy) {
                    for (int32_t dx = -1; dx <= 1; ++dx) {
                        if ((dx == 0 && dy == 0) || x + dx < 0 || x + dx >= grid.width || y + dy < 0 || y + dy >= grid.height) {
                            continue;
                        }

                        AirCell const& neighbor = grid.get(x + dx, y + dy);
                        if (leader_exists) {
                            connected = !neighbor.infinite_charge && neighbor.curr_data.conductivity >= leader_threshold;
                        } else {
                            connected = neighbor.infinite_charge && neighbor.curr_data.charge_density < 0.0f;
                        }

                        if (connected) {
                            break;
                        }
                    }
                }

                if (!connected) {
                    continue;
                }

                Vec2f const& field     = cell.curr_data.electric_field;
                float const  magnitude = std::sqrt(field.x * field.x + field.y * field.y);
                float const  excess    = std::max(0.0f, magnitude - cell.breakdown_field);
                if (excess <= 0.0f) {
                    continue;
                }

                float const weight = std::pow(excess, growth_eta);
                candidates.push_back({x, y, weight});
                total_weight += weight;
            }
        }

        if (candidates.empty() || total_weight <= 0.0f) {
            return false;
        }

        float            selection = rng.getUnder(total_weight);
        Candidate const* selected  = &candidates.back();
        for (Candidate const& candidate: candidates) {
            selection -= candidate.weight;
            if (selection <= 0.0f) {
                selected = &candidate;
                break;
            }
        }

        grid.forEachCell([](int32_t, int32_t, AirCell& cell) {
            cell.next_data = cell.curr_data;
        });

        AirCell& selected_cell               = grid.get(selected->x, selected->y);
        selected_cell.next_data.conductivity = leader_conductivity;

        grid.forEachCell([](int32_t, int32_t, AirCell& cell) {
            std::swap(cell.curr_data, cell.next_data);
        });
        return true;
    }
};
