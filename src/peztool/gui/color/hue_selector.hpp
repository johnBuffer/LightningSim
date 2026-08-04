#pragma once
#include <functional>
#include "peztool/utils/render/card/card.hpp"
#include "../widget.hpp"


namespace ui
{
struct HueSelector : public ui::Widget
{
    using Ptr = std::shared_ptr<HueSelector>;

    static float constexpr s_selector_outline_thickness{3.0f};

    std::array<sf::Color, 7> base_colors;
    sf::Color       selected_color{sf::Color::White};
    float           selected_ratio{0.0f};
    sf::VertexArray hues;

    std::function<void(sf::Color)> on_select;

    HueSelector(Size const& width, Size const& height)
        : Widget{width, height}
    , hues{sf::PrimitiveType::TriangleStrip, 14}
    {
        base_colors = {
            sf::Color::Red,
            sf::Color::Yellow,
            sf::Color::Green,
            sf::Color::Cyan,
            sf::Color::Blue,
            sf::Color::Magenta,
            sf::Color::Red
        };
    }

    void onDraw(sf::RenderTarget& target, sf::RenderStates states) const override
    {
        states.texture = nullptr;
        target.draw(hues, states);

        Vec2f const size{getSize()};
        Vec2f const window_size{10.0f, size.y - 2.0f * s_selector_outline_thickness};
        Vec2f const selector_size{window_size.x + 2.0f * s_selector_outline_thickness, size.y};
        pez::Card selector{selector_size, s_selector_outline_thickness, sf::Color::White};

        float const max_width = size.x - 2.0f * s_selector_outline_thickness - window_size.x;
        float const current_selector_x = selected_ratio * max_width;

        selector.setPosition({current_selector_x, 0.0f});
        target.draw(selector, states);

        sf::RectangleShape window{window_size};
        window.setFillColor(selected_color);
        window.setPosition({current_selector_x + s_selector_outline_thickness, s_selector_outline_thickness});
        target.draw(window, states);
    }

    bool onClick(sf::Mouse::Button const button, Vec2f const pos) override
    {
        if (button == sf::Mouse::Button::Left) {
            updateSelected(pos.x / getSize().x);
        }
        return true;
    }

    void onMouseMove(Vec2f const pos) override
    {
        if (isClicked()) {
            updateSelected(pos.x / getSize().x);
        }
    }

    void onLayoutResize(Vec2f const size) override
    {
        updateGeometry();
    }

    void updateSelected(float const ratio)
    {
        selected_ratio = std::clamp(ratio, 0.0f, 0.99f);
        float const     color_div = selected_ratio * static_cast<float>(base_colors.size() - 1);
        auto const      color_index = static_cast<uint32_t>(color_div);
        sf::Color const color_1 = base_colors[color_index];
        sf::Color const color_2 = base_colors[color_index + 1];
        float const     interpolation_ratio = color_div - static_cast<float>(color_index);
        selected_color = pez::getMix(color_1, color_2, interpolation_ratio);
        if (on_select) {
            on_select(selected_color);
        }
    }

private:
    void updateGeometry()
    {
        Vec2f const size{getSize()};
        const float hue_length = (size.x - 2.0f * s_selector_outline_thickness) / static_cast<float>(base_colors.size() - 1);
        int32_t i = 0;
        for (sf::Color const c : base_colors) {
            hues[2 * i + 0].position = {s_selector_outline_thickness + static_cast<float>(i) * hue_length, s_selector_outline_thickness};
            hues[2 * i + 1].position = {s_selector_outline_thickness + static_cast<float>(i) * hue_length, size.y - s_selector_outline_thickness};
            hues[2 * i + 0].color = c;
            hues[2 * i + 1].color = c;
            ++i;
        }
    }
};
}