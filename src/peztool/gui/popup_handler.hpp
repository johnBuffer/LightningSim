#pragma once
#include "peztool/gui/widget.hpp"
#include "peztool/gui/temporary_widget.hpp"

namespace ui
{
struct PopupHandler
{
    ui::Widget* owner;
    ui::TemporaryWidget* temporary_widget{nullptr};

    explicit
    PopupHandler(ui::Widget* owner_)
        : owner{owner_}
    {

    }

    template<typename TWidget, typename... TArgs>
    std::shared_ptr<TWidget> createTemporaryWidget(TArgs&&... args)
    {
        clearTemporaryWidget();
        auto const widget = owner->createChild<TWidget>(std::forward<TArgs>(args)...);
        widget->setAlignment(Align::Center);
        widget->spawn();
        temporary_widget = widget.get();
        return widget;
    }

    void updateTemporaryWidget()
    {
        if (temporary_widget && temporary_widget->is_done) {
            clearTemporaryWidget();
        }
    }

    void clearTemporaryWidget()
    {
        if (temporary_widget) {
            owner->detach(temporary_widget);
            temporary_widget = nullptr;
        }
    }
};
}