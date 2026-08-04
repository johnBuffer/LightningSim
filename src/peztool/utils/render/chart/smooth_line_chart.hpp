#pragma once
#include <SFML/Graphics.hpp>

#include <iostream>
#include <string_view>
#include <vector>

#include "../../math.hpp"
#include "../../racc.hpp"
#include "../../vec.hpp"

namespace pez
{
/// Alpha depends only on absolute chart height (same Y => same alpha).
struct SmoothLineChartAreaShader
{
    static sf::Shader* get(float const chart_height)
    {
        static SmoothLineChartAreaShader instance;
        if (!instance.ok) {
            return nullptr;
        }
        instance.shader.setUniform("u_height", chart_height);
        return &instance.shader;
    }

private:
    SmoothLineChartAreaShader()
    {
        ok = shader.loadFromMemory(s_vertex, s_fragment);
        if (!ok) {
            std::cout << "ERROR: Failed to load SmoothLineChart area shader.\n";
        }
    }

    sf::Shader shader;
    bool       ok = false;

    static constexpr std::string_view s_vertex = R"(
    varying float v_local_y;
    varying vec4  v_color;

    void main()
    {
        gl_Position = gl_ModelViewProjectionMatrix * gl_Vertex;
        v_local_y = gl_Vertex.y;
        v_color   = gl_Color;
    })";

    static constexpr std::string_view s_fragment = R"(
    uniform float u_height;

    varying float v_local_y;
    varying vec4  v_color;

    void main()
    {
        // y grows downward; height ratio is 1 at the top, 0 at the bottom.
        float t = (u_height > 1e-5) ? clamp(1.0 - v_local_y / u_height, 0.0, 1.0) : 0.0;
        gl_FragColor = vec4(v_color.rgb, v_color.a * t);
    })";
};

struct SmoothLineChart final : public sf::Drawable, public sf::Transformable
{
    RAccBase<float> values;
    Vec2f           extremes;
    sf::Vector2f    size;
    sf::VertexArray va_area;
    sf::VertexArray va_line;

    uint32_t total_value_count = 0;

    sf::Color color;

    float    line_thickness      = 2.0f;
    float    area_alpha          = 80.0f / 255.0f;
    uint32_t samples_per_segment = 6;

    bool draw_area = true;
    bool draw_line = true;

    explicit
    SmoothLineChart(sf::Vector2f const size_ = {})
        : values(100)
        , size{size_}
        , va_area{sf::PrimitiveType::TriangleStrip}
        , va_line{sf::PrimitiveType::TriangleStrip}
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

    void setSize(Vec2f const size_)
    {
        size = size_;
    }

    void clear()
    {
        values.clear();
        va_line.clear();
        va_area.clear();
        total_value_count = 0;
        extremes = {0.0f, 0.0f};
    }

    void addValue(float const new_value, bool const skip_geometry_update)
    {
        ++total_value_count;

        values.add(new_value);
        recomputeExtremes();

        if (!skip_geometry_update) {
            updateGeometry();
        }
    }

    void draw(sf::RenderTarget& target, sf::RenderStates states) const override
    {
        states.transform *= getTransform();

        if (draw_area) {
            sf::RenderStates area_states = states;
            if (auto* shader = SmoothLineChartAreaShader::get(size.y)) {
                area_states.shader = shader;
            }
            target.draw(va_area, area_states);
        }

        if (draw_line) {
            target.draw(va_line, states);
        }
    }

    void updateGeometry()
    {
        uint32_t const count = values.getCount();
        if (count == 0) {
            va_area.clear();
            va_line.clear();
            return;
        }

        std::vector<Vec2f> control_points;
        control_points.reserve(count);

        float const dx = (count > 1) ? size.x / float(count - 1) : 0.0f;
        values.foreach([&](uint32_t i, float v) {
            control_points.push_back({static_cast<float>(i) * dx, getScaledY(v)});
        });

        std::vector<Vec2f> path;
        sampleCatmullRom(control_points, path);

        float const baseline_y = getScaledY(0.0f);
        sf::Color const area_color{
            color.r,
            color.g,
            color.b,
            static_cast<uint8_t>(std::clamp(area_alpha, 0.0f, 1.0f) * 255.0f)
        };

        va_area.resize(2 * path.size());
        for (uint32_t i{0}; i < path.size(); ++i) {
            va_area[2 * i].position     = path[i];
            va_area[2 * i].color        = area_color;
            va_area[2 * i + 1].position = {path[i].x, baseline_y};
            va_area[2 * i + 1].color    = area_color;
        }

        if (!draw_line || path.size() < 2) {
            va_line.clear();
            return;
        }

        buildStroke(path);
    }

