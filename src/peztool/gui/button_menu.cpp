#include "./button_menu.hpp"

#include "./context_menu.hpp"

namespace ui
{
ButtonMenu::~ButtonMenu()
{
}

void ButtonMenu::setBoundary(float const boundary_)
{
    boundary_y = boundary_;
}

void ButtonMenu::onMouseEnter()
{
    setFillColor(sf::Color::White);

    if (sub_menu) {
        if (on_submenu_show) {
            sub_context_menu->clearChildren();
            on_submenu_show(sub_context_menu.get());
            finalizeSubmenu();
        } else if (!sub_context_menu->isInitialized()) {
            finalizeSubmenu();
        }
        sub_context_menu->setVisible(true);
    }
}

void ButtonMenu::setSubMenu(std::function<void()> on_done)
{
    sub_menu = true;
    setOverflowingChildren(true);
    auto const label = createChild<TextLabel>(*store.getFont("font_regular"));
    label->setString(">");
    label->setAlignment(Align::CenterRight);
    label->setFillColor(theme::color_text_mid);

    sub_context_menu = createNoAttach<ContextMenu>(Vec2f{}, boundary_y);
    sub_context_menu->setVisible(false);
    sub_context_menu->on_done = std::move(on_done);
}

void ButtonMenu::setMenu(std::function<void(ContextMenu*)> menu_building_callback)
{
    on_submenu_show = std::move(menu_building_callback);
}

void ButtonMenu::addSubOption(std::string option_name, std::function<void()> const& option_action)
{
    sub_context_menu->addOption(std::move(option_name), option_action);
}

void ButtonMenu::onMouseExit()
{
    setFillColor(sf::Color::Transparent);
    if (sub_context_menu) {
        sub_context_menu->setVisible(false);
    }
}

void ButtonMenu::finalizeSubmenu()
{
    sub_context_menu->setPositionOverrideLayout({getSize().x, -theme::element_spacing});
    sub_context_menu->boundary_y = boundary_y - getPosition().y;
    sub_context_menu->spawn();
}
}