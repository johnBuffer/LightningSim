#pragma once
#include <functional>
#include <iostream>
#include <vector>

#include "./align.hpp"
#include "./constraint.hpp"
#include "./slot.hpp"
#include "constraint.hpp"

namespace ui
{

struct InvalidLayoutException : public std::exception
{
    [[nodiscard]]
    char const* what() const noexcept override
    {
        return "The layout's size cannot be computed";
    }
};

enum class Axis
{
    Horizontal = 0,
    Vertical   = 1
};

/// The Layout struct is responsible for organizing space
struct Layout
{
    bool        leaf        = false;
    bool        initialized = false;
    Vec2f       position    = {};
    Align       alignment   = Align::TopLeft;
    Size        size[2]     = {Size::stretch(), Size::stretch()};
    bool        changed     = false;
    /// Set when the last alignment pass gave this layout a new position,
    /// meaning its subtree must be re-aligned even if its content is unchanged
    bool        moved       = false;
    std::string debug_name  = "Layout";
    Vec2f       last_size   = {};

    /// The callback to call when the layout changes size
    std::function<void()> on_resize_callback;
    std::function<void()> on_move_callback;

    Layout* parent{};
    std::vector<std::unique_ptr<Layout>> owned;
    std::vector<Layout*> children;
    std::vector<Slot>    slots;

    Layout() = default;

    virtual ~Layout() = default;

    /** Initializes slots that will hold the children layouts.
     *  After it has been called, the slots are expected to have a valid size and position
     */
    virtual void createSlots()      = 0;
    virtual bool computeWidth()     = 0;
    virtual bool computeHeight()    = 0;
    virtual void computeMinWidth()  = 0;
    virtual void computeMinHeight() = 0;

    [[nodiscard]]
    float getMinWidth() const
    {
        return size[0].getMinSize();
    }

    [[nodiscard]]
    float getMinHeight() const
    {
        return size[1].getMinSize();
    }

    template<typename TLayout, typename... TArgs>
    TLayout* create(TArgs&&... args)
    {
        std::unique_ptr<TLayout> new_layout = std::make_unique<TLayout>(std::forward<TArgs>(args)...);
        TLayout* const layout_ptr = new_layout.get();
        layout_ptr->parent = this;
        children.push_back(layout_ptr);
        owned.push_back(std::move(new_layout));
        return layout_ptr;
    }

    void setSizePolicy(Axis const axis, Size const& size_)
    {
        size[static_cast<size_t>(axis)] = size_;
    }

    void setSizePolicy(Size const& width, Size const& height)
    {
        size[0] = width;
        size[1] = height;
    }

    void setSizePolicy(Vec2f const size_)
    {
        size[0] = Size::fixed(size_.x);
        size[1] = Size::fixed(size_.y);
        notifyChanged();
    }

    void setSize(Axis const axis, float const value)
    {
        size[static_cast<size_t>(axis)].setSize(value);
    }

    void setSize(Vec2f const size_)
    {
        if (size_.x != size[0].getSize() || size_.y != size[1].getSize()) {
            changed = true;
        }
        size[0].setSize(size_.x);
        size[1].setSize(size_.y);
    }

    void setMinSize(Axis const axis, float const value)
    {
        size[static_cast<size_t>(axis)].setMinSize(value);
    }

    void setMinSize(Vec2f const size_)
    {
        size[0].setMinSize(size_.x);
        size[1].setMinSize(size_.y);
    }

    /// Computes all axes that have a fit policy
    void computeFitSize()
    {
        // First computes children's size
        for (Layout* const l : children) {
            l->computeFitSize();
        }
        computeMinWidth();
        computeMinHeight();
        // Then size of this, which depends on children
        if (getSizePolicy(Axis::Horizontal) == Size::Policy::Fit) {
            computeWidth();
            // If width could not be computed, then there is an issue because it should only depend on children
            if (!getWidth()) {
                throw InvalidLayoutException{};
            }
        }
        if (getSizePolicy(Axis::Vertical) == Size::Policy::Fit) {
            computeHeight();
            // If height could not be computed, then there is an issue because it should only depend on children
            if (!getHeight()) {
                throw InvalidLayoutException{};
            }
        }
    }

