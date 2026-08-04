#pragma once
#include <SFML/Graphics/Color.hpp>

#include "./button.hpp"
#include "./drawer_layout.hpp"
#include "./hideable.hpp"
#include "./widget.hpp"
#include "peztool/utils/interpolation/standard_interpolated_value.hpp"

namespace ui
{
struct DrawerHandle final : Button
{
    using Ptr = std::shared_ptr<DrawerHandle>;

    static constexpr float s_height      = 58.0f;
    static constexpr float s_pull_length = s_height - s_radius;
    pez::InterpolatedFloat scale;

    DrawerHandle(sf::Color const color, std::string const& label, sf::Font const& font)
        : Button{color, label, font}
    {
        setSizePolicy(ui::Axis::Vertical, Size::fixed(s_height));

        scale.setValueDirect(1.0f);
        scale.setInterpolation(pez::InterpolationFunction::EaseOutBack, 3.0f);
        scale.useRealtime();
        text_label->setFillColor({0, 0, 0, 100});
    }

    void onUpdate(float const) override { setScale({scale, scale}); }

    void onMouseEnter() override { scale = 1.2f; }

    void onMouseExit() override { scale = 1.0f; }
};


template<typename TWidget>
struct Drawer final : Widget
{
    /// Shorthand
    using Ptr = std::shared_ptr<Drawer>;
    /// The widget embedded in the drawer
    std::shared_ptr<TWidget> widget;
    /// The control button
    DrawerHandle::Ptr button;
    /// Drawer visibility state
    bool visible = false;
    /// Called when the drawer's state changes (hidden <-> visible)
    std::function<void(bool)> on_state_change_callback;

    /// Constructor that directly builds the managed widget
    template<typename... TArgs>
    Drawer(DrawerLayout::Side const side_, std::string const& label, TArgs&&... args)
    {
        m_position.setInterpolationSpeed(2.0f);
        m_position.useRealtime();
        m_position.setValueDirect({});

        // Create handle
        button = createNoAttach<DrawerHandle>(theme::color_on, label, *pez::GApp::getFont("font_regular"));
        button->setOnClickCallback([this] {
            button->onMouseExit();
            setDrawState(!visible);
        });

        // Create widget
        widget     = createNoAttach<TWidget>(std::forward<TArgs>(args)...);
        m_hideable = dynamic_cast<IHideable*>(widget.get());
        m_layout   = setRoot<DrawerLayout>(side_, DrawerHandle::s_pull_length);
        attach(widget, m_layout);
        attach(button, m_layout);
    }

    void setColor(sf::Color const color) const { button->background.setColor(color); }

    void setDrawState(bool const draw_state)
    {
        if (draw_state == visible) {
            return;
        }
        m_position = draw_state ? m_position_visible : m_position_hidden;
        visible    = draw_state;
        tryCallOnStateChange();
    }

    void onUpdate(float const) override
    {
        if (!m_position.isDone()) {
            setPositionOverrideLayout(m_position);
            widget->setVisible(true);
        } else {
            widget->setVisible(visible);
        }

        if (m_hideable && !m_position.isDone()) {
            float const ratio = m_position.getInterpolationRatio();
            if (visible) {
                m_hideable->onShowing(ratio);
            } else {
                m_hideable->onHiding(ratio);
            }
        }
    }

    void onLayoutResize(Vec2f const size) override
    {
        initializeStatesPosition();
        initializeButton();
        if (m_position.isDone()) {
            if (!visible) {
                m_position.setValueDirect(m_position_hidden);
            } else {
                m_position.setValueDirect(m_position_visible);
            }
            setPositionOverrideLayout(m_position);
        }
    }

private:
    /// The root drawer layout
    DrawerLayout* m_layout{nullptr};
    /// Pointer to the hideable interface of the widget, if supported
    ui::IHideable* m_hideable{nullptr};
    /// The current drawer position
    pez::InterpolatedVec2 m_position;
    /// The target position when the drawer is hidden
    Vec2f m_position_hidden;
    /// The target position when the drawer is visible
    Vec2f m_position_visible;

    /// Initializes the handle button depending on the side
    void initializeButton()
    {
        Vec2f const button_size     = button->getSize();
        Vec2f const button_position = button->getPosition();
        Vec2f const widget_size     = widget->getSize();

        switch (m_layout->side) {
            case DrawerLayout::Side::Top:
                button->setOrigin({button_size.x * 0.5f, Button::s_radius});
                button->setPositionOverrideLayout({widget_size.x * 0.5f, widget_size.y});
                button->setLabelOffset(Button::s_radius * 0.5f);
                break;
            case DrawerLayout::Side::Right:
                button->setOrigin({button_size.x * 0.5f, button_size.y - Button::s_radius});
                button->setRotation(sf::degrees(-90));
                button->setPositionOverrideLayout({DrawerHandle::s_pull_length, widget_size.y * 0.5f});
                button->setLabelOffset(-Button::s_radius * 0.5f);
                break;
            case DrawerLayout::Side::Bottom:
                button->setOrigin({button_size.x * 0.5f, DrawerHandle::s_pull_length});
                button->setLabelOffset(-Button::s_radius * 0.5f);
                button->setPositionOverrideLayout({widget_size.x * 0.5f, DrawerHandle::s_pull_length});
                break;
            case DrawerLayout::Side::Left:
                button->setOrigin({button_size.x * 0.5f, button_size.y - Button::s_radius});
                button->setRotation(sf::degrees(90));
                button->setPositionOverrideLayout({button_position.x, widget_size.y * 0.5f});
                button->setLabelOffset(-Button::s_radius * 0.5f);
                break;
        }
    }

    void tryCallOnStateChange() const
    {
        if (on_state_change_callback) {
            on_state_change_callback(visible);
        }
    }

    void initializeStatesPosition()
    {
        Vec2f const layout_position = getLayoutPosition();
        m_position_visible          = layout_position;
        switch (m_layout->side) {
            case DrawerLayout::Side::Left: {
                m_position_hidden = {-widget->getSize().x, layout_position.y};
                break;
            }
            case DrawerLayout::Side::Right: {
                m_position_hidden = layout_position + Vec2f{widget->getSize().x + theme::margin, 0.0f};
                break;
            }
            case DrawerLayout::Side::Bottom: {
                m_position_hidden = layout_position + Vec2f{0.0f, widget->getSize().y + theme::margin};
                break;
            }
            case DrawerLayout::Side::Top: {
                m_position_hidden = {layout_position.x, -widget->getSize().y};
                break;
            }
        }
    }
};
}  // namespace ui
