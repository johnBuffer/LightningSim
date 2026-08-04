#pragma once
#include <functional>
#include <memory>

#include "peztool/utils/interpolation/standard_interpolated_value.hpp"
#include "peztool/utils/render/card/card_outlined.hpp"
#include "theme.hpp"
#include "widget.hpp"

namespace ui
{
struct Toggle final : Widget
{
    using Ptr = std::shared_ptr<Toggle>;

    static constexpr float     s_spacing       = 4.0f;
    static constexpr float     s_radius        = 15.0f;
    static constexpr float     s_inner_radius  = s_radius - s_spacing;
    static constexpr float     s_outline       = 4.0f;
    static constexpr Vec2f     s_size          = {4.0f * s_radius + 2.0f * s_outline, 2.0f * (s_radius + s_outline)};
    static constexpr sf::Color color_on        = theme::color_primary;
    static constexpr sf::Color color_off       = theme::color_neutral;
    static constexpr sf::Color color_not_hover = {20, 20, 20};

    pez::CardOutlined background;
    pez::Card         status;

    pez::InterpolatedFloat           state_x;
    pez::InterpolatedFloat           scale;
    pez::InterpolatedData<sf::Color> state_color;

    bool                      state = false;
    bool*                     bind_flag{nullptr};
    std::function<void(bool)> on_toggle_callback;
    std::function<bool()>     state_update_callback;

    Toggle()
        : Widget{s_size}
        , background{s_size, s_radius, s_outline, theme::background_color_dark}
        , status{2.0f * Vec2f{s_inner_radius, s_inner_radius}, s_inner_radius, sf::Color::White}
    {
        setDebugName("Toggle");

        background.setBackgroundShadowSize(8.0f);
        background.background.shadow_offset = {0.0f, 4.0f};
        background.setOutlineColor(theme::color_neutral);

        status.setOrigin({s_inner_radius, s_inner_radius});
        status.setShadowSize(0.0f);

        pez::InterpolationFunction constexpr interpolation_function{pez::InterpolationFunction::EaseInOutExponential};
        float constexpr interpolation_speed{2.5f};
        state_x.setValueDirect(getX());
        state_x.setInterpolation(interpolation_function, interpolation_speed);
        state_x.useRealtime();

        state_color.setValueDirect(color_off);
        state_color.setInterpolation(interpolation_function, interpolation_speed);
        state_color.useRealtime();

        scale.setInterpolation(pez::InterpolationFunction::EaseOutElastic, interpolation_speed);
        scale.useRealtime();
        scale.setValueDirect(1.0f);
    }

    void setCallback(std::function<void(bool)> callback)
    {
        on_toggle_callback = std::move(callback);
        if (bind_flag) {
            std::cout << "Unbinding flag" << std::endl;
            bind_flag = nullptr;
        }
    }

    void setUpdateCallback(std::function<bool()> callback) { state_update_callback = std::move(callback); }

    void updateState()
    {
        if (bind_flag) {
            dryStateChange(*bind_flag);
        } else if (state_update_callback) {
            dryStateChange(state_update_callback());
        }
    }

    void toggle() { setState(!state); }

    void setState(bool const new_state)
    {
        dryStateChange(new_state);
        tryUpdateBind();
    }

    void onUpdate(float const) override
    {
        updateState();
        status.setPosition({state_x, s_size.y * 0.5f});
        status.setColor(state_color);
        float const s{scale.getCurrentValue()};
        status.setScale({s, s});
    }

    void onDraw(sf::RenderTarget& target, sf::RenderStates const states) const override
    {
        target.draw(background, states);
        target.draw(status, states);
    }

    void bindTo(bool& flag)
    {
        bind_flag = &flag;
        if (on_toggle_callback) {
            std::cout << "Disabling callback" << std::endl;
            on_toggle_callback = nullptr;
        }
        if (state != flag) {
            setState(flag);
        }
    }

    void tryUpdateBind() const
    {
        if (bind_flag) {
            *bind_flag = state;
        } else if (on_toggle_callback) {
            on_toggle_callback(state);
        }
    }

    bool onClick(sf::Mouse::Button const button, Vec2f const) override
    {
        toggle();
        return true;
    }

    void onMouseEnter() override { scale = 1.2f; }

    void onMouseExit() override { scale = 1.0f; }

private:
    [[nodiscard]]
    static float getStatusRadius()
    {
        return s_radius;
    }

    [[nodiscard]]
    float getX() const
    {
        if (!state) {
            return getStatusRadius() + s_outline;
        }
        return s_size.x - getStatusRadius() - s_outline;
    }

    void dryStateChange(bool const new_state)
    {
        state       = new_state;
        state_x     = getX();
        state_color = state ? color_on : color_off;
    }
};
}  // namespace ui
