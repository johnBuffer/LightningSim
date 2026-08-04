#pragma once
#include <SFML/Window/Event.hpp>
#include "./key_extractor.hpp"


namespace pez
{

struct IEventProcessor
{
    virtual ~IEventProcessor() = default;

    [[nodiscard]]
    virtual bool tryProcess(sf::Event const& event) const = 0;
};

/// The callback that will be used given an event type
template<typename TEvent>
struct GenericEventCallback final : public IEventProcessor
{
    using Callback = std::function<void(TEvent const&)>;

private:
    Callback m_callback;

public:
    explicit
    GenericEventCallback(Callback callback)
        : m_callback{std::move(callback)}
    {}

    [[nodiscard]]
    bool tryProcess(sf::Event const& event) const override
    {
        auto const* e = event.getIf<TEvent>();
        if (e) {
            m_callback(*e);
            return true;
        }
        return false;
    }
};

/// A pair that stores a callback with an event key associated with it
template<typename TKey, typename TPayload>
struct TypedEventCallback
{
    using Callback = std::function<void(TPayload const&)>;
    using KeyCallback = std::function<TKey(TPayload const&)>;

    TKey     key;
    Callback callback;

    TypedEventCallback(TKey const key_, Callback callback_)
        : key{key_}
        , callback{std::move(callback_)}
    {}

    [[nodiscard]]
    bool match(TPayload const& payload) const
    {
        return key == KeyExtractor<TKey, TPayload>::getKey(payload);
    }
};

}