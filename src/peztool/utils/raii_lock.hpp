#pragma once
#include <atomic>


struct AtomicBoolGuard
{
    std::atomic<bool>& atomic_bool;
    bool const release_value;

    AtomicBoolGuard(std::atomic<bool>& atomic_bool_, bool const release_value_)
        : atomic_bool{atomic_bool_}
        , release_value{release_value_}
    {}

    ~AtomicBoolGuard()
    {
        atomic_bool = release_value;
    }
};
