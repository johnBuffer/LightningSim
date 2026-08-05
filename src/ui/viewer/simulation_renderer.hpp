#pragma once
#include <algorithm>
#include <cmath>
#include "SFML/Graphics/RenderTarget.hpp"
#include "peztool/utils/render/quad_vertex_array.hpp"
#include "simulation/simulation.hpp"


struct SimulationRenderer
{
    /// Scales |E| into a visible segment length (cells are 1x1)
    static float constexpr field_line_scale = 8.0f;
    static float constexpr field_line_max   = 0.45f;

    Simulation const*    simulation = nullptr;
    pez::QuadVertexArray cells_va;
    sf::VertexArray      field_va;

    explicit
    SimulationRenderer(Simulation const& simulation_)
        : simulation{&simulation_}
        , cells_va{static_cast<size_t>(simulation_.grid.width * simulation_.grid.height)}
        , field_va{sf::PrimitiveType::Lines, static_cast<size_t>(simulation_.grid.width * simulation_.grid.height * 2)}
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
                size_t const cell_idx = static_cast<size_t>(y * grid.width + x);
                Cell const&  cell     = grid.get(x, y);
                cells_va.setQuadColor(cell_idx, cellToColor(cell));
                updateFieldLine(cell_idx, x, y, cell);
            }
        }
    }

    void render(sf::RenderTarget& target, sf::RenderStates states) const
    {
        target.draw(cells_va.asDrawable(), states);
        target.draw(field_va, states);
    }

private:
    void updateFieldLine(size_t const cell_idx, int32_t const x, int32_t const y, Cell const& cell)
    {
        size_t const     i0     = cell_idx * 2;
        Vec2f const      center = {x + 0.5f, y + 0.5f};
        float const      mag    = std::sqrt(cell.field.x * cell.field.x + cell.field.y * cell.field.y);

        if (mag < 1.0e-6f) {
            field_va[i0].position     = center;
            field_va[i0 + 1].position = center;
            field_va[i0].color        = sf::Color::Transparent;
            field_va[i0 + 1].color    = sf::Color::Transparent;
            return;
        }

        float const visual_len = std::min(mag * field_line_scale, field_line_max);
        Vec2f const tip        = center + cell.field * (visual_len / mag);
        uint8_t const alpha    = static_cast<uint8_t>(std::clamp(mag * field_line_scale / field_line_max, 0.0f, 1.0f) * 200.0f);
        sf::Color const color{180, 255, 180, alpha};

        field_va[i0].position     = center;
        field_va[i0].color        = color;
        field_va[i0 + 1].position = tip;
        field_va[i0 + 1].color    = color;
    }

    sf::Color cellToColor(Cell const& cell) const
    {
        // Strike flash only; growing leader shows as blue via negative charge.
        if (simulation->isStriking() && cell.conductive && !cell.infinite_charge) {
            return sf::Color{255, 255, 220};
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
