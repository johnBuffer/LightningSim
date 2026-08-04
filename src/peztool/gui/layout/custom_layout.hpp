#pragma once
#include "./simple_layout.hpp"


struct CustomLayout : SimpleLayout
{
    std::function<void()> update_callback;

    explicit
    CustomLayout(Vec2f const size)
        : SimpleLayout{size}
    {}

    explicit
    CustomLayout(Size const& width, Size const& height)
        : SimpleLayout{width, height}
    {}

    void createSlots() override
    {
        if (update_callback) {
            update_callback();
        }
    }

    void computeWidth() override
    {

    }

    void computeHeight() override
    {

    }

    [[nodiscard]]
    std::optional<float> getMinWidth() const override
    {
        return size[0].getSize();
    }

    [[nodiscard]]
    std::optional<float> getMinHeight() const override
    {
        return size[1].getSize();
    }

    void setUpdateCallback(std::function<void()> callback)
    {
        update_callback = callback;
    }
};