    /// Creates slots and computes stretch sizes
    void computeSlots(bool const is_update)
    {
        // If the layout was not initialized, then it needs to call its resize callback once
        bool const force_resize_callback = !initialized;
        // Only create slots in initialization mode
        slots.clear();
        createSlots();
        initialized = true;
        alignChildren(is_update);
        if (getFinalSize() != last_size || force_resize_callback) {
            tryCall(on_resize_callback);
        }
        changed = false;
    }

    void updateLayout()
    {
        if (changed) {
            updateFitSize();
            computeSlots(true);
        }
    }

    [[nodiscard]]
    Size::Policy getSizePolicy(Axis const axis) const
    {
        return size[static_cast<size_t>(axis)].getPolicy();
    }

    [[nodiscard]]
    std::optional<float> getWidth() const
    {
        return size[0].getSize();
    }

    [[nodiscard]]
    std::optional<float> getHeight() const
    {
        return size[1].getSize();
    }

    [[nodiscard]]
    std::optional<float> getSize(Axis const axis) const
    {
        return size[static_cast<size_t>(axis)].getSize();
    }

    [[nodiscard]]
    float getMinSize(Axis const axis) const
    {
        if (axis == Axis::Horizontal) {
            return getMinWidth();
        }
        return getMinHeight();
    }

    [[nodiscard]]
    Vec2f getFinalSize() const
    {
        return {
            *size[0].getSize(),
            *size[1].getSize()
        };
    }

    void notifyChanged()
    {
        changed = true;
        if (parent && !parent->changed) {
            parent->notifyChanged();
        }
    }

    void remove(Layout const* const child)
    {
        for (auto it{children.begin()}; it != children.end(); ++it) {
            if (*it == child) {
                children.erase(it);
                return;
            }
        }
    }

    void requestRefresh(bool const refresh_children = true)
    {
        notifyChanged();
        initialized = false;
        for (auto const c : children) {
            if (refresh_children || !c->initialized) {
                c->requestRefresh();
            }
        }
    }

private:
    void alignChildren(bool const is_update)
    {
        for (Slot& s : slots) {
            SlotLayoutAlign const align = s.getLayoutAlign();
            s.layout->setSize(align.size);
            // Accumulate transform if this is an "intermediate layout"
            Vec2f new_position = align.position;
            if (!leaf) {
                new_position += position;
            }
            s.layout->moved    = new_position != s.layout->position;
            s.layout->position = new_position;
        }

        for (Layout* const l : children) {
            tryCall(l->on_move_callback);
            // A child whose slot moved must propagate the new position to its
            // subtree even if its own content did not change
            if (l->changed || l->moved || !is_update) {
                l->computeSlots(is_update);
            }
            l->moved = false;
        }
    }

    void updateFitSize()
    {
        updateLastSize();
        // First computes children's size
        for (Layout* const l : children) {
            if (!l->initialized) {
                l->computeFitSize();
            } else if (l->changed) {
                l->updateFitSize();
            }
        }
        computeMinWidth();
        computeMinHeight();
        // Then size of this, which depends on children
        if (getSizePolicy(Axis::Horizontal) == Size::Policy::Fit) {
            computeWidth();
            // If width could not be computed, then there is an issue because it should only depend on children
            if (!getWidth()) {
                throw InvalidLayoutException{};
            }
        }
        if (getSizePolicy(Axis::Vertical) == Size::Policy::Fit) {
            computeHeight();
            // If height could not be computed, then there is an issue because it should only depend on children
            if (!getHeight()) {
                throw InvalidLayoutException{};
            }
        }
    }

    template<typename TFunction>
    static void tryCall(TFunction const& f)
    {
        if (f) {
            f();
        }
    }

    void updateLastSize()
    {
        if (getWidth() && getHeight()) {
            last_size = getFinalSize();
        } else {
            last_size = {};
        }
    }
};

}