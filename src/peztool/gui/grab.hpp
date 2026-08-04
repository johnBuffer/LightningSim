#pragma once
#include "peztool/utils/vec.hpp"


struct Grab
{
    Vec2f grab_position{};
    Vec2f last_position{};
    bool  grabbing{false};

    void grab()
    {
        grabbing = true;
    }

    void update(Vec2f const position)
    {
        last_position = grab_position;
        grab_position = position;
    }

    void release()
    {
        grabbing = false;
    }

    [[nodiscard]]
    Vec2f getOffset() const
    {
        if (grabbing) {
            return grab_position - last_position;
        }
        return {};
    }
};