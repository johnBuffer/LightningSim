#pragma once
#include <SFML/Graphics.hpp>

#include "./separator.hpp"
#include "./simple_card.hpp"
#include "./theme.hpp"
#include "./widget.hpp"
#include "peztool/utils/render/card/card_outlined.hpp"


namespace ui
{
struct ThemedWidget : Widget
{
    sf::Font const& font_regular;
    sf::Font const& font_medium;

    HorizontalLayout* title_layout{};
    TextLabel::Ptr    title_label;
    VerticalLayout* content_layout{};

    SimpleCard::Ptr title_background;

    ~ThemedWidget() override = default;

    ThemedWidget()
        : font_regular{*pez::GApp::getFont("font_regular")}
        , font_medium{*pez::GApp::getFont("font_medium")}
    {
        initializeBackgroundCard();
    }

    explicit ThemedWidget(std::string const& title)
        : font_regular{*pez::GApp::getFont("font_regular")}
        , font_medium{*pez::GApp::getFont("font_medium")}
    {
        setRoot<VerticalLayout>(Size::fit(), Size::fit(), theme::element_spacing, theme::element_spacing);
        title_background = createChild<SimpleCard>(Size::stretch(), Size::fit(), theme::element_spacing);
        title_background->card.setColor(theme::color_primary);
        title_background->card.setCornerRadius(theme::background_radius - theme::element_spacing);
        title_background->card.blur_background = true;
        title_background->card.setShadowSize(20.0f);
        title_background->card.shadow_offset = {0.0f, 5.0f};

        title_layout = title_background->createLayout<HorizontalLayout>(Size::stretch(), Size::fit(), 0.0f, theme::element_spacing);
        title_label = title_background->createChildIn<TextLabel>(title_layout, font_medium, title);
        title_label->setFillColor(theme::color_text_title);
        title_label->setAlignment(Align::Center);

        content_layout = createLayout<VerticalLayout>(Size::fit(), Size::fit(), 0.0f, theme::element_spacing);

        initializeBackgroundCard();
    }

    /// Constructor
    explicit ThemedWidget(Vec2f const size_)
        : Widget{size_}
        , font_regular{*pez::GApp::getFont("font_regular")}
        , font_medium{*pez::GApp::getFont("font_medium")}
    {
        initializeBackgroundCard();
    }

    /// Constructor
    explicit ThemedWidget(Size const& width, Size const& height)
        : Widget{width, height}
        , font_regular{*pez::GApp::getFont("font_regular")}
        , font_medium{*pez::GApp::getFont("font_medium")}
    {
        initializeBackgroundCard();
    }

    /*void setContentSizePolicy(Size const& width, Size const& height)
    {
        setSizePolicy(width, height);
        content_layout->setSizePolicy(width, height);
    }*/

    void setStretch() const
    {
        setSizePolicy(Size::stretch(), Size::stretch());
        content_layout->setSizePolicy(Size::stretch(), Size::stretch());
    }

    void onDraw(sf::RenderTarget& target, sf::RenderStates const states) const override
    {
        target.draw(m_background_card, states);
    }

    void onLayoutResize(Vec2f const size) override
    {
        m_background_card.setOuterSize(size, true);
        m_background_card.setOutlineThickness(theme::outline_thickness, true);
        m_background_card.setRadius(theme::background_radius);
    }

private:
    void initializeBackgroundCard()
    {
        m_background_card                            = {Vec2f{}, 0.0f, theme::outline_thickness, theme::color_primary};
        m_background_card.background.blur_background = true;
        m_background_card.setFillColor(theme::background_color);
        m_background_card.setOutlineColor(theme::color_primary_40);
        m_background_card.setBackgroundShadowSize(theme::background_shadow);
        m_background_card.background.shadow_offset = theme::shadow_offset;
    }

protected:
    pez::CardOutlined m_background_card;
};
}  // namespace ui
