#pragma once
#include <SFML/System/Clock.hpp>


namespace pez
{

class CoreLoop
{
public:
    virtual ~CoreLoop() = default;

    CoreLoop()
    {
        setTickRate(60);
    }

    void run(float const dt)
    {
        tick(dt);
        if (!m_pause) {
            m_simulation_time += dt;
        }
    }

    virtual void tick(float dt) = 0;

    [[nodiscard]]
    float getSimulationTime() const
    {
        return m_simulation_time;
    }

    void setTickRate(size_t const tick_rate)
    {
        m_tick_rate = tick_rate;
        m_dt        = 1.0f / static_cast<float>(m_tick_rate);
    }

    [[nodiscard]]
    size_t getTickRate() const
    {
        return m_tick_rate;
    }

    [[nodiscard]]
    float getDt() const
    {
        return m_dt;
    }

    void setPause(bool const pause)
    {
        m_pause = pause;
    }

    [[nodiscard]]
    bool isPaused() const
    {
        return m_pause;
    }

protected:
    bool      m_pause           = false;
    float     m_simulation_time = 0.0f;
    size_t    m_tick_rate;
    float     m_dt;
};

}  // namespace pez
