#pragma once
#include <iostream>
#include <SFML/Graphics.hpp>

#include "peztool/utils/vec.hpp"


namespace pez
{

class Viewport
{
public:
    Viewport() = default;

    void setCenter(Vec2f const center)
    {
        m_center = center;
        m_transform_changed = true;
    }

    void updateTransform()
    {
        if (m_transform_changed) {
            m_transform_changed = false;
            m_transform = {};
            m_transform.translate(m_center);
            m_transform.scale(Vec2f{m_zoom, m_zoom});
            m_transform.translate(-m_offset);
        }
    }

    sf::Transform const& getTransform()
    {
        updateTransform();
        return m_transform;
    }

    [[nodiscard]]
    sf::Transform const& getTransformNoAutoUpdate() const
    {
        return m_transform;
    }

    void moveView(Vec2f const v)
    {
        m_offset += v / m_zoom;
        m_transform_changed = true;
    }

    void zoom(float const zoom_)
    {
        m_zoom *= zoom_;
        m_transform_changed = true;
    }

    void setViewPosition(Vec2f const position)
    {
        m_offset = position;
        m_transform_changed = true;
    }

    void setZoom(float const zoom_)
    {
        m_zoom = zoom_;
        m_transform_changed = true;
    }

    [[nodiscard]]
    float getZoom() const
    {
        return m_zoom;
    }

    [[nodiscard]]
    Vec2f getWorldPosition(Vec2f const position) const
    {
        Vec2f const mouse_vec{position - m_center};
        return mouse_vec.componentWiseDiv(Vec2f{m_zoom, m_zoom}) + m_offset;
    }

    [[nodiscard]]
    sf::FloatRect getViewRect(float const margin) const
    {
        auto const size = Vec2f{m_center} / m_zoom + Vec2f{margin, margin};
        return {m_offset - size, 2.0f * size};
    }

    [[nodiscard]]
    bool contains(Vec2f const position, float const margin) const
    {
        return getViewRect(margin).contains(position);
    }

private:
    sf::Transform m_transform;
    Vec2f         m_center            = {};
    float         m_zoom              = 1.0f;
    Vec2f         m_offset            = {};
    bool          m_transform_changed = true;
};

class RenderContext
{
public:
    RenderContext() = default;

    void setTarget(sf::RenderTarget& target)
    {
        m_target = &target;
        updateCenter();
    }

    void updateCenter()
    {
        m_viewport.setCenter(static_cast<Vec2f>(m_target->getSize()) * 0.5f);
    }

    void draw(sf::Drawable const& drawable)
    {
        m_target->draw(drawable, m_viewport.getTransform());
    }

    /// Draws the object on the texture, applying the transform
    void draw(sf::Drawable const& drawable, sf::RenderStates states)
    {
        states.transform = m_viewport.getTransform() * states.transform;
        m_target->draw(drawable, states);
    }

    void drawDirect(sf::Drawable const& drawable)
    {
        m_target->draw(drawable);
    }

    void moveView(Vec2f const v)
    {
        m_viewport.moveView(v);
    }

    void zoom(float const zoom_)
    {
        m_viewport.zoom(zoom_);
    }

    void setViewPosition(Vec2f const position)
    {
        m_viewport.setViewPosition(position);
    }

    void setZoom(float const zoom_)
    {
        m_viewport.setZoom(zoom_);
    }

    [[nodiscard]]
    Vec2f getWorldPosition(Vec2f const position) const
    {
        return m_viewport.getWorldPosition(position);
    }

    [[nodiscard]]
    Vec2f getSize() const
    {
        return static_cast<Vec2f>(m_target->getSize());
    }

private:
    sf::RenderTarget* m_target = nullptr;
    Viewport          m_viewport;
};

/// RenderContext that draws to its own texture
class TextureRenderContext : public RenderContext
{
public:
    TextureRenderContext()
    {
        setTarget(m_render_texture);
    }

    explicit
    TextureRenderContext(Vec2u const size)
        : TextureRenderContext{}
    {
        resize(size);
    }

    void setAntiAliasing(unsigned int const level)
    {
        m_anti_aliasing_level = level;
        sf::Vector2u const current_size = m_render_texture.getSize();
        if (current_size.x > 0 && current_size.y > 0) {
            resize(current_size);
        }
    }

    [[nodiscard]]
    unsigned int getAntiAliasing() const
    {
        return m_anti_aliasing_level;
    }

    void resize(Vec2u const size)
    {
        sf::ContextSettings settings;
        settings.antiAliasingLevel = m_anti_aliasing_level;
        if (!m_render_texture.resize(size, settings)) {
            std::cout << "ERROR: cannot create render texture\n";
        }
        updateCenter();
    }

    void clear(sf::Color const color = sf::Color::Black)
    {
        m_render_texture.clear(color);
    }

    void display()
    {
        //m_render_texture.generateMipmap();
        m_render_texture.display();
    }

    [[nodiscard]]
    sf::Texture const& getTexture() const
    {
        return m_render_texture.getTexture();
    }

    [[nodiscard]]
    sf::RenderTexture& getRenderTexture()
    {
        return m_render_texture;
    }

private:
    sf::RenderTexture m_render_texture;
    unsigned int      m_anti_aliasing_level = 8;
};

}
