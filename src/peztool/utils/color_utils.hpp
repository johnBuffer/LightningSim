#pragma once
#include <cstdint>
#include <cmath>
#include "SFML/Graphics/Color.hpp"


namespace pez
{

template<typename TVec4>
TVec4 getVec(sf::Color const color)
{
    return {static_cast<float>(color.r),
            static_cast<float>(color.g),
            static_cast<float>(color.b),
            static_cast<float>(color.a)};
}

template<typename TVec3>
TVec3 getVec3(sf::Color const color)
{
    return {static_cast<float>(color.r),
            static_cast<float>(color.g),
            static_cast<float>(color.b)};
}

template<typename TVec3>
TVec3 getVec3Norm(sf::Color const color)
{
    float constexpr inv = 1.0f / 255.0f;
    return {static_cast<float>(color.r) * inv,
            static_cast<float>(color.g) * inv,
            static_cast<float>(color.b) * inv};
}

template<typename TVec4>
sf::Color getColor(TVec4 const vec)
{
    return {static_cast<uint8_t>(std::clamp(vec.x, 0.0f, 255.0f)),
            static_cast<uint8_t>(std::clamp(vec.y, 0.0f, 255.0f)),
            static_cast<uint8_t>(std::clamp(vec.z, 0.0f, 255.0f)),
            static_cast<uint8_t>(std::clamp(vec.w, 0.0f, 255.0f)),
    };
}

template<typename TVec3>
sf::Color getColorVec3(TVec3 const vec)
{
    return {static_cast<uint8_t>(std::clamp(vec.x, 0.0f, 255.0f)),
            static_cast<uint8_t>(std::clamp(vec.y, 0.0f, 255.0f)),
            static_cast<uint8_t>(std::clamp(vec.z, 0.0f, 255.0f))};
}

inline sf::Color getMix(sf::Color const color_from, sf::Color const color_to, float const ratio)
{
    auto const v_from = getVec<Vec4f>(color_from);
    auto const v_to = getVec<Vec4f>(color_to);
    return getColor(v_from * (1.0f - ratio) + v_to * ratio);
}

inline sf::Color setLuminance(sf::Color const color, float const ratio)
{
    auto const v = getVec<Vec4f>(color);
    sf::Color res = getColorVec3(v * ratio);
    res.a = color.a;
    return res;
}

constexpr sf::Color setAlpha(sf::Color const color, uint8_t const alpha)
{
    return {color.r, color.g, color.b, alpha};
}

constexpr uint8_t hexChar(char const c)
{
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    throw "Invalid hex character"; // Compile error if hit in constexpr
}

constexpr uint8_t hexByte(char const hi, char const lo)
{
    return static_cast<uint8_t>((hexChar(hi) << 4) | hexChar(lo));
}

constexpr sf::Color colorFromHex(const char* s)
{
    if (s[0] == '#') ++s;
    return {
        hexByte(s[0], s[1]),
        hexByte(s[2], s[3]),
        hexByte(s[4], s[5])
    };
}

}