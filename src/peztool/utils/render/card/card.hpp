#pragma once
#include "SFML/Graphics.hpp"
#include "../../vec.hpp"
#include "./shader.hpp"
#include "./utils.hpp"
#include "../quad_vertex_array.hpp"
#include "./shadow_shader.hpp"


namespace pez
{

struct Card : sf::Drawable, sf::Transformable
{
    sf::VertexArray va;

    Vec2f     size;
    float     corner_radius = 0.0f;
    sf::Color color;
    Vec2f     shadow_offset = {0.0f, 0.0f};
    uint32_t  quality = 64;
    bool      blur_background = false;

    ShadowShader::Configuration shadow_conf;
    CardShader::Configuration   blur_conf;

    Card()
        : va{sf::PrimitiveType::TriangleFan}
        , m_va_shadow{1}
    {}

    Card(Vec2f const size_, float const corner_radius_, sf::Color const color_)
        : va{sf::PrimitiveType::TriangleFan}
        , size{size_}
        , corner_radius{corner_radius_}
        , color{color_}
        , m_va_shadow{1}
    {
        updateGeometry(false);
    }

    void setColor(sf::Color const color_)
    {
        color = color_;
        uint64_t const vertex_count = va.getVertexCount();
        for (uint64_t i{vertex_count}; i--;) {
            va[i].color = color;
        }
    }

    void setCornerRadius(float const radius, bool const skip_geometry_update = false)
    {
        corner_radius = radius;
        updateGeometry(skip_geometry_update);
    }

    void setShape(Vec2f const size_, float const corner_radius_, bool const skip_geometry_update = false)
    {
        corner_radius = corner_radius_;
        size = size_;
        updateGeometry(skip_geometry_update);
    }

    void updateGeometry(bool const skip)
    {
        if (skip) {
            return;
        }
        generateGeometry(va);
        generateGeometryShadow();
        setColor(color);
    }

    void setShadowColor(sf::Color const color_)
    {
        shadow_conf.setColor(color_);
    }

    void setShadowSize(float const size_, bool const skip_geometry_update = false)
    {
        m_shadow_size = size_;
        if (!skip_geometry_update) {
            generateGeometryShadow();
        }
    }

    void draw(sf::RenderTarget& target, sf::RenderStates states) const override
    {
        states.transform *= getTransform();
        if (m_shadow_size > 0.0f) {
            sf::RenderStates states_shadow = states;
            states_shadow.texture = nullptr;
            float const* const transform = states_shadow.transform.getMatrix();
            float const rotation = std::atan2(transform[1], transform[0]);
            Vec2f const rotated_offset = pez::rotate(shadow_offset, -rotation);
            states_shadow.transform.translate(rotated_offset);
            states_shadow.transform.translate(size * 0.5f);
            states_shadow.shader = ShadowShader::get(shadow_conf);
            target.draw(m_va_shadow, states_shadow);
        }

        if (blur_background) {
            float const* const transform = states.transform.getMatrix();
            CardShader::Configuration conf = blur_conf;
            conf.size          = size;
            conf.corner_radius = corner_radius;
            conf.rim_width     = corner_radius * 0.5f;
            conf.rotation      = std::atan2(transform[1], transform[0]);
            states.shader = CardShader::bind(conf);
        } else {
            states.texture = m_texture;
        }
        target.draw(va, states);
    }

    void setWidth(float width, bool skip_geometry_update = false)
    {
        size.x = width;
        updateGeometry(skip_geometry_update);
    }

    void setHeight(float height, bool skip_geometry_update = false)
    {
        size.y = height;
        updateGeometry(skip_geometry_update);
    }

    void setSize(Vec2f size_, bool skip_geometry_update = false)
    {
        size = size_;
        updateGeometry(skip_geometry_update);
    }

    void generateGeometry(sf::VertexArray& vertex_array)
    {
        float const radius = std::min(std::min(corner_radius, size.x * 0.5f), size.y * 0.5f);
        CardGeometryGenerator generator;
        generator.quality = quality;
        generator.size = size;
        generator.radius = radius;
        generator.start = 1;

        uint64_t const vertex_count = generator.getVertexCount() + 1;
        vertex_array.resize(vertex_count);
        vertex_array[0].position = size * 0.5f;

        generator.generateVertex(&vertex_array);

        // Local-space position for the blur/refraction shader SDF
        for (uint64_t i{0}; i < vertex_count; ++i) {
            vertex_array[i].texCoords = vertex_array[i].position;
        }
    }

    void generateGeometryShadow()
    {
        Vec2f const quad_size = getShadowQuadSize();
        m_va_shadow.createAlignedRectangle(0, quad_size, {0.0f, 0.0f});
        m_va_shadow.setVertex0Color(0, {0, 0, 0});
        m_va_shadow.setVertex1Color(0, {255, 0, 0});
        m_va_shadow.setVertex2Color(0, {255, 255, 0});
        m_va_shadow.setVertex3Color(0, {0, 255, 0});

        if (size.x != 0.0f && size.y != 0.0f) {
            Vec2f const quad_size = getShadowQuadSize();
            shadow_conf.ratio  = quad_size.x / quad_size.y;
            shadow_conf.radius = corner_radius / quad_size.y;
            shadow_conf.scale  = quad_size.componentWiseDiv(size);
        }
    }

    [[nodiscard]]
    Vec2f getShadowQuadSize() const
    {
        return size + 2.0f * Vec2f{m_shadow_size, m_shadow_size};
    }

    void setTexture(sf::Texture const* texture, float const texture_scale = 1.0f)
    {
        m_texture = texture;
        if (m_texture) {
            size_t const vertex_count = va.getVertexCount();
            for (size_t i{0}; i < vertex_count; ++i) {
                Vec2f const position = va[i].position;
                va[i].texCoords = position * texture_scale;
            }
        }
    }

    [[nodiscard]]
    float getShadowSize() const
    {
        return m_shadow_size;
    }

private:
    sf::Texture const* m_texture     = nullptr;
    QuadVertexArray    m_va_shadow;
    float              m_shadow_size = 8.0f;


};
}