    [[nodiscard]]
    uint32_t getGlobalValueIndex(uint32_t const data_buffer_idx) const
    {
        return data_buffer_idx + ((total_value_count < values.max_values_count) ? 0 : (total_value_count - values.max_values_count));
    }

    [[nodiscard]]
    float getScaledY(float const y) const
    {
        float const width        = extremes.y - extremes.x;
        float const normalized_y = (width != 0.0f) ? (y - extremes.x) / width : 0.5f;
        float const scaled_y     = normalized_y * size.y;
        return size.y - scaled_y;
    }

    void setColor(sf::Color const c)
    {
        color = c;
    }

private:
    void recomputeExtremes()
    {
        uint32_t const count = values.getCount();
        if (count == 0) {
            extremes = {0.0f, 0.0f};
            return;
        }

        float min_v = values.getValue(0);
        float max_v = min_v;
        values.foreach([&](uint32_t, float const v) {
            min_v = std::min(min_v, v);
            max_v = std::max(max_v, v);
        });

        // Always include zero in the domain.
        min_v = std::min(min_v, 0.0f);
        max_v = std::max(max_v, 0.0f);

        if (min_v == max_v) {
            extremes = {-1.0f, 1.0f};
            return;
        }

        extremes = {min_v, max_v};
    }

    [[nodiscard]]
    static Vec2f catmullRom(Vec2f const& p0, Vec2f const& p1, Vec2f const& p2, Vec2f const& p3, float const t)
    {
        float const t2 = t * t;
        float const t3 = t2 * t;

        return 0.5f * (
            2.0f * p1
            + (-p0 + p2) * t
            + (2.0f * p0 - 5.0f * p1 + 4.0f * p2 - p3) * t2
            + (-p0 + 3.0f * p1 - 3.0f * p2 + p3) * t3
        );
    }

    void sampleCatmullRom(std::vector<Vec2f> const& control_points, std::vector<Vec2f>& path) const
    {
        path.clear();

        uint32_t const count = static_cast<uint32_t>(control_points.size());
        if (count == 0) {
            return;
        }
        if (count == 1) {
            path.push_back(control_points[0]);
            return;
        }

        uint32_t const samples = std::max(1u, samples_per_segment);
        path.reserve((count - 1) * samples + 1);

        auto const at = [&](int32_t i) -> Vec2f const& {
            return control_points[static_cast<uint32_t>(std::clamp(i, 0, static_cast<int32_t>(count) - 1))];
        };

        for (uint32_t segment{0}; segment + 1 < count; ++segment) {
            Vec2f const& p0 = at(static_cast<int32_t>(segment) - 1);
            Vec2f const& p1 = at(static_cast<int32_t>(segment));
            Vec2f const& p2 = at(static_cast<int32_t>(segment) + 1);
            Vec2f const& p3 = at(static_cast<int32_t>(segment) + 2);

            for (uint32_t s{0}; s < samples; ++s) {
                float const t = float(s) / float(samples);
                path.push_back(catmullRom(p0, p1, p2, p3, t));
            }
        }

        path.push_back(control_points.back());
    }

    [[nodiscard]]
    static Vec2f pathTangent(std::vector<Vec2f> const& path, uint32_t const i)
    {
        if (i == 0) {
            return path[1] - path[0];
        }
        if (i + 1 >= path.size()) {
            return path[i] - path[i - 1];
        }
        return path[i + 1] - path[i - 1];
    }

    void buildStroke(std::vector<Vec2f> const& path)
    {
        uint32_t const count = static_cast<uint32_t>(path.size());
        va_line.resize(2 * count);

        Vec2f last_n{};
        bool  has_last_n = false;

        for (uint32_t i{0}; i < count; ++i) {
            Vec2f tangent = pathTangent(path, i);
            float const len2 = pez::length2(tangent);

            Vec2f n;
            if (len2 < 1.0e-12f) {
                n = has_last_n ? last_n : Vec2f{0.0f, 1.0f};
            } else {
                n = pez::normalize(pez::normal(pez::normalize(tangent)));
                if (has_last_n && pez::dot(n, last_n) < 0.0f) {
                    n = -n;
                }
            }

            va_line[2 * i].position     = path[i] + n * line_thickness;
            va_line[2 * i].color        = color;
            va_line[2 * i + 1].position = path[i] - n * line_thickness;
            va_line[2 * i + 1].color    = color;

            last_n     = n;
            has_last_n = true;
        }
    }
};
}
