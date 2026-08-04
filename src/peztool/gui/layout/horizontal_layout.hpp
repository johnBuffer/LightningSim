#pragma once
#include "./common.hpp"
#include "./layout.hpp"

namespace ui
{
struct HorizontalLayout : AlignedLayout
{
    HorizontalLayout()
        : AlignedLayout{Axis::Horizontal}
    {
        debug_name = "Horizontal Layout";
    }

    HorizontalLayout(Size const& width, Size const& height)
        : AlignedLayout{Axis::Horizontal, width, height}
    {
        debug_name = "Horizontal Layout";
    }

    HorizontalLayout(Size const& width, Size const& height, float const padding_, float const spacing_)
        : AlignedLayout{Axis::Horizontal, width, height, padding_, spacing_}
    {
        debug_name = "Horizontal Layout";
    }

    ~HorizontalLayout() override = default;

    void createSlots() override
    {
        Size::Policy const width_mode{getSizePolicy(m_axis)};
        if (width_mode == Size::Policy::Fixed || width_mode == Size::Policy::Stretch) {
            createSlotsFixedOrStretchPolicy();
        } else if (width_mode == Size::Policy::Fit) {
            createSlotsFitPolicy();
        }
        updateSlotsHeight();
    }

    bool computeWidth() override
    {
        return computeAlignedSize();
    }

    bool computeHeight() override
    {
        auto const max_height = getMaxChildrenSize(ui::Axis::Vertical);
        if (max_height) {
            size[1].setSize(*max_height + 2.0f * padding);
            return true;
        }
        return false;
    }

    void computeMinWidth() override
    {
        size[0].setMinSize(getMinAlignSize());
    }

    void computeMinHeight() override
    {
        size[1].setMinSize(getMaxMinSize(ui::Axis::Vertical) + 2.0f * padding);
    }

private:
    void updateSlotsHeight()
    {
        auto const setSlotsHeight = [this](float const height)
        {
            for (auto& s : slots) {
                s.size.y = height;
            }
        };

        if (getSizePolicy(ui::Axis::Vertical) == Size::Policy::Fit) {
            auto const max_height = getMaxChildrenSize(ui::Axis::Vertical);
            if (max_height) {
                setSlotsHeight(*max_height);
            } else {
                throw ui::InvalidLayoutException{};
            }
        } else {
            setSlotsHeight(*getHeight() - 2.0f * padding);
        }
    }
};
}
