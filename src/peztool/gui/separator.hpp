#pragma once
#include <SFML/Graphics.hpp>

#include "./theme.hpp"
#include "./widget.hpp"

namespace ui
{
struct Separator final : public ui::Widget
{
    using Ptr = std::shared_ptr<Separator>;

    sf::Color color = ui::theme::color_text_mid;

    explicit
    Separator(Size const& width)
        : ui::Widget{width, Size::fixed(1.0f)}
    {}

    void onDraw(sf::RenderTarget& target, sf::RenderStates const states) const override
    {
        sf::RectangleShape separator{{getSize().x, 1.0f}};
        separator.setFillColor(color);
        target.draw(separator, states);
    }
};
}
