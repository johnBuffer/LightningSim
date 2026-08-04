#pragma once

#include "./text_label.hpp"
#include "./theme.hpp"
#include "./widget.hpp"
#include "../utils/render/utils.hpp"
#include "../utils/render/card/card.hpp"

#include "layout/horizontal_layout.hpp"

namespace ui
{
struct Button : Widget
{
    using Ptr = std::shared_ptr<Button>;

    static constexpr float s_radius = theme::background_radius - theme::element_spacing;

    float outline = 4.0f;
    sf::Color hover_color = pez::setAlpha(sf::Color::White, 50);

    pez::Card      background;
    pez::Card      hover_card;
    TextLabel::Ptr text_label;

    bool locked     = false;
    bool use_shadow = true;
    bool use_hover  = true;

    std::function<void()> on_click_callback;

    Button(sf::Color const color, std::string const& label, sf::Font const& font)
        : background{{}, s_radius, color}
    {
        m_root = setRoot<HorizontalLayout>(Size::fit(), Size::fit(), theme::margin, theme::element_spacing);
        text_label = createChild<TextLabel>(font);
        text_label->setAlignment(Align::Center);
        text_label->setCharacterSize(theme::text_label_big_size);
        text_label->setFillColor({0, 0, 0, 120});
        setLabel(label);

        background.setShadowSize(theme::background_shadow, true);
        background.shadow_offset = theme::shadow_offset;

        hover_card.setColor(sf::Color::Transparent);
        hover_card.setShadowSize(0.0f);
    }

    void noShadow()
    {
        use_shadow = false;
        background.setShadowSize(0.0f);
    }

    void setPadding(float const padding) const
    {
        m_root->setMargins(padding, theme::element_spacing);
    }

    virtual void setOnClickCallback(std::function<void()> callback) { on_click_callback = std::move(callback); }

    void setLabelOffset(float const offset) const { text_label->setOffset(offset); }

    void onUpdate(float const) override {}

    void onDraw(sf::RenderTarget& target, sf::RenderStates const states) const override
    {
        target.draw(background, states);
        if (use_hover) {
            target.draw(hover_card, states);
        }
    }

    bool onClick(sf::Mouse::Button const button, Vec2f const) override
    {
        background.setShadowSize(0.0f);
        if (button == sf::Mouse::Button::Left && on_click_callback) {
            on_click_callback();
        }
        return true;
    }

    void onUnclick(sf::Mouse::Button const button, Vec2f const pos) override
    {
        if (use_shadow) {
            background.setShadowSize(theme::background_shadow);
        }
    }

    void onMouseEnter() override
    {
        hover_card.setColor(hover_color);
        background.shadow_offset = theme::shadow_offset * 1.5f;
    }

    void onMouseExit() override
    {
        hover_card.setColor(sf::Color::Transparent);
        background.shadow_offset = theme::shadow_offset;
    }

    void setLabel(std::string const& label) const { text_label->setString(label); }

    void onLayoutResize(Vec2f const size_) override
    {
        background.setSize(size_);
        background.setPosition(size_ * 0.5f);
        background.setOrigin(size_ * 0.5f);

        hover_card.setSize(size_);
        hover_card.setPosition(size_ * 0.5f);
        hover_card.setOrigin(size_ * 0.5f);
    }

private:
    HorizontalLayout* m_root{};
};
}  // namespace ui
