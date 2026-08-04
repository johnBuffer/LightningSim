#pragma once
#include "./layout.hpp"

namespace ui
{
struct SimpleLayout : Layout
{
    float padding;

    explicit
    SimpleLayout(Vec2f const size, float const padding_ = 0.0f)
        : padding{padding_}
    {
        setSizePolicy(Size::fixed(size.x), Size::fixed(size.y));
        setMinSize(size);
    }

    explicit
    SimpleLayout(Size const& width, Size const& height, float const padding_ = 0.0f)
        : padding{padding_}
    {
        setSizePolicy(width, height);
    }

    void createSlots() override
    {
        Vec2f const padding_vec{padding, padding};
        for (Layout* layout : children) {
            slots.emplace_back(padding_vec, getFinalSize() - 2.0f * padding_vec, layout);
        }
    }

    bool computeWidth() override
    {
        if (size[0].getPolicy() == Size::Policy::Fit) {
            if (!children.empty()) {
                if (auto const width = children.front()->getWidth()) {
                    size[0].setSize(*width + 2.0f * padding);
                }
            } else {
                size[0].setSize(2.0f * padding);
            }
        }
        return size[0].getSize().has_value();
    }

    bool computeHeight() override
    {
        if (size[1].getPolicy() == Size::Policy::Fit) {
            if (!children.empty()) {
                if (auto const height = children.front()->getHeight()) {
                    size[1].setSize(*height + 2.0f * padding);
                }
            } else {
                size[1].setSize(2.0f * padding);
            }
        }
        return size[1].getSize().has_value();
    }

    void computeMinWidth() override
    {
        if (size[0].getPolicy() == Size::Policy::Stretch) {
            if (!children.empty()) {
                if (auto const width = children.front()->getWidth()) {
                    size[0].setMinSize(*width + 2.0f * padding);
                }
            }
        }
    }

    void computeMinHeight() override
    {
        if (!children.empty()) {
            if (auto const height = children.front()->getHeight()) {
                size[1].setMinSize(*height + 2.0f * padding);
            }
        }
    }
};
}
