#pragma once
#include "peztool/utils/grid.hpp"

#include "./cell.hpp"


struct Simulation
{
    pez::Grid<Cell> grid;

    explicit
    Simulation(Vec2i const size)
        : grid{size.x, size.y}
    {}

    void update(float const dt)
    {

    }
};
