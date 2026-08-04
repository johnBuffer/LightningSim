#pragma once
#include "peztool/gapp.hpp"
#include "peztool/gui/button.hpp"
#include "peztool/gui/themed_widget.hpp"
#include "peztool/gui/toggle.hpp"


struct ModeSwitch : ui::Widget
{
    using Ptr = std::shared_ptr<ModeSwitch>;
    static float constexpr s_outline_thickness{ui::theme::outline_thickness};
    static float constexpr s_padding{4.0f};
    static Vec2f constexpr s_outline_vec = 2.0f * Vec2f{s_outline_thickness + s_padding, s_outline_thickness + s_padding};

    struct Mode
    {
        ui::Button::Ptr       button;
        std::function<void()> on_selected;
    };

    sf::Font const& font;

    std::vector<Mode> modes;
    size_t            selected_mode{std::numeric_limits<size_t>::max()};

    pez::CardOutlined      background;
    pez::Card              selection_background;
    pez::InterpolatedFloat selection_width;
    pez::InterpolatedFloat selection_x;

    ModeSwitch();

    void addMode(std::string const& label, std::function<void()> const& on_selected);
    void setColor(sf::Color color);
    void setCharacterSize(int32_t char_size);
    void setPadding(float padding);
    void setElementSpacing(float spacing) const;

    void onUpdate(float) override;
    void onDraw(sf::RenderTarget& target, sf::RenderStates states) const override;
    void onLayoutResize(Vec2f size) override;
    void select(size_t idx, bool force = false);

private:
    sf::Color             m_color          = ui::theme::color_primary;
    int32_t               m_character_size = ui::theme::text_label_big_size;
    float                 m_padding        = ui::theme::margin;
    std::optional<size_t> m_next_select;
    ui::HorizontalLayout* m_root           = nullptr;
};
