#pragma once
#include "peztool/utils/render/card/card.hpp"
#include "./widget.hpp"

namespace ui
{
struct SimpleCard : Widget
{
    using Ptr = std::shared_ptr<SimpleCard>;

    pez::Card card;

    SimpleCard(Size const& width, Size const& height, float const padding_ = 0.0f)
        : Widget{width, height, padding_}
    {

    }

    void onDraw(sf::RenderTarget& target, sf::RenderStates const states) const override
    {
        target.draw(card, states);
    }

    void onLayoutResize(Vec2f const size) override
    {
        card.setSize(size);
    }
};
}
