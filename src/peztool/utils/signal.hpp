#pragma once
#include <vector>
#include <functional>


template<typename TSignal>
struct Dispatcher
{
public:
    using SignalCallback = std::function<void(TSignal const&)>;

public:
    static void emit(TSignal const& signal)
    {
        for (auto const& l : s_listener) {
            l(signal);
        }
    }

    static void subscribe(SignalCallback callback)
    {
        s_listener.push_back(callback);
    }

private:
    static std::vector<SignalCallback> s_listener;
};

template<typename TSignal>
std::vector<typename Dispatcher<TSignal>::SignalCallback> Dispatcher<TSignal>::s_listener = {};

template<typename TSignal, typename... TArgs>
void emit(TArgs&&... args)
{
    Dispatcher<TSignal>::emit(TSignal{std::forward<TArgs>(args)...});
}

template<typename TSignal, typename TSub>
void subscribe(TSub* subscriber)
{
    Dispatcher<TSignal>::subscribe([subscriber](TSignal const& signal) {
        subscriber->onSignal(signal);
    });
}