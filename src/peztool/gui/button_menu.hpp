#pragma once
#include "./button.hpp"
#include "./theme.hpp"
#include "peztool/gapp.hpp"

namespace ui
{
struct ContextMenu;

struct ButtonMenu : Button
{
    using Ptr = std::shared_ptr<ButtonMenu>;

    pez::ResourcesStore const& store;

    bool sub_menu = false;
    bool sub_menu_initialized = false;

    float boundary_y;

    std::shared_ptr<ContextMenu> sub_context_menu;

    std::function<void(ContextMenu*)> on_submenu_show;

    explicit
    ButtonMenu(std::string const& label, float const boundary_y_ = 0.0f)
        : Button{sf::Color::Transparent, label, *pez::GApp::getFont("font_medium")}
    , store{pez::GApp::getResourceStore()}
    , boundary_y{boundary_y_}
    {
        initialize();
        noShadow();
    }

    ~ButtonMenu() override;

    void setFillColor(sf::Color const color)
    {
        background.setColor(color);
    }

    void setOnClickCallback(std::function<void()> const callback) override
    {
        Button::setOnClickCallback([callback] {
            callback();
        });
    }

    void setBoundary(float boundary_);

    void onMouseEnter() override;

    void onMouseExit() override;

    void setSubMenu(std::function<void()> on_done);

    void addSubOption(std::string option_name, std::function<void()> const& option_action);

    void setMenu(std::function<void(ContextMenu*)> menu_building_callback);

private:
    void initialize()
    {
        background.blur_background = false;
        background.setShadowSize(0.0f);
        text_label->setFillColor(theme::color_text_mid);
        text_label->setAlignment(Align::CenterLeft);
    }

    void finalizeSubmenu();
};
}