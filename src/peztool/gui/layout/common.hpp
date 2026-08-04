#pragma once
#include <algorithm>

#include "./layout.hpp"
#include "./slot.hpp"

namespace ui
{
struct AlignedLayout : Layout
{
    float padding = 20.0f;
    float spacing = 10.0f;

protected:
    Axis const m_axis;

public:
    explicit AlignedLayout(Axis const axis)
        : m_axis{axis}
    {
        setSizePolicy(Size::fit(), Size::fit());
    }

    AlignedLayout(Axis const axis, Size const& width, Size const& height)
        : m_axis{axis}
    {
        setSizePolicy(width, height);
    }

    AlignedLayout(Axis const axis, Size const& width, Size const& height, float const padding_, float const spacing_)
        : padding{padding_}
        , spacing{spacing_}
        , m_axis{axis}
    {
        setSizePolicy(width, height);
    }

    void setMargins(float const padding_, float const spacing_)
    {
        padding = padding_;
        spacing = spacing_;
    }

protected:
    void createSlotsFixedOrStretchPolicy()
    {
        // In these two cases, the size of the layout does not depend on its children
        // First, compute what space is available for stretch children
        if (!getSize(m_axis)) {
            // No size yet, fallback to fit policy
            createSlotsFitPolicy();
            return;
        }
        // Remove padding and spacing from available space
        float available_space = *getSize(m_axis) - 2.0f * padding;
        if (!children.empty()) {
            available_space -= static_cast<float>(children.size() - 1) * spacing;
            // Create slots
            for (Layout* l: children) {
                slots.emplace_back(l);
            }

            /* Need to implement a best-effort space repartition system
             * The idea is to check if any layout is larger than default layout size.
             * If yes, then its allocated size is its size and the process repeats with the remaining layouts
             * If not, we allocate the default size to all remaining layouts
             */
            bestEffortFairSpaceAllocation(available_space);
        }
    }

    void createSlotsFitPolicy()
    {
        /* In this case, we first need to find the size of all the children.
         * It should be possible to fit a stretch child, but it would require more passes.
         * For now this configuration is not possible.
         */
        float current_pos = padding;
        if (!children.empty()) {
            for (Layout* l: children) {
                auto const child_size = l->getSize(m_axis);
                // If the child has no size then we cannot create the slot
                if (!child_size) {
                    std::cout << "ERROR: using Fit mode but child has no size\n";
                    return;
                }

                if (m_axis == Axis::Horizontal) {
                    slots.emplace_back(Vec2f{current_pos, padding}, Vec2f{*child_size, 0.0f}, l);
                } else {
                    slots.emplace_back(Vec2f{padding, current_pos}, Vec2f{0.0f, *child_size}, l);
                }
                current_pos += *child_size + spacing;
            }
        }
    }

    [[nodiscard]]
    std::optional<float> getMaxChildrenSize(Axis const axis) const
    {
        std::optional<float> max_size;
        for (Layout* l: children) {
            if (l->getSizePolicy(axis) != Size::Policy::Stretch) {
                max_size = std::max(max_size.value_or(0.0f), l->getSize(axis).value_or(l->getMinSize(axis)));
            } else {
                max_size = std::max(max_size.value_or(0.0f), l->getMinSize(axis));
            }
        }
        return max_size;
    }

    bool computeAlignedSize()
    {
        auto const aligned_size = getAlignedSize();
        if (aligned_size) {
            setSize(m_axis, *aligned_size);
            return true;
        }
        return false;
    }

    [[nodiscard]]
    std::optional<float> getAlignedSize() const
    {
        if (getSizePolicy(m_axis) == Size::Policy::Fixed) {
            return *getSize(m_axis) - 2.0f * padding;
        }
        // Cannot compute width if it depends on parent
        if (getSizePolicy(m_axis) == Size::Policy::Stretch) {
            if (getSize(m_axis)) {
                return getSize(m_axis);
            }
        }

        float current_size = padding;
        for (Layout const* const l: children) {
            auto const child_size = l->getSize(m_axis);
            // Cannot compute size if a children depends on it
            if (!child_size) {
                return std::nullopt;
            }
            current_size += *child_size + spacing;
        }
        return current_size + padding - spacing;
    }

    [[nodiscard]]
    float getMinAlignSize() const
    {
        if (getSizePolicy(m_axis) == Size::Policy::Fixed) {
            return *getSize(m_axis) - 2.0f * padding;
        }
        float result = padding;
        for (Layout const* l: children) {
            result += l->getMinSize(m_axis) + spacing;
        }
        // Subtract excess spacing and add right padding
        return result - spacing + padding;
    }

