#pragma once
#include "peztool/gui/themed_widget.hpp"


namespace ui
{
struct TemporaryWidget : ThemedWidget
{
    using Ptr = std::shared_ptr<TemporaryWidget>;

    bool is_done = false;

    virtual ~TemporaryWidget() override = default;

    void setDone()
    {
        is_done = true;
    }

    void spawn()
    {
        requestLayoutRefresh();
        onSpawn();
    }

    virtual void onSpawn()
    {

    }
};
}
