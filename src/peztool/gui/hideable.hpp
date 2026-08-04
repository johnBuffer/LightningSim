#pragma once

namespace ui
{
struct IHideable
{
    virtual ~IHideable() = default;

    /// Called when hide is triggered
    virtual void onHide()
    {

    }

    /// Called each frame of the hide animation
    virtual void onHiding(float ratio)
    {

    }

    /// Called when show is triggered
    virtual void onShow()
    {

    }

    /// Called each frame of the show animation
    virtual void onShowing(float ratio)
    {

    }
};
}