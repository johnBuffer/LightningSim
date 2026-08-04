#pragma once
#include "./common.hpp"
#include "./layout.hpp"

namespace ui
{
struct VerticalLayout : AlignedLayout
{
    VerticalLayout()
        : AlignedLayout{Axis::Vertical}
    {
        debug_name = "Vertical Layout";
    }

    VerticalLayout(Size const& width, Size const& height)
        : AlignedLayout{Axis::Vertical, width, height}
    {
        debug_name = "Vertical Layout";
    }

    VerticalLayout(Size const& width, Size const& height, float const padding_, float const spacing_)
        : AlignedLayout{Axis::Vertical, width, height, padding_, spacing_}
    {
        debug_name = "Vertical Layout";
    }

    ~VerticalLayout() override = default;

    void createSlots() override
    {
        Size::Policy const height_mode{getSizePolicy(m_axis)};
        if (height_mode == Size::Policy::Fixed || height_mode == Size::Policy::Stretch) {
            createSlotsFixedOrStretchPolicy();
        } else if (height_mode == Size::Policy::Fit) {
            createSlotsFitPolicy();
        }
        updateSlotsWidth();
    }

    bool computeWidth() override
    {
        auto const max_width = getMaxChildrenSize(Axis::Horizontal);
        if (max_width) {
            size[0].setSize(*max_width + 2.0f * padding);
            return true;
        }
        return false;
    }

    bool computeHeight() override { return computeAlignedSize(); }

    void computeMinWidth() override { size[0].setMinSize(getMaxMinSize(ui::Axis::Horizontal) + 2.0f * padding); }


    void computeMinHeight() override { size[1].setMinSize(getMinAlignSize()); }

private:
    void updateSlotsWidth()
    {
        auto const setWidth = [this](float const width) {
            for (auto& s: slots) {
                s.size.x = width;
            }
        };

        if (getSizePolicy(ui::Axis::Horizontal) == Size::Policy::Fit) {
            auto const max_width = getMaxChildrenSize(ui::Axis::Horizontal);
            if (max_width) {
                setWidth(*max_width);
            } else {
                throw ui::InvalidLayoutException{};
            }
        } else {
            // If the layout is in stretch or fixed mode then it imposes its size on the slots
            setWidth(*getWidth() - 2.0f * padding);
        }
    }
};
}  // namespace ui
