#pragma once
#include "./widget.hpp"
#include "theme.hpp"

namespace ui
{
struct TextLabel final : Widget
{
    using Ptr = std::shared_ptr<TextLabel>;

    bool  constant_height = false;
    float height = 0.0f;

    TextLabel(sf::Font const& font, std::string const& str, int32_t const character_size = theme::text_label_big_size, sf::Color const color = theme::color_text_secondary)
        : m_text{font, str, 0}
    {
        setDebugName("Text Label");
        m_text.setScale(s_quality_scale_vec_inv);
        m_text.setFillColor(color);
        setCharacterSize(character_size);
    }

    explicit
    TextLabel(sf::Font const& font)
        : TextLabel(font, "", 32)
    {
        setDebugName("Text Label");
    }

    void useConstantHeight()
    {
        constant_height = true;
        updateHeight();
        updateSize();
    }

    void setString(std::string const& str)
    {
        m_text.setString(str);
        updateSize();
    }

    void appendString(std::string const& str)
    {
        setString(m_text.getString().toAnsiString() + str);
    }

    void popString()
    {
        std::string const& str = m_text.getString().toAnsiString();
        if (str.empty()) {
            return;
        }
        setString(str.substr(0, str.length() - 1));
    }

    void setCharacterSize(int32_t const char_size)
    {
        m_text.setCharacterSize(convertCharSize(char_size));
        if (constant_height) {
            updateHeight();
        }
        updateSize();
    }

    void setOffset(float const offset)
    {
        m_offset = offset;
    }

    void setFillColor(sf::Color const color)
    {
        m_text.setFillColor(color);
    }

    [[nodiscard]]
    sf::Color getFillColor() const
    {
        return m_text.getFillColor();
    }

    void onDraw(sf::RenderTarget& target, sf::RenderStates states) const override
    {
        states.transform.translate({0.0f, m_offset});
        target.draw(m_text, states);
    }

    [[nodiscard]]
    sf::Font const& getFont() const
    {
        return m_text.getFont();
    }

    [[nodiscard]]
    std::string getString() const
    {
        return m_text.getString().toAnsiString();
    }

private:
    static constexpr float s_quality_scale         = 1.2f;
    static constexpr float s_quality_scale_inv     = 1.0f / s_quality_scale;
    static constexpr Vec2f s_quality_scale_vec     = {s_quality_scale, s_quality_scale};
    static constexpr Vec2f s_quality_scale_vec_inv = {s_quality_scale_inv, s_quality_scale_inv};

    sf::Text m_text;
    float    m_offset{0.0f};

    void updateHeight()
    {
        sf::Text const test_text(m_text.getFont(), "Lg", m_text.getCharacterSize());
        height = test_text.getGlobalBounds().size.y * s_quality_scale_inv;
    }

    void updateSize()
    {
        Vec2f const current_size = getSize();
        auto const  bounds = m_text.getLocalBounds();
        Vec2f size;

        if (constant_height) {
            size = {bounds.size.x * s_quality_scale_inv, height};
        } else {
            size = {bounds.size * s_quality_scale_inv};
        }
        m_text.setOrigin(bounds.position);
        if (current_size != size) {
            setRootSize(size);
        }
    }

    static uint32_t convertCharSize(uint32_t const char_size)
    {
        return static_cast<uint32_t>(static_cast<float>(char_size) * s_quality_scale);
    }
};
}