    /** Retrieves the max of all the min sizes of the children
     */
    [[nodiscard]]
    float getMaxMinSize(Axis const axis) const
    {
        if (children.empty()) {
            return 0.0f;
        }
        float max_size = 0.0f;
        for (Layout const* const c: children) {
            max_size = std::max(max_size, c->getMinSize(axis));
        }
        return max_size;
    }

private:
    void bestEffortFairSpaceAllocation(float const available_space)
    {
        // Nothing to do if there is no children
        if (children.empty()) {
            return;
        }

        // First allocate space
        if (isStretchMode()) {
            allocateStretchMode(available_space);
        } else {
            allocateNonStretchMode(available_space);
        }

        // Then place slots
        float current_pos = padding;
        for (auto& s: slots) {
            // Update layout's position
            if (m_axis == ui::Axis::Horizontal) {
                s.position = {current_pos, padding};
            } else {
                s.position = {padding, current_pos};
            }
            // Update the position
            current_pos += getAxisValue(s.size, m_axis) + spacing;
        }
    }

    void allocateStretchMode(float available_space)
    {
        // Reserve room for fixed/fit children, then share what remains among stretch ones.
        size_t stretched_count{0};
        for (auto const& l: children) {
            if (l->getSizePolicy(m_axis) != Size::Policy::Stretch) {
                available_space -= *l->getSize(m_axis);
            } else {
                ++stretched_count;
            }
        }

        // Fit/Fixed children always keep their computed size. Clamping them to the
        // leftover stretch budget (as the previous code did) shrinks tall siblings
        // whenever EmptySpace gets less space than those siblings — which is the
        // normal case in a stretch column.
        for (auto& s: slots) {
            if (s.layout->getSizePolicy(m_axis) != Size::Policy::Stretch) {
                setAxisValue(s.size, m_axis, *s.layout->getSize(m_axis));
            }
        }

        if (stretched_count == 0) {
            return;
        }

        // Prefer children with a larger minimum first so fair-share updates stay valid.
        auto const sorted_slots = getSortedSlots();
        float      slot_size    = available_space / static_cast<float>(stretched_count);
        for (Slot* const s: sorted_slots) {
            if (s->layout->getSizePolicy(m_axis) != Size::Policy::Stretch) {
                continue;
            }

            float const min_size = s->layout->getMinSize(m_axis);
            if (min_size > slot_size && stretched_count > 1) {
                float const alloc = std::min(std::max(0.0f, available_space), min_size);
                setAxisValue(s->size, m_axis, alloc);
                available_space -= alloc;
                --stretched_count;
                slot_size = available_space / static_cast<float>(stretched_count);
            } else {
                setAxisValue(s->size, m_axis, std::max(0.0f, slot_size));
            }
        }
    }

    void allocateNonStretchMode(float available_space)
    {
        auto const sorted_slots = getSortedSlots();
        float      slot_size    = available_space / static_cast<float>(children.size());
        for (size_t i{0}; i < children.size(); ++i) {
            ui::Slot* const s           = sorted_slots[i];
            auto const      layout_size = getLayoutSize(s->layout);
            // The layout is bigger than the default slot size
            if (layout_size > slot_size) {
                // It will fill its slot
                setAxisValue(s->size, m_axis, layout_size);
                // We subtract the size from the remaining space
                available_space -= layout_size;
                // Update the new default size for remaining siblings
                size_t const remaining = children.size() - i - 1;
                if (remaining > 0) {
                    slot_size = available_space / static_cast<float>(remaining);
                }
            } else {
                setAxisValue(s->size, m_axis, slot_size);
            }
        }
    }

    std::vector<ui::Slot*> getSortedSlots()
    {
        // Sort children by size, to allocate first the bigger ones
        std::vector<ui::Slot*> sorted_slots;
        sorted_slots.reserve(children.size());
        for (auto& s: slots) {
            sorted_slots.push_back(&s);
        }
        std::ranges::sort(sorted_slots, [this](ui::Slot* const s1, ui::Slot* const s2) {
            return s1->layout->getSize(m_axis).value_or(s1->layout->getMinSize(m_axis)) > s2->layout->getSize(m_axis).value_or(s2->layout->getMinSize(m_axis));
        });
        return sorted_slots;
    }

    [[nodiscard]]
    bool isStretchMode() const
    {
        for (auto const& s: slots) {
            if (s.layout->getSizePolicy(m_axis) == Size::Policy::Stretch) {
                return true;
            }
        }
        return false;
    }

    [[nodiscard]]
    float getLayoutSize(Layout const* const layout) const
    {
        if (layout->getSizePolicy(m_axis) == Size::Policy::Stretch) {
            return layout->getMinSize(m_axis);
        }
        return *layout->getSize(m_axis);
    }

    static void setAxisValue(Vec2f& v, ui::Axis const axis, float const value)
    {
        if (axis == ui::Axis::Horizontal) {
            v.x = value;
        } else {
            v.y = value;
        }
    }

    static float getAxisValue(Vec2f const& v, ui::Axis const axis)
    {
        if (axis == ui::Axis::Horizontal) {
            return v.x;
        }
        return v.y;
    }
};
}  // namespace ui
