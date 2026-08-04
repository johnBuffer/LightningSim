#pragma once
#include "peztool/gui/render/layer.hpp"
#include "./widget.hpp"

namespace ui
{

/// This widget renders inside its own texture
class RenderWidget : public Widget
{
public:
    using Ptr = std::shared_ptr<RenderWidget>;

    RenderWidget() = default;

    explicit
    RenderWidget(Vec2f const size)
        : Widget{size}
        , m_context{static_cast<Vec2u>(size)}
    {}

    explicit
    RenderWidget(Size const& width, Size const& height)
        : Widget{width, height}
    {}

    void onDraw(sf::RenderTarget& target, sf::RenderStates const states) const final
    {
        sf::RectangleShape shape{getSize()};
        shape.setTexture(&m_context.getTexture());
        target.draw(shape, states);
    }

    void render() override
    {
        onRender();
        m_context.display();
        for (auto const& c : children) {
            c->render();
        }
    }

    void setViewportSize(Vec2f const size)
    {
        setLayoutSize(size);
    }

    void setAntiAliasing(unsigned int const level)
    {
        m_context.setAntiAliasing(level);
    }

    [[nodiscard]]
    unsigned int getAntiAliasing() const
    {
        return m_context.getAntiAliasing();
    }

    void drawRenderTexture(sf::RenderWindow& window)
    {
        // Create initial render states to take the widget's transform into account
        sf::RenderStates states;
        states.transform *= getTransform();

        m_context.clear(m_clear_color);
        for (auto const& c : children) {
            c->draw(m_context.getRenderTexture(), states);
        }
        m_context.display();
        sf::Sprite const shape{m_context.getTexture()};
        window.draw(shape);
    }

    void onLayoutResize(Vec2f const size) override
    {
        Vec2f const scale = getScale();
        auto const  texture_size = static_cast<Vec2u>(size.componentWiseMul(scale));
        m_context.resize(texture_size);
    }

    sf::RenderTexture& getRenderTexture()
    {
        return m_context.getRenderTexture();
    }

    void setClearColor(sf::Color const color)
    {
        m_clear_color = color;
    }

protected:
    pez::TextureRenderContext m_context;
    sf::Color                 m_clear_color = sf::Color::Black;
};

}