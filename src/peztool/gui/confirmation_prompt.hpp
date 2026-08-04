#pragma once
#include <SFML/Graphics.hpp>
#include "../gapp.hpp"

#include "./temporary_widget.hpp"
#include "./button_fancy.hpp"

namespace ui
{
struct ConfirmationPrompt final : TemporaryWidget
{
    using Ptr = std::shared_ptr<ConfirmationPrompt>;

    std::function<void()> on_accept;
    std::function<void()> on_reject;

    explicit
    ConfirmationPrompt(std::string const& question)
    {
        setRoot<VerticalLayout>(Size::fit(), Size::fit(), theme::margin, theme::margin);

        sf::Font const& font = *pez::GApp::getFont("font_medium");

        auto const question_label = createChild<TextLabel>(font, question, theme::text_label_big_size);
        question_label->setAlignment(Align::Center);

        auto const choices_row = createRow(Size::stretch(), Size::fit());
        choices_row->setMargins(0.0f, theme::element_spacing);

        float constexpr button_radius = theme::background_radius - theme::margin;
        auto const validation_button = createChildIn<ButtonFancy>(choices_row, font, "Yes");
        validation_button->text_label->setFillColor(theme::color_neutral);
        validation_button->setSizePolicy(Axis::Horizontal, Size::stretch());
        validation_button->setAlignment(Align::Center);
        validation_button->setCornerRadius(button_radius);
        validation_button->setOnClickCallback([this] {
            accept();
        });
        validation_button->background.setColor(theme::color_primary);

        auto const reject_button = createChildIn<ButtonFancy>(choices_row, font, "No");
        reject_button->text_label->setFillColor(theme::color_primary);
        reject_button->setSizePolicy(Axis::Horizontal, Size::stretch());
        reject_button->setAlignment(Align::Center);
        reject_button->setCornerRadius(button_radius);
        reject_button->setOnClickCallback([this] {
            reject();
        });
        reject_button->background.setColor(theme::color_neutral);


        event_system.onKeyPressed(sf::Keyboard::Key::Enter, [this](sf::Event::KeyPressed const&) {
            accept();
        });

        event_system.onKeyPressed(sf::Keyboard::Key::Escape, [this](sf::Event::KeyPressed const&) {
            reject();
        });
    }

    void onSpawn() override
    {
        captureEventsParent();
        captureEventsGlobal();
    }

    void accept()
    {
        if (on_accept) {
            on_accept();
        }
        setDone();
    }

    void reject()
    {
        if (on_reject) {
            on_reject();
        }
        setDone();
    }

    bool onClick(sf::Mouse::Button const, Vec2f const) override
    {
        return true;
    }
};
}
