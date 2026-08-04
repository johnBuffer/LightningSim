#pragma once
#include "./render_widget.hpp"

namespace ui
{

struct Scrollable : RenderWidget
{
    using Ptr = std::shared_ptr<Scrollable>;

    Scrollable(Size const& width, Size const& height)
        : RenderWidget{width, height}
    {
        setRoot<VerticalLayout>(width, height, 0.0f, 0.0f);
        event_system.addCallback<sf::Event::MouseWheelScrolled>([this](sf::Event::MouseWheelScrolled const& event) {
            if (event.delta == 0.0f) {
                return;
            }
            float constexpr scroll_speed = 40.0f;
            m_target_y += event.delta > 0.0f ? -scroll_speed : scroll_speed;
        });
        setAntiAliasing(0);
    }

    void onUpdate(float const dt) override
    {
        skipChildrenDraw();
        m_current_y += (m_target_y - m_current_y) * s_rubber_strength * dt;
        if (m_target_y < 0.0f) {
            m_target_y -= m_target_y * s_rubber_strength * dt;
        } else if (!children.empty()) {
            float const max_target_y = std::max(0.0f, children.front()->getSize().y - getSize().y);
            if (m_target_y > max_target_y) {
                m_target_y += (max_target_y - m_target_y) * s_rubber_strength * dt;
            }
        }
    }

    void onRender() override
    {
        m_context.clear(sf::Color::Transparent);
        sf::Transform transform;
        // Then draw its children
        transform.translate({0.0f, -m_current_y});
        for (auto const& child : children) {
            child->draw(m_context.getRenderTexture(), transform);
        }
    }

    [[nodiscard]]
    Vec2f getViewLocalPoint(Vec2f const point) const override
    {
        return point + Vec2f{0.0f, m_current_y};
    }

    void onLayoutResize(Vec2f const size) override
    {
        RenderWidget::onLayoutResize(size);
    }

private:
    static float constexpr s_rubber_strength = 20.0f;
    float m_current_y{};
    float m_target_y{};
};

}