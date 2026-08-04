#pragma once
#include <functional>
#include "peztool/peztool.hpp"


namespace pez
{

struct Cooldown
{
    explicit
    Cooldown(float const period)
        : m_period{period}
        , m_current_time{0.0f}
    {
    }

    void update(float const dt)
    {
        m_current_time += dt;
    }

    [[nodiscard]]
    bool isReady() const
    {
        return m_current_time >= m_period;
    }

    [[nodiscard]]
    float getReadyRatio() const
    {
        return std::min(1.0f, m_current_time / m_period);
    }

    void reset()
    {
        m_current_time = 0.0f;
    }

    [[nodiscard]]
    float getPeriod() const
    {
        return m_period;
    }

private:
    float m_period;
    float m_current_time;

};

}

