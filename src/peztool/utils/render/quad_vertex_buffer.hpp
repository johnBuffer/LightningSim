#pragma once
#include <SFML/Graphics.hpp>
#include <vector>
#include <limits>
#include "../math.hpp"

namespace pez
{

struct QuadVertexBuffer
{
private:
    sf::VertexBuffer        m_vb;
    std::vector<sf::Vertex> m_vertices;
    std::size_t             m_dirty_min = std::numeric_limits<std::size_t>::max();
    std::size_t             m_dirty_max = 0;

    void markDirty(std::size_t const vertex_index, std::size_t const count = 1)
    {
        m_dirty_min = std::min(m_dirty_min, vertex_index);
        m_dirty_max = std::max(m_dirty_max, vertex_index + count);
    }

    void markAllDirty()
    {
        m_dirty_min = 0;
        m_dirty_max = m_vertices.size();
    }

public:
    explicit
    QuadVertexBuffer(std::size_t const quad_count = 0)
        : m_vb(sf::PrimitiveType::Triangles, sf::VertexBuffer::Usage::Dynamic)
    {
        if (quad_count > 0) {
            resize(quad_count);
        }
    }

    [[nodiscard]]
    static std::size_t getQuadVertexCount(std::size_t const quad_count)
    {
        return quad_count * 6;
    }

    void resize(std::size_t const quad_count)
    {
        std::size_t const new_size = getQuadVertexCount(quad_count);
        m_vertices.resize(new_size);
        if (!m_vb.create(quad_count)) {
            std::cerr << "Error creating vertex buffer" << std::endl;
        }
        markAllDirty();
    }

    void appendQuad()
    {
        m_vertices.resize(m_vertices.size() + 6);
        // GPU buffer needs to grow — defer until update() so we don't reallocate per-append
        // (Caller should call update() after a batch of appends)
    }

    // ----- POSITION -----
    void setVertex0Position(std::size_t const quad_index, Vec2f const position)
    {
        std::size_t const v = quad_index * 6;
        m_vertices[v    ].position = position;
        m_vertices[v + 4].position = position;
        markDirty(v, 5);
    }

    void setVertex1Position(std::size_t const quad_index, Vec2f const position)
    {
        std::size_t const v = quad_index * 6;
        m_vertices[v + 1].position = position;
        markDirty(v + 1);
    }

    void setVertex2Position(std::size_t const quad_index, Vec2f const position)
    {
        std::size_t const v = quad_index * 6;
        m_vertices[v + 2].position = position;
        m_vertices[v + 3].position = position;
        markDirty(v + 2, 2);
    }

    void setVertex3Position(std::size_t const quad_index, Vec2f const position)
    {
        std::size_t const v = quad_index * 6;
        m_vertices[v + 5].position = position;
        markDirty(v + 5);
    }

    // ----- COLOR ----- (same pattern; abbreviated)
    void setVertex0Color(std::size_t const quad_index, sf::Color const& color)
    {
        std::size_t const v = quad_index * 6;
        m_vertices[v    ].color = color;
        m_vertices[v + 4].color = color;
        markDirty(v, 5);
    }
    void setVertex1Color(std::size_t const quad_index, sf::Color const& color)
    {
        std::size_t const v = quad_index * 6;
        m_vertices[v + 1].color = color;
        markDirty(v + 1);
    }
    void setVertex2Color(std::size_t const quad_index, sf::Color const& color)
    {
        std::size_t const v = quad_index * 6;
        m_vertices[v + 2].color = color;
        m_vertices[v + 3].color = color;
        markDirty(v + 2, 2);
    }
    void setVertex3Color(std::size_t const quad_index, sf::Color const& color)
    {
        std::size_t const v = quad_index * 6;
        m_vertices[v + 5].color = color;
        markDirty(v + 5);
    }

    // ----- TEXTURE ----- (same pattern; abbreviated)
    void setVertex0TextureCoord(std::size_t const quad_index, Vec2f const coord)
    {
        std::size_t const v = quad_index * 6;
        m_vertices[v    ].texCoords = coord;
        m_vertices[v + 4].texCoords = coord;
        markDirty(v, 5);
    }
    void setVertex1TextureCoord(std::size_t const quad_index, Vec2f const coord)
    {
        std::size_t const v = quad_index * 6;
        m_vertices[v + 1].texCoords = coord;
        markDirty(v + 1);
    }
    void setVertex2TextureCoord(std::size_t const quad_index, Vec2f const coord)
    {
        std::size_t const v = quad_index * 6;
        m_vertices[v + 2].texCoords = coord;
        m_vertices[v + 3].texCoords = coord;
        markDirty(v + 2, 2);
    }
    void setVertex3TextureCoord(std::size_t const quad_index, Vec2f const coord)
    {
        std::size_t const v = quad_index * 6;
        m_vertices[v + 5].texCoords = coord;
        markDirty(v + 5);
    }

