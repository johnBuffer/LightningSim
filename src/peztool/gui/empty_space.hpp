#pragma once
#include "./widget.hpp"

namespace ui
{
struct EmptySpace final : Widget
{
    using Ptr = std::shared_ptr<EmptySpace>;

    explicit
    EmptySpace(Size const& width, Size const& height)
        : Widget{width, height}
    {}

    void onDraw(sf::RenderTarget& target, sf::RenderStates const states) const override
    {

    }
};
}
