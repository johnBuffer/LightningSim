#pragma once
#include "./peztool.hpp"


namespace pez
{
struct GCore
{
    static float getSimulationTime()
    {
        return GlobalInstance<Core>::instance->getSimulationTime();
    }

    static float getSimulationDt()
    {
        return GlobalInstance<Core>::instance->m_main_loop->getDt();
    }

    static size_t getSimulationTickRate()
    {
        return GlobalInstance<Core>::instance->m_main_loop->getTickRate();
    }

    static float getSystemTime()
    {
        return GlobalInstance<Core>::instance->getSystemTime();
    }

    static ThreadPool& getThreadPool()
    {
        return GlobalInstance<Core>::instance->getThreadPool();
    }

    static void setPause(bool const pause)
    {
        GlobalInstance<Core>::instance->m_main_loop->setPause(pause);
    }

    static bool isPaused()
    {
        return GlobalInstance<Core>::instance->m_main_loop->isPaused();
    }
};
}