    // ----- HIGH-LEVEL HELPERS (unchanged logic, just call setters) -----
    void mapTextureCoord(std::size_t const quad_idx, Vec2f const top_left, Vec2f const bot_right)
    {
        setVertex0TextureCoord(quad_idx, top_left);
        setVertex1TextureCoord(quad_idx, {bot_right.x, top_left.y});
        setVertex2TextureCoord(quad_idx, bot_right);
        setVertex3TextureCoord(quad_idx, {top_left.x, bot_right.y});
    }

    void createQuad(std::size_t const quad_idx, Vec2f const pos, Vec2f const dir, Vec2f const size)
    {
        Vec2f const d = dir * size.x * 0.5f;
        Vec2f const n = pez::normal(dir) * (size.y * 0.5f);
        setVertex0Position(quad_idx, pos + n - d);
        setVertex1Position(quad_idx, pos + n + d);
        setVertex2Position(quad_idx, pos - n + d);
        setVertex3Position(quad_idx, pos - n - d);
    }

    void setQuadColor(std::size_t const quad_idx, sf::Color const color)
    {
        setVertex0Color(quad_idx, color);
        setVertex1Color(quad_idx, color);
        setVertex2Color(quad_idx, color);
        setVertex3Color(quad_idx, color);
    }

    void setQuadEmpty(std::size_t const quad_idx)
    {
        setVertex0Position(quad_idx, {});
        setVertex1Position(quad_idx, {});
        setVertex2Position(quad_idx, {});
        setVertex3Position(quad_idx, {});
    }

    void setAllQuadColor(sf::Color const color)
    {
        for (auto& v : m_vertices) v.color = color;
        markAllDirty();
    }

    void createRectangle(std::size_t const quad_idx, Vec2f const size, sf::Transform const& transform)
    {
        Vec2f const h = size * 0.5f;
        setVertex0Position(quad_idx, transform * Vec2f{-h.x, -h.y});
        setVertex1Position(quad_idx, transform * Vec2f{ h.x, -h.y});
        setVertex2Position(quad_idx, transform * Vec2f{ h.x,  h.y});
        setVertex3Position(quad_idx, transform * Vec2f{-h.x,  h.y});
    }

    void createAlignedRectangle(std::size_t const quad_idx, Vec2f const size, Vec2f const pos)
    {
        Vec2f const h = size * 0.5f;
        setVertex0Position(quad_idx, pos + Vec2f{-h.x, -h.y});
        setVertex1Position(quad_idx, pos + Vec2f{ h.x, -h.y});
        setVertex2Position(quad_idx, pos + Vec2f{ h.x,  h.y});
        setVertex3Position(quad_idx, pos + Vec2f{-h.x,  h.y});
    }

    void appendAlignedRectangle(Vec2f const size, Vec2f const pos)
    {
        std::size_t const quad_idx = m_vertices.size() / 6;
        appendQuad();
        createAlignedRectangle(quad_idx, size, pos);
    }

    void createLine(std::uint32_t const index, Vec2f const p1, Vec2f const p2, float const width, sf::Color const color)
    {
        Vec2f const p1_p2  = p2 - p1;
        float const length = std::sqrt(p1_p2.x * p1_p2.x + p1_p2.y * p1_p2.y);
        Vec2f const v      = p1_p2 / length;
        Vec2f const n      = {-v.y, v.x};
        Vec2f const nv     = n * 0.5f * width;

        setVertex0Position(index, p1 + nv);
        setVertex1Position(index, p2 + nv);
        setVertex2Position(index, p2 - nv);
        setVertex3Position(index, p1 - nv);
        setQuadColor(index, color);
    }

    void clear()
    {
        m_vertices.clear();
        markAllDirty();
    }

    // ----- GPU SYNC -----
    /// Push pending CPU changes to the GPU. Call before drawing.
    void update()
    {
        if (m_dirty_min >= m_dirty_max) return; // nothing to update

        // Resize GPU buffer if CPU vector grew
        if (m_vb.getVertexCount() != m_vertices.size()) {
            resize(m_vertices.size());
        }

        std::size_t const count = m_dirty_max - m_dirty_min;
        (void) m_vb.update(m_vertices.data() + m_dirty_min, static_cast<uint32_t>(count), static_cast<uint32_t>(m_dirty_min));

        m_dirty_min = std::numeric_limits<std::size_t>::max();
        m_dirty_max = 0;
    }

    [[nodiscard]]
    sf::VertexBuffer const& asVertexBuffer() const
    {
        return m_vb;
    }

    [[nodiscard]]
    sf::Drawable const& asDrawable() const
    {
        return m_vb;
    }

    operator sf::Drawable const&() const
    {
        return m_vb;
    }
};

}
