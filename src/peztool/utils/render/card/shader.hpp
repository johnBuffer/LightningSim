#pragma once
#include <iostream>
#include <string_view>

#include "../../vec.hpp"
#include "SFML/Graphics/Shader.hpp"


/// Samples the global blurred scene with a liquid-glass rim: UV is offset
/// along the rounded-rect normal near the card edge (inside the fill, not
/// the outline stroke). Vertex texCoords must store local-space position.
struct CardShader
{
    struct Configuration
    {
        Vec2f size           = {};
        float corner_radius  = 0.0f;
        /// How far from the edge (px) the bend is active
        float rim_width      = 8.0f;
        /// Max sample offset along the edge normal (px)
        float strength       = 28.0f;
        /// RGB split along the refraction direction
        float chroma         = 0.25f;
        /// Glass lift mixed into the refracted background
        float opacity        = 0.05f;
        /// Card rotation in radians — rotates local normals into screen space
        float rotation       = 0.0f;
    };

    static CardShader& get()
    {
        static CardShader shader;
        return shader;
    }

    void setTexture(sf::Texture const& texture)
    {
        m_shader.setUniform("texture_src", texture);
        m_shader.setUniform("texture_size", static_cast<Vec2f>(texture.getSize()));
    }

    static sf::Shader const* bind(Configuration const& conf)
    {
        auto& instance = get();
        instance.m_shader.setUniform("u_card_size", conf.size);
        instance.m_shader.setUniform("u_corner_radius", conf.corner_radius);
        instance.m_shader.setUniform("u_rim_width", conf.rim_width);
        instance.m_shader.setUniform("u_strength", conf.strength);
        instance.m_shader.setUniform("u_chroma", conf.chroma);
        instance.m_shader.setUniform("u_opacity", conf.opacity);
        instance.m_shader.setUniform("u_rotation", conf.rotation);
        return &instance.m_shader;
    }

    operator sf::Shader const*() const { return &m_shader; }

private:
    explicit CardShader()
    {
        // Vertex shader required: fragment-only programs do not receive
        // gl_TexCoord from the fixed pipeline on some drivers (e.g. macOS).
        if (!m_shader.loadFromMemory(s_vertex_src, s_fragment_src)) {
            std::cout << "ERROR: Failed to load card shader." << std::endl;
        }
    }

    sf::Shader m_shader;

    static constexpr std::string_view s_vertex_src = R"(
    void main()
    {
        gl_Position    = gl_ModelViewProjectionMatrix * gl_Vertex;
        // Pass raw local-space position from texCoords
        gl_TexCoord[0] = gl_MultiTexCoord0;
        gl_FrontColor  = gl_Color;
    })";

    static constexpr std::string_view s_fragment_src = R"(
    uniform sampler2D texture_src;
    uniform vec2      texture_size;
    uniform vec2      u_card_size;
    uniform float     u_corner_radius;
    uniform float     u_rim_width;
    uniform float     u_strength;
    uniform float     u_chroma;
    uniform float     u_opacity;
    uniform float     u_rotation;

    // Signed distance to rounded rect centered at origin (negative inside)
    float roundedBoxSDF(vec2 p, vec2 half_size, float radius)
    {
        vec2 q = abs(p) - (half_size - vec2(radius));
        return length(max(q, 0.0)) + min(max(q.x, q.y), 0.0) - radius;
    }

    // Outward unit normal of the rounded-rect SDF
    vec2 roundedBoxNormal(vec2 p, vec2 half_size, float radius)
    {
        vec2 q = abs(p) - (half_size - vec2(radius));
        vec2 n;
        if (q.x > 0.0 && q.y > 0.0) {
            n = normalize(q);
        } else if (q.x > q.y) {
            n = vec2(1.0, 0.0);
        } else {
            n = vec2(0.0, 1.0);
        }
        return n * sign(p);
    }

    void main()
    {
        vec2 local_pos = gl_TexCoord[0].xy;
        vec2 half_size = u_card_size * 0.5;
        vec2 p         = local_pos - half_size;
        float radius   = min(u_corner_radius, min(half_size.x, half_size.y));

        float dist = roundedBoxSDF(p, half_size, radius);
        float rim  = 1.0 - smoothstep(0.0, max(u_rim_width, 1e-3), -dist);
        float bend = rim * rim * (3.0 - 2.0 * rim);

        // 3D surface normal — XY tilts on the rim, Z faces the viewer in the center
        vec2 n_xy = roundedBoxNormal(p, half_size, radius) * bend;
        float n_z = sqrt(max(0.0, 1.0 - dot(n_xy, n_xy)));
        vec3 n    = normalize(vec3(n_xy, n_z));

        float c = cos(u_rotation);
        float s = sin(u_rotation);
        vec2 screen_n = vec2(
            n.x * c - n.y * s,
            n.x * s + n.y * c
        );

        // Pull background along the tilted normal — glass edge diffraction
        vec2 offset_px = screen_n * u_strength;
        vec2 screen_coord = gl_FragCoord.xy / texture_size;
        vec2 dir = offset_px / texture_size;

        float r = texture2D(texture_src, screen_coord + dir * (1.0 + u_chroma)).r;
        float g = texture2D(texture_src, screen_coord + dir).g;
        float b = texture2D(texture_src, screen_coord + dir * (1.0 - u_chroma)).b;
        vec3 glass = mix(vec3(r, g, b), vec3(1.0), u_opacity);

        gl_FragColor = vec4(glass, 1.0) * gl_Color;
    })";
};
