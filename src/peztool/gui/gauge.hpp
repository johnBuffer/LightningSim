#pragma once

#include <SFML/Graphics.hpp>
#include "peztool/gui/widget.hpp"
#include "peztool/utils/render/card/card_outlined.hpp"


namespace ui
{
struct Gauge final : Widget
{
    using Ptr = std::shared_ptr<Gauge>;

    float     padding           = 4.0f;
    float     outline_thickness = 4.0f;
    sf::Color color             = sf::Color::White;
    sf::Color outline_color     = theme::color_neutral;

    Vec2f size;

    pez::CardOutlined outline;
    pez::Card         value;

    float ratio = 0.5f;

    explicit
    Gauge(Size const& width, Size const& height, sf::Color const color_)
        : Widget{width, height}
        , color{color_}
    {}

    void onDraw(sf::RenderTarget& target, sf::RenderStates states) const override
    {
        target.draw(outline, states);
        if (value.size.x > 1.0f) {
            target.draw(value, states);
        }
    }

    void setOutlineColor(sf::Color const color_)
    {
        outline_color = color_;
        outline.setOutlineColor(outline_color);
    }

    void setSize(Vec2f const size_)
    {
        size = size_;
        outline = pez::CardOutlined{size, size.y * 0.5f, outline_thickness, pez::setAlpha(theme::background_color_dark, 100)};
        outline.setOutlineColor(outline_color);

        float const total_padding = outline_thickness + padding;
        float const height        = size.y - 2.0f * total_padding;

        value = pez::Card{{0.0f, height}, height * 0.5f, color};
        value.setPosition({total_padding, total_padding});
        value.setShadowSize(8.0f);
        value.shadow_offset = {0.0f, 4.0f};

        setRatio(ratio);
    }

    void setPadding(float const padding_)
    {
        padding = padding_;
        setSize(size);
    }

    void setRatio(float const ratio_)
    {
        float const total_padding = outline_thickness + padding;
        ratio = ratio_;
        value.setWidth(std::clamp(ratio, 0.0f, 1.0f) * (outline.getOutlineSize().x - 2.0f * total_padding));
    }

    void setColor(sf::Color const color_)
    {
        color = color_;
        value.setColor(color);
    }

    void onLayoutResize(Vec2f const size_) override
    {
        setSize(size_);
    }
};
}
