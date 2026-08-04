#pragma once
#include <optional>

namespace ui
{
struct Size
{
    enum class Policy
    {
        None,
        Fixed,
        Stretch,
        Fit
    };

    static Size stretch()
    {
        return Size{Policy::Stretch};
    }

    static Size fit()
    {
        return Size{Policy::Fit};
    }

    static Size fixed(float const size_)
    {
        return Size{size_};
    }

    [[nodiscard]]
    Policy getPolicy() const
    {
        return policy;
    }

    void setPolicy(Policy const policy_)
    {
        policy = policy_;
    }

    [[nodiscard]]
    std::optional<float> getSize() const
    {
        return m_size;
    }

    [[nodiscard]]
    float getMinSize() const
    {
        return m_min_size;
    }

    void setSize(float const size_)
    {
        // Do not touch m_min_size here. Stretch allocation calls setSize with the
        // slot size every pass; folding that into the minimum permanently ratchets
        // stretch children (e.g. EmptySpace) up and starves siblings on the next pass.
        m_size = size_;
    }

    void setMinSize(float const size_)
    {
        m_min_size = size_;
        if (m_size && m_min_size > m_size) {
            m_size = m_min_size;
        }
    }

private:
    /// The constraint has a fixed size
    explicit
    Size(float const size_)
        : policy{Policy::Fixed}
    , m_size{size_}
    , m_min_size{size_}
    {}

    /// The constraint has a fixed size
    explicit
    Size(Policy const mode_)
        : policy{mode_}
    {}

    /// The constraint's mode, determining its size behavior
    Policy policy = Policy::None;
    /// The constraint's size
    std::optional<float> m_size{std::nullopt};
    float                m_min_size{0.0f};
};
}
