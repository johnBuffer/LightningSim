#pragma once
#include <functional>
#include "peztool/utils/vec.hpp"
#include "peztool/utils/render/quad_vertex_array.hpp"
#include "peztool/utils/render/card/card_outlined.hpp"
#include "../widget.hpp"


namespace ui
{
struct SaturationSelector : public ui::Widget
{
    using Ptr = std::shared_ptr<SaturationSelector>;

    std::function<void(sf::Color)> on_select;

    pez::QuadVertexArray color_va;
    sf::Color base_color{sf::Color::Red};
    sf::Color current_color{sf::Color::White};
    Vec2f     selected_ratio;

    SaturationSelector(Size const& width, Size const& height)
        : Widget{width, height}
    , color_va{2}
    {}

    void onDraw(sf::RenderTarget& target, sf::RenderStates states) const override
    {
        states.texture = nullptr;
        target.draw(color_va, states);

        float constexpr selection_radius = 14.0f;
        pez::CardOutlined selection_card{2.0f * Vec2f{selection_radius, selection_radius}, selection_radius, 4.0f,  current_color};
        selection_card.setPosition(getSize().componentWiseMul(selected_ratio));
        selection_card.setOrigin({selection_radius, selection_radius});
        selection_card.setBackgroundShadowSize(8.0f);
        selection_card.background.shadow_offset = {0.0f, 4.0f};
        target.draw(selection_card, states);
    }

    void onLayoutResize(Vec2f const) override
    {
        updateGeometry();
    }

    bool onClick(sf::Mouse::Button const, Vec2f const pos) override
    {
        updateSelection(pos, true);
        return true;
    }

    void onMouseMove(Vec2f const pos) override
    {
        if (isClicked()) {
            updateSelection(pos, true);
        }
    }

    void setBaseColor(sf::Color const color, bool const notify)
    {
        base_color = color;
        updateGeometry();
        updateSelectionNormalized(selected_ratio, notify);
    }

    void updateSelection(Vec2f const click_position, bool const notify_change)
    {
        Vec2f const size{getSize()};
        Vec2f const clamped = pez::clamp(click_position, Vec2f{0.0f, 0.0f}, size);
        updateSelectionNormalized(clamped.componentWiseDiv(size), notify_change);
    }

    void updateSelectionNormalized(Vec2f const selection, bool const notify_change)
    {
        selected_ratio = selection;
        sf::Color const light = pez::getMix(sf::Color::White, base_color, selection.x);
        current_color = pez::getMix(light, sf::Color::Black, selection.y);
        if (notify_change && on_select) {
            on_select(current_color);
        }
    }

private:
    void updateGeometry()
    {
        Vec2f const size{getSize()};
        color_va.createAlignedRectangle(0, size, size * 0.5f);
        color_va.createAlignedRectangle(1, size, size * 0.5f);

        color_va.setVertex0Color(0, sf::Color::White);
        color_va.setVertex1Color(0, base_color);
        color_va.setVertex2Color(0, base_color);
        color_va.setVertex3Color(0, sf::Color::White);

        color_va.setVertex0Color(1, sf::Color::Transparent);
        color_va.setVertex1Color(1, sf::Color::Transparent);
        color_va.setVertex2Color(1, sf::Color::Black);
        color_va.setVertex3Color(1, sf::Color::Black);
    }
};
}
