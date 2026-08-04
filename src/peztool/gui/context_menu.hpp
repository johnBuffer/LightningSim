#pragma once
#include <SFML/Graphics.hpp>

#include "./button_menu.hpp"
#include "./separator.hpp"
#include "./themed_widget.hpp"
#include "blur_gui.hpp"

namespace ui
{
struct ContextMenu final : public ThemedWidget
{
    using Ptr = std::shared_ptr<ContextMenu>;

    std::function<void()> on_done;

    float boundary_y{};

    sf::Font const& font;
    sf::Font const& font_medium;

    explicit ContextMenu(Vec2f const position, float const boundary_y_)
        : boundary_y{boundary_y_}
        , font{*pez::GApp::getFont("font_regular")}
        , font_medium{*pez::GApp::getFont("font_medium")}
    {
        setDebugName("ContextMenu");
        setPositionOverrideLayout(position);
        setOverflowingChildren(true);
        setRoot<VerticalLayout>(Size::fixed(300.0f), Size::fit(), theme::element_spacing, 0.0f);
    }

    ~ContextMenu() override = default;

    void spawn()
    {
        initializeLayout();
        if (boundary_y > 0.0f) {
            Vec2f const size     = getSize();
            Vec2f const position = getPosition();
            if (position.y + size.y > boundary_y) {
                setPositionOverrideLayout({position.x, position.y - (position.y + size.y - boundary_y)});
            }

            for (auto& child : children) {
                if (auto const& menu = std::dynamic_pointer_cast<ButtonMenu>(child)) {
                    menu->setBoundary(boundary_y - getPosition().y);
                }
            }
        }
    }

    ButtonMenu* addOption(std::string const& option_name, std::function<void()> const& option_action)
    {
        auto const button = createChild<ButtonMenu>(option_name);
        button->setSizePolicy(Axis::Horizontal, Size::stretch());
        button->setAlignment(Align::CenterLeft);
        button->setOnClickCallback([this, option_action] {
            option_action();
            on_done();
        });
        return button.get();
    }

    ButtonMenu::Ptr addSubMenu(std::string const& menu_name)
    {
        auto const button = createChild<ButtonMenu>(menu_name, boundary_y);
        button->setSizePolicy(Axis::Horizontal, Size::stretch());
        button->setAlignment(Align::CenterLeft);
        button->setSubMenu(on_done);
        return button;
    }

    void onDraw(sf::RenderTarget& target, sf::RenderStates const states) const override
    {
        if (!dynamic_cast<ButtonMenu*>(parent)) {
            BlurGUI::update();
        }
        ThemedWidget::onDraw(target, states);
    }

    void addSection(std::string const& section_name)
    {
        auto const section_layout = createLayout<HorizontalLayout>(Size::stretch(), Size::fit(), 20.0f, 10.0f);
        auto const label          = createChildIn<TextLabel>(section_layout, font, section_name, theme::text_label_big_size, theme::color_text_mid);
        label->setAlignment(Align::CenterLeft);

        auto const line = createChildIn<Separator>(section_layout, Size::stretch());
        line->setAlignment(Align::CenterRight);
        line->color = theme::color_text_mid;
    }

    void addSeparator()
    {
        createChild<Separator>(Size::stretch());
    }

    bool onClick(sf::Mouse::Button const, Vec2f const) override { return true; }
};
}  // namespace ui