#pragma once
#include <vector>
#include "./event_callback.hpp"

namespace pez
{

template<typename TKey, typename TPayload>
struct DispatchEventHandler final : public IEventProcessor
{
public:
    using KeyEventCallback = TypedEventCallback<TKey, TPayload>;
    using Callback = TypedEventCallback<TKey, TPayload>::Callback;
    std::vector<KeyEventCallback> pressed_callbacks{};

public:
    DispatchEventHandler() = default;

    void add(TKey const key, KeyEventCallback::Callback const& callback)
    {
        pressed_callbacks.emplace_back(key, callback);
    }

    [[nodiscard]]
    bool tryProcess(sf::Event const& event) const override
    {
        auto const* e = event.getIf<TPayload>();
        if (e && tryProcessEvent(*e)) {
            return true;
        }
        return false;
    }

    bool tryProcessEvent(TPayload const event) const
    {
        for (auto const& cb : pressed_callbacks) {
            if (cb.match(event)) {
                cb.callback(event);
                return true;
            }
        }
        return false;
    }
};

}