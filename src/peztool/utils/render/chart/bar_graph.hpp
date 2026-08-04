#pragma once
#include <SFML/Graphics.hpp>

#include "../../racc.hpp"


namespace pez
{
struct BarGraph final : public sf::Drawable, public sf::Transformable
{
    // Data
    RAccBase<float> values;
    Vec2f           extremes      = {};
    uint32_t        total_value_count = 0;

    // Geometry
    QuadVertexArray va_bar;
    QuadVertexArray va_lines;

    Vec2f size          = {};
    Vec2f position      = {};
    float space_x       = 1.0f;
    float header_height = 4.0f;

    // Color
    sf::Color color;

    BarGraph() = default;

    explicit
    BarGraph(Vec2f const size_)
        : values(100)
        , size{size_}
        , color{sf::Color::Red}
    {}

    [[nodiscard]]
    Vec2i getRangeIndexes() const
    {
        if (total_value_count > values.max_values_count) {
            return {static_cast<int32_t>(total_value_count - values.max_values_count), static_cast<int32_t>(total_value_count)};
        }
        return {0, static_cast<int32_t>(total_value_count)};
    }

    void draw(sf::RenderTarget& target, sf::RenderStates states) const override
    {
        states.texture = nullptr;
        states.transform *= getTransform();
        target.draw(va_bar, states);
        target.draw(va_lines, states);
    }

    void addValue(float const value, bool const skip_geometry_update = false)
    {
        ++total_value_count;
        values.add(value);
        extremes = {std::min(extremes.x, value), std::max(extremes.y, value)};
        updateGeometry();
    }

    void updateGeometry()
    {
        uint32_t const slice_count = values.getCount();
        if (slice_count == 0)
        {
            va_bar.clear();
            va_lines.clear();
            return;
        }

        // Compute width
        float const available_width = size.x - static_cast<float>(slice_count - 1) * space_x;
        float const bar_width       = available_width / static_cast<float>(slice_count);

        // Remap values from [min, max] to [size.y, 0].
        float const value_range = extremes.y - extremes.x;
        float const height_coef = (value_range > 0.0f) ? (size.y / value_range) : 0.0f;
        auto const  toY         = [&](float const value) {
            if (height_coef == 0.0f) return size.y;
            return size.y - (value - extremes.x) * height_coef;
        };
        float const zero_y = toY(0.0f);

        // Update array sizes
        va_bar.resize(slice_count);
        va_lines.resize(slice_count);

        // Update geometry
        sf::Color const color_transparent = setAlpha(color, 50);
        values.foreach([&](uint32_t const i, float const v) {
            float const x = static_cast<float>(i) * (bar_width + space_x);
            float const y = toY(v);

            va_bar.setVertex0Position(i, {x            , zero_y});
            va_bar.setVertex1Position(i, {x            ,      y});
            va_bar.setVertex2Position(i, {x + bar_width,      y});
            va_bar.setVertex3Position(i, {x + bar_width, zero_y});

            va_bar.setQuadColor(i, color_transparent);

            float const bar_height  = std::abs(zero_y - y);
            float const header_size = std::min(header_height, bar_height);
            float const header_dir  = (y < zero_y) ? 1.0f : -1.0f;
            va_lines.setVertex0Position(i, {x            , y + header_dir * header_size});
            va_lines.setVertex1Position(i, {x            ,                            y});
            va_lines.setVertex2Position(i, {x + bar_width,                            y});
            va_lines.setVertex3Position(i, {x + bar_width, y + header_dir * header_size});
            va_lines.setQuadColor(i, color);
        });
    }

    void setColor(sf::Color const color_)
    {
        color = color_;
    }

    void clear()
    {
        values.clear();
        total_value_count = 0;
        extremes = {0.0f, 0.0f};
        va_bar.clear();
        va_lines.clear();
    }

    [[nodiscard]]
    uint32_t getGlobalValueIndex(uint32_t const data_buffer_idx) const
    {
        return data_buffer_idx + ((total_value_count < values.max_values_count) ? 0 : (total_value_count - values.max_values_count));
    }

    [[nodiscard]]
    float getScaledY(float const y) const
    {
        float const width = extremes.y - extremes.x;
        if (width == 0.0f) return size.y + position.y;

        float const normalized_y = (y - extremes.x) / width;
        float const scaled_y     = normalized_y * size.y;
        return size.y - scaled_y + position.y;
    }

    void setSize(Vec2f const size_)
    {
        size = size_;
    }
};
}