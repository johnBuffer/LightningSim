#pragma once
#include <SFML/Graphics.hpp>

#include "peztool/system/static_interface.hpp"
#include "peztool/utils/configuration_loader.hpp"
#include "peztool/utils/thread_pool.hpp"
#include "system/core_loop.hpp"
#include "utils/resources.hpp"
#include "utils/vec.hpp"


namespace pez
{

struct Core
{
public:
    explicit
    Core(size_t const thread_count)
        : m_thread_pool{thread_count}
    {
        // Register global instance
        GlobalInstance<Core>::instance = this;
    }

    [[nodiscard]]
    float getSimulationTime() const
    {
        return m_main_loop->getSimulationTime();
    }

    [[nodiscard]]
    float getSystemTime() const
    {
        return m_system_clock.getElapsedTime().asSeconds();
    }

    void executeMainLoop(float const dt) const
    {
        m_main_loop->run(dt);
    }

    ThreadPool& getThreadPool()
    {
        return m_thread_pool;
    }

    template<typename TLoop, typename... TArgs>
    TLoop* registerLoop(TArgs&&... args)
    {
        auto loop = std::make_unique<TLoop>(std::forward<TArgs>(args)...);
        TLoop* const loop_raw = loop.get();
        m_main_loop = std::move(loop);
        return loop_raw;
    }

    void exit()
    {
        m_main_loop = nullptr;
    }

private:
    friend struct GCore;

    std::unique_ptr<CoreLoop> m_main_loop = nullptr;
    bool                      m_stop = false;
    sf::Clock                 m_system_clock;
    ThreadPool                m_thread_pool;
};

}  // namespace pez
