#pragma once
#include "layout/layout.hpp"


namespace ui
{
struct DrawerLayout : Layout
{
    enum class Side
    {
        Top,
        Right,
        Bottom,
        Left
    };

    Side side;

    float const pull_length;

    explicit
    DrawerLayout(Side const side_, float const pull_length_)
        : side{side_}
    , pull_length{pull_length_}
    {
        setSizePolicy(Size::fit(), Size::fit());
    }

    ~DrawerLayout() override = default;

    void createSlots() override
    {
        // The layout expects 2 children: the handle button and the
        if (children.size() != 2) {
            std::cout << "ERROR: the drawer layout should only have 2 children\n";
            return;
        }

        switch (side) {
            case Side::Left:
                createSlotsLeft();
                break;
            case Side::Bottom:
                createSlotsBottom();
                break;
            case Side::Top:
                createSlotsTop();
                break;
            case Side::Right:
                createSlotsRight();
                break;
        }
    }

    bool computeWidth() override
    {
        switch (side) {
            case Side::Right:
            case Side::Left: {
                auto const width = children[0]->getWidth();
                if (width) {
                    setSize(ui::Axis::Horizontal, *width + pull_length);
                    return true;
                }
                break;
            }
            case Side::Top:
            case Side::Bottom: {
                auto const width = children[0]->getWidth();
                if (width) {
                    setSize(ui::Axis::Horizontal, *width);
                    return true;
                }
                break;
            }
        }
        return false;
    }

    bool computeHeight() override
    {
        switch (side) {
            case Side::Left:
            case Side::Right: {
                auto const height = children[0]->getHeight();
                if (height) {
                    setSize(ui::Axis::Vertical, *height);
                    return true;
                }
                break;
            }
            case Side::Top:
            case Side::Bottom: {
                auto const height = children[0]->getHeight();
                if (height) {
                    setSize(ui::Axis::Vertical, *height + pull_length);
                    return true;
                }
                break;
            }
            default: {
                std::cout << "Not implemented\n";
                break;
            }
        }
        return false;
    }

    void computeMinWidth() override
    {
        float const main_width = children.front()->getMinWidth();

        switch (side) {
            case Side::Left:
            case Side::Right:
                size[0].setMinSize(main_width + pull_length);
                break;
            case Side::Top:
            case Side::Bottom:
                size[0].setMinSize(main_width);
                break;
        }
    }

    void computeMinHeight() override
    {
        float const main_height = children.front()->getMinHeight();

        switch (side) {
            case Side::Left:
            case Side::Right:
                size[1].setMinSize(main_height);
                break;
            case Side::Top:
            case Side::Bottom:
                size[1].setMinSize(main_height + pull_length);
                break;
        }
    }

private:
    void createSlotsLeft()
    {
        // Ensure the main layout have a size
        auto const width  = children[0]->getWidth();
        auto const height = children[0]->getHeight();
        if (!width || !height) {
            throw ui::InvalidLayoutException{};
        }
        // Create the main layout's slot
        Vec2f const main_size{*width, *height};
        slots.emplace_back(Vec2f{0.0f, 0.0f}, main_size, children[0]);
        // Add the handle's slot
        slots.emplace_back(Vec2f{main_size.x, 0.0f}, Vec2f{pull_length, main_size.y}, children[1]);
    }

    void createSlotsBottom()
    {
        // Ensure the main layout have a size
        auto const width  = children[0]->getWidth();
        auto const height = children[0]->getHeight();

        if (!width || !height) {
            std::cout << "ERROR: widget has no size\n";
            return;
        }
        // Create the main layout's slot
        Vec2f const main_size{*width, *height};
        slots.emplace_back(Vec2f{0.0f, pull_length}, main_size, children[0]);
        // Add the handle's slot
        slots.emplace_back(Vec2f{0.0f, 0.0f}, Vec2f{main_size.x, pull_length}, children[1]);
    }

    void createSlotsTop()
    {
        // Ensure the main layout have a size
        auto const width  = children[0]->getWidth();
        auto const height = children[0]->getHeight();

        if (!width || !height) {
            std::cout << "ERROR: widget has no size\n";
            return;
        }
        // Create the main layout's slot
        Vec2f const main_size{*width, *height};
        slots.emplace_back(Vec2f{0.0f, 0.0f}, main_size, children[0]);
        // Add the handle's slot
        slots.emplace_back(Vec2f{0.0f, *height}, Vec2f{main_size.x, pull_length}, children[1]);
    }

    void createSlotsRight()
    {
        // Ensure the main layout have a size
        auto const width  = children[0]->getWidth();
        auto const height = children[0]->getHeight();
        if (!width || !height) {
            throw ui::InvalidLayoutException{};
        }
        // Create the main layout's slot
        Vec2f const main_size{*width, *height};
        slots.emplace_back(Vec2f{pull_length, 0.0f}, main_size, children[0]);
        // Add the handle's slot
        slots.emplace_back(Vec2f{0.0f, 0.0f}, Vec2f{pull_length, main_size.y}, children[1]);
    }
};
}
