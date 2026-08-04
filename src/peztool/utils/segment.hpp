#pragma once
#include "./math.hpp"
#include "./vec.hpp"


struct Segment
{
    Vec2f pt_1;
    Vec2f pt_2;

    Vec2f direction;
    float length{};

    Segment() = default;

    Segment(Vec2f const pt_1_, Vec2f const pt_2_)
        : pt_1{pt_1_}
        , pt_2{pt_2_}
    {
        updateInfo();
    }

    [[nodiscard]]
    Vec2f getProjection(Vec2f const pt) const
    {
        Vec2f const v = pt - pt_1;
        float const p = pez::dot(v, direction);
        float const d = std::clamp(p, 0.0f, length);
        return pt_1 + d * direction;
    }

    void setPoint1(Vec2f const pt)
    {
        pt_1 = pt;
    }

    void setPoint2(Vec2f const pt)
    {
        pt_2 = pt;
    }

    void updateInfo()
    {
        length = pez::length(pt_2 - pt_1);
        if (length != 0.0f) {
            direction = (pt_2 - pt_1) / length;
        }
    }

    [[nodiscard]]
    float getDistance(Vec2f const pt) const
    {
        return pez::length(pt - getProjection(pt));
    }

    [[nodiscard]]
    float getAngle() const
    {
        return pez::angle(pt_2 - pt_1);
    }

    [[nodiscard]]
    Vec2f getCenterPosition() const
    {
        return (pt_1 + pt_2) * 0.5f;
    }
};