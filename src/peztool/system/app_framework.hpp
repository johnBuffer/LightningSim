#pragma once
#include "../utils/event_system/events.hpp"
#include "./core_loop.hpp"
#include "peztool/gui/blur_gui.hpp"
#include "peztool/gui/render_widget.hpp"
#include "peztool/utils/render/blur/blur.hpp"


namespace pez
{

struct AppFramework : CoreLoop
{
    explicit
    AppFramework(sf::RenderWindow& window)
        : m_window{window}
        , m_render_size{static_cast<Vec2f>(m_window.getSize())}
        , m_background_blur{m_window.getSize()}
    {
        m_root = std::make_shared<ui::RenderWidget>(m_render_size);
        BlurGUI::initialize(m_root->getRenderTexture());
    }

    virtual ~AppFramework() override
    {
        BlurGUI::destroy();
    }

    void setGUIScale(float const scale)
    {
        m_gui_scale = scale;
        m_root->setScale({scale, scale});
        m_root->setViewportSize(m_render_size / scale);
    }

    void setRenderSize(Vec2f const size)
    {
        m_render_size = size;
        // The root is scaled by m_gui_scale, so the layout must work in the
        // unscaled coordinate space to avoid overflowing the window.
        m_root->setViewportSize(m_render_size / m_gui_scale);
        updateMousePositionCoef();
    }

    void initializeGUI()
    {
        onInitializeGUI();
        m_root->initializeLayout();
    }

    void createDefaultControls(EventSystem& handler)
    {
        updateMousePositionCoef();
        // Mouse
        handler.onMouseMoved([&](sf::Event::MouseMoved const&)
        {
            updateMousePosition();
            m_root->mouseMove(m_mouse_position);
        });

        handler.onMousePressed(sf::Mouse::Button::Left, [&](sf::Event::MouseButtonPressed) {
            m_root->click(sf::Mouse::Button::Left, m_mouse_position);
        });

        handler.onMouseReleased(sf::Mouse::Button::Left, [&](sf::Event::MouseButtonReleased) {
            m_root->unclick(sf::Mouse::Button::Left, m_mouse_position);
        });

        handler.onMousePressed(sf::Mouse::Button::Right, [&](sf::Event::MouseButtonPressed) {
            m_root->click(sf::Mouse::Button::Right, m_mouse_position);
        });

        handler.onMouseReleased(sf::Mouse::Button::Right, [&](sf::Event::MouseButtonReleased) {
            m_root->unclick(sf::Mouse::Button::Right, m_mouse_position);
        });
    }

    virtual void onInitializeGUI()
    {

    }

    virtual void onExit()
    {

    }

    void tick(float const dt) final
    {
        sf::Clock clock;
        onTick();
        // No rendering update (typically simulation)
        m_root->update(dt);
        m_root->updateLayout();
        m_update_time_us = clock.getElapsedTime().asMicroseconds();

        // Execute render widgets
        clock.restart();
        m_window.clear();
        m_root->render();
        m_root->drawRenderTexture(m_window);
        m_render_time_us = clock.getElapsedTime().asMicroseconds();
        m_window.display();
    }

    bool tryProcessEvent(sf::Event const& event) const
    {
        return m_root->tryProcessEvent(event);
    }

    [[nodiscard]]
    size_t getUpdateTimeUs() const
    {
        return m_update_time_us;
    }

    [[nodiscard]]
    size_t getRenderTimeUs() const
    {
        return m_render_time_us;
    }

    virtual void onTick()
    {

    }

    virtual void onPostTick()
    {

    }

protected:
    sf::RenderWindow&     m_window;
    Vec2f                 m_render_size;
    ui::RenderWidget::Ptr m_root;
    Blur                  m_background_blur;
    Vec2f                 m_mouse_position_coef;
    Vec2f                 m_mouse_position;
    float                 m_gui_scale = 1.0f;
    size_t                m_update_time_us = 0;
    size_t                m_render_time_us = 0;

private:
    void updateMousePositionCoef()
    {
        Vec2f const window_size_f{m_window.getSize()};
        m_mouse_position_coef = m_render_size.componentWiseDiv(window_size_f);
        updateMousePosition();
    }

    void updateMousePosition()
    {
        m_mouse_position = Vec2f{sf::Mouse::getPosition(m_window)}.componentWiseMul(m_mouse_position_coef);
    }
};

}
