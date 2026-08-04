#pragma once
#include "../button.hpp"
#include "../context_menu.hpp"
#include "peztool/gapp.hpp"


namespace ui
{

struct TopMenuEntry : Button
{
    using Ptr = std::shared_ptr<TopMenuEntry>;

    ContextMenu::Ptr menu;
    bool initialized = false;

    explicit
    TopMenuEntry(std::string const& label)
        : Button{sf::Color::Transparent, label, *pez::GApp::getFont("font_medium")}
    {
        setSizePolicy(Axis::Vertical, Size::stretch());
        initialize();
        setOverflowingChildren(true);

        noShadow();

        menu = createNoAttach<ContextMenu>(Vec2f{}, 0.0f);
        menu->setVisible(false);
        menu->on_done = [this] {
            menu->setVisible(false);
        };
    }

    ButtonMenu* addOption(std::string const& option_name, std::function<void()> const& option_action) const
    {
        return menu->addOption(option_name, option_action);
    }

    ButtonMenu::Ptr addSubMenu(std::string const& menu_name) const
    {
        return menu->addSubMenu(menu_name);
    }

    void onMouseEnter() override
    {
        background.setColor(sf::Color::White);
        background.blur_background = false;

        if (!initialized) {
            menu->initializeLayout();
            menu->setPositionOverrideLayout({0.0f, getSize().y});
            initialized = true;
        }

        menu->setVisible(true);
    }

    void onMouseExit() override
    {
        background.setColor({255, 255, 255, 100});
        if (menu) {
            menu->setVisible(false);
        }
    }

    void addSeparator() const
    {
        menu->addSeparator();
    }

private:
    void initialize()
    {
        background.setColor({255, 255, 255, 100});
        background.blur_background = false;
        background.setShadowSize(0.0f);
        text_label->setFillColor(theme::color_text_mid);
        text_label->setAlignment(Align::CenterLeft);
    }
};

}