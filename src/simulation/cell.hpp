#pragma once


/// Represents on unit of space in the finite element simulation
struct Cell
{
    /// Whether the charge of this cell can vary
    bool  infinite_charge = false;
    /// Normalized charge in [-1, 1] (negative / positive)
    float charge          = 0.0f;
    /// The temperature in Celsius
    float temperature     = 0.0f;
    /// The humidity percentage
    float humidity        = 0.0f;
};
