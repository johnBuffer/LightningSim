#pragma once
#include "peztool/utils/vec.hpp"


/// Represents one unit of space in the finite element simulation
struct Cell
{
    /// Whether the charge of this cell is a fixed reservoir
    bool  infinite_charge = false;
    /// Part of an electrode or discharge channel
    bool  conductive      = false;
    /// Normalized charge in [-1, 1] (negative / positive)
    float charge          = 0.0f;
    /// Electric potential (solved each update)
    float potential       = 0.0f;
    /// Electric field vector E
    Vec2f field           = {};
    /// The temperature in Celsius
    float temperature     = 0.0f;
    /// The humidity percentage
    float humidity        = 0.0f;
};
