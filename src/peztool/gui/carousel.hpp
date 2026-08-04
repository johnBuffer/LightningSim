#pragma once
#include "./widget.hpp"

namespace ui
{
struct Carousel : Widget
{
    using Ptr = std::shared_ptr<Carousel>;

    std::vector<std::shared_ptr<Widget>> widgets;
    size_t current_idx = 0;

    std::function<void(Widget::Ptr, size_t)> on_widget_changed;

    Carousel(Size const& width, Size const& height)
        : Widget{width, height}
    {
        setDebugName("Carousel");
    }

    template<typename TWidget, typename... TArgs>
    std::shared_ptr<TWidget> addWidget(TArgs&&... args)
    {
        auto new_widget = std::make_shared<TWidget>(std::forward<TArgs>(args)...);
        widgets.push_back(new_widget);

        // The first widget has been added
        if (widgets.size() == 1) {
            select(0);
        }
        return new_widget;
    }

    /// Sets the current layout using its index
    void select(size_t const idx)
    {
        // Ensure the index is valid
        if (idx < widgets.size()) {
            if (!children.empty()) {
                // Remove the old widget
                detach(widgets[current_idx]);
            }
            // Attach the new one
            children.push_back(widgets[idx]);
            children.back()->parent = this;
            current_idx = idx;
            attach(getCurrent());
            requestLayoutRefresh(false);
            // Call on widget changed
            if (on_widget_changed) {
                on_widget_changed(getCurrent(), current_idx);
            }
            active = getCurrent();
        }
    }

    void next()
    {
        size_t next_idx = current_idx + 1;
        if (next_idx == widgets.size()) {
            next_idx = 0;
        }
        select(next_idx);
    }

    template<typename TWidget>
    std::shared_ptr<TWidget> getAs(size_t const index)
    {
        return std::dynamic_pointer_cast<TWidget>(widgets[index]);
    }

    Widget::Ptr getCurrent()
    {
        return widgets[current_idx];
    }

    template<typename TWidget>
    std::shared_ptr<TWidget> getCurrentAs()
    {
        return std::dynamic_pointer_cast<TWidget>(getCurrent());
    }
};
}