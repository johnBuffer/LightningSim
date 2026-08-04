#pragma once
#include <SFML/Graphics.hpp>
#include "peztool/gui/widget.hpp"


namespace ui
{
struct TextBox final : Widget
{
    using Ptr = std::shared_ptr<TextBox>;
    static float constexpr s_period = 1.0f;

    TextLabel::Ptr text;
    sf::Clock cursor_time;

    explicit
    TextBox(Size const& width)
    {
        setRoot<HorizontalLayout>(width, Size::fixed(60), theme::element_spacing, 0.0f);

        sf::Font const& font = *pez::GApp::getFont("font_regular");
        text = createChild<TextLabel>(font, "", 32);
        text->setAlignment(Align::CenterLeft);
        text->useConstantHeight();

        event_system.addCallback<sf::Event::TextEntered>([this](sf::Event::TextEntered const& event) {
            // 8 == backspace
            if (event.unicode == 8) {
                return;
            }
            text->appendString(std::string{static_cast<char>(event.unicode)});
            cursor_time.restart();
        });

        event_system.onKeyPressed(sf::Keyboard::Key::Backspace, [this](sf::Event::KeyPressed const&) {
            text->popString();
            cursor_time.restart();
        });
    }

    void onUpdate(float const dt) override
    {
        float const current_time = cursor_time.getElapsedTime().asSeconds();
        if (current_time >= s_period) {
            cursor_time.restart();
        }
    }

    void onDraw(sf::RenderTarget& target, sf::RenderStates states) const override
    {
        Vec2f const size = getSize();
        pez::Card background{size, theme::background_radius - theme::element_spacing, sf::Color::White};
        background.setShadowSize(0.0f);
        target.draw(background, states);

        float const current_time = cursor_time.getElapsedTime().asSeconds();
        if (current_time < s_period * 0.5f) {
            sf::RectangleShape cursor{{1.0f, size.y - 2.0f * theme::element_spacing}};
            cursor.setFillColor(sf::Color::Black);
            cursor.setPosition({text->getSize().x + theme::element_spacing, theme::element_spacing});
            target.draw(cursor, states);
        }
    }

    [[nodiscard]]
    std::string getText() const
    {
        return text->getString();
    }
};
}

