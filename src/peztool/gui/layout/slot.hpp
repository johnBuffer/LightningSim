#pragma once
#include "peztool/utils/vec.hpp"

/// Forward declaration
namespace ui
{
struct Layout;

/// Contains the info related to the layout inside the slot
struct SlotLayoutAlign
{
    /// The layout's position
    Vec2f position;
    /// The layout's size
    Vec2f size;
};

struct Slot
{
    Vec2f   position;
    Vec2f   size;
    Layout* layout{nullptr};

    explicit
    Slot(Layout* layout_)
        : layout{layout_}
    {}

    Slot(Vec2f const position_, Vec2f const size_, Layout* layout_)
        : position{position_}
        , size{size_}
        , layout{layout_}
    {}

    [[nodiscard]]
    SlotLayoutAlign getLayoutAlign() const;
};

}