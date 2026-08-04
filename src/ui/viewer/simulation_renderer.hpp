#pragma once
#include <algorithm>
#include "SFML/Graphics/RenderTarget.hpp"
#include "peztool/utils/render/quad_vertex_array.hpp"
#include "simulation/simulation.hpp"


struct SimulationRenderer
{
    Simulation const*    simulation = nullptr;
    pez::QuadVertexArray cells_va;

    explicit
    SimulationRenderer(Simulation const& simulation_)
        : simulation{&simulation_}
        , cells_va{static_cast<size_t>(simulation_.grid.width * simulation_.grid.height)}
    {
        auto const& grid = simulation_.grid;
        for (int32_t y = 0; y < grid.height; ++y) {
            for (int32_t x = 0; x < grid.width; ++x) {
                size_t const quad_idx = static_cast<size_t>(y * grid.width + x);
                cells_va.createAlignedRectangle(quad_idx, {1.0f, 1.0f}, {x + 0.5f, y + 0.5f});
            }
        }
        update();
    }

    void update()
    {
        auto const& grid = simulation->grid;
        for (int32_t y = 0; y < grid.height; ++y) {
            for (int32_t x = 0; x < grid.width; ++x) {
                size_t const  quad_idx = static_cast<size_t>(y * grid.width + x);
                Cell const&   cell     = grid.get(x, y);
                cells_va.setQuadColor(quad_idx, cellToColor(cell));
            }
        }
    }

    void render(sf::RenderTarget& target, sf::RenderStates states) const
    {
        target.draw(cells_va.asDrawable(), states);
    }

private:
    sf::Color cellToColor(Cell const& cell) const
    {
        if (cell.conductive && !cell.infinite_charge) {
            // Leader is dim cyan; strike flashes bright yellow-white.
            if (simulation->isStriking()) {
                return sf::Color{255, 255, 220};
            }
            return sf::Color{120, 200, 255};
        }
        return chargeToColor(cell.charge);
    }

    /// Maps normalized charge [-1, 1] to blue / black / red
    static sf::Color chargeToColor(float const charge)
    {
        float const c = std::clamp(charge, -1.0f, 1.0f);
        auto const  to_u8 = [](float const v) {
            return static_cast<uint8_t>(v * 255.0f);
        };
        if (c >= 0.0f) {
            return {to_u8(c), 0, 0};
        }
        return {0, 0, to_u8(-c)};
    }
};
