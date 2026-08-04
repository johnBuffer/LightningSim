#include "./slot.hpp"
#include "./align.hpp"
#include "./layout.hpp"

namespace ui
{

SlotLayoutAlign Slot::getLayoutAlign() const
{
    SlotLayoutAlign align;
    align.size     = {};
    align.position = position;

    Layout* const l = layout;
    auto const width_result = l->getWidth();
    if (l->getSizePolicy(Axis::Horizontal) != Size::Policy::Stretch) {
        align.size.x = *width_result;
        // The layout already has a width, we need to align it
        float const width = *width_result;
        if (width < size.x) {
            switch (l->alignment) {
                case Align::TopCenter:
                case Align::Center:
                case Align::BottomCenter:
                    align.position.x += (size.x - width) * 0.5f;
                    break;
                case Align::TopRight:
                case Align::CenterRight:
                case Align::BottomRight:
                    align.position.x += size.x - width;
                    break;
                default:
                    // Nothing to do by default, already left align
                    break;
            }
        }
    } else {
        align.size.x = size.x;
    }

    auto const height_result = l->getHeight();
    if (l->getSizePolicy(Axis::Vertical) != Size::Policy::Stretch) {
        // The layout already has a width, we need to align it
        align.size.y = *height_result;
        float const height = *height_result;
        if (height < size.y) {
            switch (l->alignment) {
                case Align::CenterLeft:
                case Align::Center:
                case Align::CenterRight:
                    align.position.y += (size.y - height) * 0.5f;
                    break;
                case Align::BottomLeft:
                case Align::BottomCenter:
                case Align::BottomRight:
                    align.position.y += size.y - height;
                    break;
                default:
                    // Nothing to do by default, already left align
                    break;
            }
        }
    } else {
        align.size.y = size.y;
    }

    return align;
}

}