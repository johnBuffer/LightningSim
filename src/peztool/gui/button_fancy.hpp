#pragma once
#include "peztool/utils/interpolation/standard_interpolated_value.hpp"
#include "./button.hpp"
#include "./theme.hpp"


namespace ui
{
struct ButtonFancy : Button
{
    using Ptr = std::shared_ptr<ButtonFancy>;

    static constexpr float hover_size_increase = ui::theme::element_spacing * 0.5f;

    pez::InterpolatedFloat background_size_offset;

    float background_radius_base{s_radius};

    bool state = false;

    explicit
    ButtonFancy(sf::Font const& font)
        : ButtonFancy{font, ""}
    {
        setDebugName("ButtonFancy");
        background_size_offset.setInterpolation(pez::InterpolationFunction::EaseOutElastic, 1.0f);
        background_size_offset.useRealtime();
    }

    explicit
    ButtonFancy(sf::Font const& font, std::string const& label)
        : Button{theme::color_neutral, label, font}
    {
        text_label->setFillColor({234, 229, 223});
        text_label->setFillColor(sf::Color::White);
        background_size_offset.setInterpolation(pez::InterpolationFunction::EaseOutElastic, 1.0f);
        background_size_offset.useRealtime();
    }

    void setFillColor(sf::Color const color)
    {
        background.setColor(color);
    }

    void onUpdate(float const dt) override
    {
        if (!background_size_offset.isDone()) {
            float const offset = background_size_offset.getCurrentValue();
            background.setSize(getSize() + Vec2f{offset, offset}, true);
            background.setOrigin(background.size * 0.5f);
            background.setCornerRadius(background_radius_base + offset * 0.5f);
        }
    }

    void setOnClickCallback(std::function<void()> const callback) override
    {
        Button::setOnClickCallback([this, callback]() {
            fancyOnClick();
            callback();
        });
    }

    void fancyOnClick()
    {
        background_size_offset.setValueDirect(-hover_size_increase);
        background_size_offset = 0.0f;
    }

    void setCornerRadius(float const radius)
    {
        background_radius_base = radius;
        background.setCornerRadius(radius);
    }

    void onMouseEnter() override
    {
        background_size_offset = hover_size_increase;
    }

    void onMouseExit() override
    {
        background_size_offset = 0.0f;
    }
};
}
