#pragma once
#include "./simulation_renderer.hpp"
#include "./widget_helper.hpp"
#include "peztool/gui/grab.hpp"
#include "peztool/gui/theme.hpp"
#include "peztool/gui/widget.hpp"
#include "peztool/utils/number_generator.hpp"


struct SimulationViewer : ui::Widget
{
    static Vec2i constexpr simulation_size{160, 90};

    using Ptr = std::shared_ptr<SimulationViewer>;

    sf::Font const& font_regular{*pez::GApp::getFont("font_regular")};
    sf::Font const& font_medium{*pez::GApp::getFont("font_medium")};

    pez::RealNumberGenerator<float> local_rng;

    Simulation         simulation;
    SimulationRenderer simulation_renderer;

    explicit SimulationViewer()
        : Widget{ui::Size::stretch(), ui::Size::stretch(), ui::theme::margin}
        , simulation{simulation_size}
        , simulation_renderer{simulation}
    {
        setDebugName("SimulationViewer");
        // Viewport
        addZoomOnScroll(event_system, m_viewport);
        event_system.onKeyPressed(sf::Keyboard::Key::R, [this](sf::Event::KeyPressed const&) {
            resetViewport();
        });
    }

    void onUpdate(float const dt) override
    {
        m_viewport.updateTransform();

        simulation.update(dt);
    }

    void onDraw(sf::RenderTarget& target, sf::RenderStates states) const override
    {
        states.transform *= m_viewport.getTransformNoAutoUpdate();

        BlurGUI::update();
    }

    void onMouseMove(Vec2f const pos) override
    {
        m_grab.update(pos);
        m_viewport.moveView(-m_grab.getOffset());
        m_mouse_world_position = m_viewport.getWorldPosition(pos);
    }

    bool onClick(sf::Mouse::Button const button, Vec2f const pos) override
    {
        m_grab.grab();
        return true;
    }

    void onUnclick(sf::Mouse::Button const button, Vec2f const pos) override
    {
        m_grab.release();
    }

    void resetViewport()
    {
        m_camera_position = {0.0f, 0.0f};
        m_viewport.setViewPosition(m_camera_position);
        m_viewport.setZoom(1.0f);
    }

    void onLayoutResize(Vec2f const size) override
    {
        m_viewport.setCenter(size * 0.5f);
        resetViewport();
    }

private:
    static float constexpr camera_follow_speed = 4.0f;

    Grab          m_grab;
    Vec2f         m_mouse_world_position;
    pez::Viewport m_viewport;
    Vec2f         m_camera_position;
};
