#pragma once
#include <algorithm>
#include <cmath>

#include "SFML/Graphics/RenderTarget.hpp"
#include "peztool/gapp.hpp"
#include "peztool/utils/render/quad_vertex_array.hpp"
#include "simulation/cell.hpp"
#include "simulation/simulation.hpp"


struct SimulationRenderer
{
    /// Scales |E| into a visible segment length (cells are 1x1)
    static float constexpr field_line_scale = 8.0f;
    static float constexpr field_line_max   = 0.45f;

    Simulation const*    simulation = nullptr;
    sf::Texture const&   field_texture;
    pez::QuadVertexArray cells_va;
    pez::QuadVertexArray field_va;

    explicit SimulationRenderer(Simulation const& simulation_)
        : simulation{&simulation_}
        , field_texture{*pez::GApp::getTexture("field_arrow")}
        , cells_va{static_cast<size_t>(simulation_.grid.width * simulation_.grid.height)}
        , field_va{static_cast<size_t>(simulation_.grid.width * simulation_.grid.height)}
    {
        auto const& grid = simulation_.grid;
        field_va.setAllQuadTexture(field_texture);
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
                size_t const   cell_idx = static_cast<size_t>(y * grid.width + x);
                AirCell const& cell     = grid.get(x, y);
                cells_va.setQuadColor(cell_idx, cellToColor(cell));
                updateFieldLine(cell_idx, x, y, cell);
            }
        }
    }

    void render(sf::RenderTarget& target, sf::RenderStates states) const
    {
        target.draw(cells_va.asDrawable(), states);

        states.texture = &field_texture;
        target.draw(field_va.asDrawable(), states);
    }

private:
    void updateFieldLine(size_t const cell_idx, int32_t const x, int32_t const y, AirCell const& cell)
    {
        Vec2f const  center = {x + 0.5f, y + 0.5f};
        Vec2f const& field  = cell.curr_data.electric_field;
        float const  mag    = std::sqrt(field.x * field.x + field.y * field.y);

        if (mag < 1.0e-6f) {
            field_va.setQuadEmpty(cell_idx);
            return;
        }

        float const     visual_len   = std::min(mag * field_line_scale, field_line_max);
        Vec2f const     direction    = field / mag;
        auto const      texture_size = static_cast<Vec2f>(field_texture.getSize());
        float const     aspect       = texture_size.y / texture_size.x;
        Vec2f const     arrow_center = center + direction * (visual_len * 0.5f);
        uint8_t const   alpha        = static_cast<uint8_t>(std::clamp(mag * field_line_scale / field_line_max, 0.0f, 1.0f) * 200.0f);
        sf::Color const color{180, 255, 180, alpha};

        field_va.createQuad(cell_idx, arrow_center, direction, {visual_len, visual_len * aspect});
        field_va.setQuadColor(cell_idx, color);
    }

    sf::Color cellToColor(AirCell const& cell) const
    {
        CellData const& data = cell.curr_data;
        if (data.temperature > 800.0f) {
            return temperatureToColor(data.temperature);
        }
        return chargeToColor(data.charge_density);
    }

    /// Approximate black-body color and visible intensity from temperature in kelvin.
    static sf::Color temperatureToColor(float const temperature)
    {
        float const kelvin = std::clamp(temperature, 1000.0f, 40000.0f);
        float const t = kelvin / 100.0f;

        float red = 255.0f;
        if (t > 66.0f) {
            red = 329.698727446f * std::pow(t - 60.0f, -0.1332047592f);
        }

        float green = 288.1221695283f * std::pow(t - 60.0f, -0.0755148492f);
        if (t <= 66.0f) {
            green = 99.4708025861f * std::log(t) - 161.1195681661f;
        }

        float blue = 255.0f;
        if (t < 66.0f) {
            blue = t <= 19.0f
                ? 0.0f
                : 138.5177312231f * std::log(t - 10.0f) - 305.0447927307f;
        }

        float const intensity = std::sqrt(std::clamp(
            (temperature - 800.0f) / (30000.0f - 800.0f),
            0.0f,
            1.0f
        ));
        auto const to_u8 = [intensity](float const component) {
            return static_cast<uint8_t>(
                std::clamp(component, 0.0f, 255.0f) * intensity
            );
        };
        return {to_u8(red), to_u8(green), to_u8(blue)};
    }

    /// Maps normalized charge [-1, 1] to blue / black / red
    static sf::Color chargeToColor(float const charge)
    {
        float const c     = std::clamp(charge, -1.0f, 1.0f);
        auto const  to_u8 = [](float const v) {
            return static_cast<uint8_t>(v * 255.0f);
        };
        if (c >= 0.0f) {
            return {to_u8(c), 0, 0};
        }
        return {0, 0, to_u8(-c)};
    }
};
