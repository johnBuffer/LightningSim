#pragma once
#include "peztool/utils/grid.hpp"

#include "./cell.hpp"


struct Simulation
{
    pez::Grid<Cell> grid;

    explicit
    Simulation(Vec2i const size)
        : grid{size.x, size.y}
    {
        // Top row: cloud (negative). Bottom row: ground (positive).
        // Both are infinite reservoirs that hold fixed charge.
        for (int32_t x = 0; x < grid.width; ++x) {
            Cell& cloud = grid.get(x, 0);
            cloud.infinite_charge = true;
            cloud.charge          = -1.0f;

            Cell& ground = grid.get(x, grid.height - 1);
            ground.infinite_charge = true;
            ground.charge          = 1.0f;
        }
    }

    void update(float const dt)
    {

    }
};
