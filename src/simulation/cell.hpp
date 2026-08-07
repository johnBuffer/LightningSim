#pragma once
#include "peztool/utils/vec.hpp"

struct CellData
{
    static float constexpr ambient_temperature = 293.15f;

    float charge_density{};
    float potential{};
    Vec2f electric_field{};
    float conductivity{};
    float temperature{ambient_temperature};
};

/// Represents one unit of space in the finite element simulation
struct AirCell
{
    /// Whether the charge of this cell is a fixed reservoir
    bool infinite_charge = false;
    /// The electrical field strength at which the cell ionizes
    float breakdown_field{};
    /// Using two data to allow for 2 passes diffusion
    CellData curr_data;
    CellData next_data;
};
