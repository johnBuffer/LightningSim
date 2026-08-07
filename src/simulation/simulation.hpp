#pragma once
#include <algorithm>
#include <cmath>

#include "./cell.hpp"
#include "peztool/utils/grid.hpp"
#include "peztool/utils/number_generator.hpp"


struct Simulation
{
    /// Poisson/Laplace relaxation steps per frame
    static int32_t constexpr potential_iterations = 8;
    /// How strongly |E| biases ionization probability
    static float constexpr growth_eta = 1.5f;
    /// Rate scale: P_ionize = 1 - exp(-rate * excess^eta)
    static float constexpr ionization_rate = 2.0f;
    /// Per-step chance scale to recombine when |E| is below breakdown
    static float constexpr deionization_rate = 0.02f;
    /// Minimum |E| for breakdown
    static float constexpr breakdown_threshold = 0.02f;
    /// Conductivity assigned to an established leader channel
    static float constexpr leader_conductivity = 1.0f;
    /// Conductivity above which a cell belongs to the leader
    static float constexpr leader_threshold = 0.5f;
    static float constexpr cloud_potential  = -1.0f;
    static float constexpr ground_potential = 1.0f;
    /// Normalized electrical/thermal material constants
    static float constexpr air_conductivity         = 1.0e-8f;
    static float constexpr volumetric_heat_capacity = 1.0e-8f;
    static float constexpr cooling_time             = 0.35f;
    static float constexpr max_temperature          = 40000.0f;
    static float constexpr max_charge_density       = 10.0f;
    static int32_t constexpr electrical_substeps    = 4;
    /// Frames of full cloud-ground voltage after attachment before discharge
    static int32_t constexpr strike_hold_frames = 40;
    /// How fast electrode potentials collapse after the hold (return-stroke pulse)
    static float constexpr electrode_discharge_time = 0.08f;

    pez::Grid<AirCell>              grid;
    pez::RealNumberGenerator<float> rng;
    /// Counts frames since attachment; 0 when no cloud-ground bridge
    int32_t strike_frames = 0;

