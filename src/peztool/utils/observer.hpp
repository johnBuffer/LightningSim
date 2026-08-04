#pragma once
#include <optional>

template<typename TObserved>
struct Observer
{
    Observer() = default;

    explicit
    Observer(TObserved const& observed)
        : m_last_value{observed}
    {}

    bool hasChanged(TObserved const& value)
    {
        return m_last_value != value;
    }

    bool checkChangeAndUpdate(TObserved const& value)
    {
        bool const changed = hasChanged(value);
        if (changed) {
            m_last_value = value;
        }
        return changed;
    }

private:
    std::optional<TObserved> m_last_value;
};