#pragma once
#include "./hue_selector.hpp"
#include "./saturation_selector.hpp"


namespace ui
{
struct ColorPicker : Widget
{
    using Ptr = std::shared_ptr<ColorPicker>;

    SaturationSelector::Ptr saturation_selector;
    HueSelector::Ptr hue_selector;

    std::function<void(sf::Color)> on_pick;

    explicit
    ColorPicker(Size const& width)
    {
        setDebugName("ColorPicker");
        setRoot<VerticalLayout>(width, Size::fit(), 0.0f, theme::element_spacing);
        saturation_selector = createChild<SaturationSelector>(Size::stretch(), Size::fixed(200.0f));
        hue_selector = createChild<HueSelector>(Size::stretch(), Size::fixed(24.0f));

        saturation_selector->on_select = [this](sf::Color const color) {
            if (on_pick) {
                on_pick(color);
            }
        };

        hue_selector->on_select = [this](sf::Color const color) {
            saturation_selector->setBaseColor(color, true);
        };
    }

    void select(float const hue, Vec2f const saturation) const
    {
        hue_selector->updateSelected(hue);
        saturation_selector->updateSelectionNormalized(saturation, true);
    }
};
}