    explicit Simulation(Vec2i const size)
        : grid{size.x, size.y}
    {
        grid.forEachCell([](int32_t, int32_t, AirCell& cell) {
            cell.breakdown_field        = breakdown_threshold;
            cell.curr_data.conductivity = air_conductivity;
            cell.next_data              = cell.curr_data;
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
        float const safe_dt  = std::clamp(dt, 0.0f, 0.05f);
        bool const  attached = isAttached();

        if (!attached) {
            strike_frames = 0;
            restoreElectrodes();
        } else {
            ++strike_frames;
            if (strike_frames > strike_hold_frames) {
                dischargeElectrodes(safe_dt);
            }
        }

        solvePotential();
        computeField();
        updateIonization();

        /*float const electrical_dt =
            safe_dt / static_cast<float>(electrical_substeps);
        for (int32_t step = 0; step < electrical_substeps; ++step) {
            transferCurrentAndHeat(electrical_dt);
            relaxTemperature(electrical_dt);
            solvePotential();
            computeField();
            }*/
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
                    AirCell const& neighbor    = grid.get(x - 1, y);
                    float const    conductance = edgeConductance(cell, neighbor);
                    weighted_potential += conductance * neighbor.curr_data.potential;
                    total_conductance += conductance;
                }
                if (x + 1 < grid.width) {
                    AirCell const& neighbor    = grid.get(x + 1, y);
                    float const    conductance = edgeConductance(cell, neighbor);
                    weighted_potential += conductance * neighbor.curr_data.potential;
                    total_conductance += conductance;
                }
                if (y > 0) {
                    AirCell const& neighbor    = grid.get(x, y - 1);
                    float const    conductance = edgeConductance(cell, neighbor);
                    weighted_potential += conductance * neighbor.curr_data.potential;
                    total_conductance += conductance;
                }
                if (y + 1 < grid.height) {
                    AirCell const& neighbor    = grid.get(x, y + 1);
                    float const    conductance = edgeConductance(cell, neighbor);
                    weighted_potential += conductance * neighbor.curr_data.potential;
                    total_conductance += conductance;
                }

                if (total_conductance > 0.0f) {
                    // Scaling the source by baseline air conductivity preserves
                    // the previous normalized Poisson term in ordinary air.
                    cell.next_data.potential = (weighted_potential + cell.curr_data.charge_density * air_conductivity) / total_conductance;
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

    static float edgeConductance(AirCell const& first, AirCell const& second)
    {
        float const conductivity_sum = first.curr_data.conductivity + second.curr_data.conductivity;
        if (conductivity_sum <= 0.0f) {
            return 0.0f;
        }
        return 2.0f * first.curr_data.conductivity * second.curr_data.conductivity / conductivity_sum;
    }

    void transferCurrentAndHeat(float const dt)
    {
        grid.forEachCell([](int32_t, int32_t, AirCell& cell) {
            cell.next_data = cell.curr_data;
        });

        auto const transfer_edge = [dt](AirCell& first, AirCell& second) {
            CellData const& first_data  = first.curr_data;
            CellData const& second_data = second.curr_data;
            float const     conductance = edgeConductance(first, second);
            if (conductance <= 0.0f) {
                return;
            }
            float const voltage_difference = first_data.potential - second_data.potential;
            float const current            = conductance * voltage_difference;
            float const transferred_charge = current * dt;

            if (!first.infinite_charge) {
                first.next_data.charge_density -= transferred_charge;
            }
            if (!second.infinite_charge) {
                second.next_data.charge_density += transferred_charge;
            }

            // P = I ΔV = G ΔV². Reservoir heating is outside the simulated air,
            // so the modeled cells share all energy deposited on this edge.
            int32_t const heated_cells = static_cast<int32_t>(!first.infinite_charge) + static_cast<int32_t>(!second.infinite_charge);
            if (heated_cells == 0) {
                return;
            }

            float const energy           = conductance * voltage_difference * voltage_difference * dt;
            float const temperature_gain = energy / (volumetric_heat_capacity * static_cast<float>(heated_cells));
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
                cell.next_data.charge_density = std::clamp(cell.next_data.charge_density, -max_charge_density, max_charge_density);
                cell.next_data.temperature    = std::clamp(cell.next_data.temperature, CellData::ambient_temperature, max_temperature);
            }
            std::swap(cell.curr_data, cell.next_data);
        });
    }

    void relaxTemperature(float const dt)
    {
        float const cooling_factor = std::exp(-dt / cooling_time);

        grid.forEachCell([cooling_factor](int32_t, int32_t, AirCell& cell) {
            cell.next_data = cell.curr_data;
            if (cell.infinite_charge) {
                return;
            }

            cell.next_data.temperature = CellData::ambient_temperature + (cell.curr_data.temperature - CellData::ambient_temperature) * cooling_factor;
        });

        grid.forEachCell([](int32_t, int32_t, AirCell& cell) {
            std::swap(cell.curr_data, cell.next_data);
        });
    }

    bool isAttached() const
    {
        // Any conductive air cell neighboring the ground electrode.
        int32_t const ground_y = grid.height - 1;
        for (int32_t x = 0; x < grid.width; ++x) {
            for (int32_t dy = -1; dy <= 1; ++dy) {
                for (int32_t dx = -1; dx <= 1; ++dx) {
                    if (dx == 0 && dy == 0) {
                        continue;
                    }
                    int32_t const nx = x + dx;
                    int32_t const ny = ground_y + dy;
                    if (nx < 0 || nx >= grid.width || ny < 0 || ny >= grid.height) {
                        continue;
                    }

                    AirCell const& neighbor = grid.get(nx, ny);
                    if (!neighbor.infinite_charge && neighbor.curr_data.conductivity >= leader_threshold) {
                        return true;
                    }
                }
            }
        }
        return false;
    }

    void restoreElectrodes()
    {
        for (int32_t x = 0; x < grid.width; ++x) {
            AirCell& cloud                 = grid.get(x, 0);
            cloud.curr_data.potential      = cloud_potential;
            cloud.curr_data.charge_density = -1.0f;
            cloud.next_data                = cloud.curr_data;

            AirCell& ground                 = grid.get(x, grid.height - 1);
            ground.curr_data.potential      = ground_potential;
            ground.curr_data.charge_density = 1.0f;
            ground.next_data                = ground.curr_data;
        }
    }

    void dischargeElectrodes(float const dt)
    {
        float const factor = std::exp(-dt / electrode_discharge_time);
        for (int32_t x = 0; x < grid.width; ++x) {
            AirCell& cloud = grid.get(x, 0);
            cloud.curr_data.potential *= factor;
            cloud.next_data = cloud.curr_data;

            AirCell& ground = grid.get(x, grid.height - 1);
            ground.curr_data.potential *= factor;
            ground.next_data = ground.curr_data;
        }
    }

    void updateIonization()
    {
        grid.forEachCell([this](int32_t, int32_t, AirCell& cell) {
            if (cell.infinite_charge) {
                return;
            }

            Vec2f const& field     = cell.curr_data.electric_field;
            float const  magnitude = std::sqrt(field.x * field.x + field.y * field.y);

            if (magnitude > cell.breakdown_field) {
                float const excess      = magnitude - cell.breakdown_field;
                float const probability = 1.0f - std::exp(-ionization_rate * std::pow(excess, growth_eta));
                if (rng.proba(probability)) {
                    cell.curr_data.conductivity = leader_conductivity;
                }
            } else if (cell.curr_data.conductivity > air_conductivity) {
                float const probability = 1.0f - std::exp(-deionization_rate);
                if (rng.get() < probability) {
                    cell.curr_data.conductivity = air_conductivity;
                }
            }
        });
    }
};
