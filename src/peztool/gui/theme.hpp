#pragma once
#include <SFML/Graphics/Color.hpp>

#include "../utils/color_utils.hpp"
#include "../utils/vec.hpp"

namespace ui::theme
{
constexpr sf::Color getColorAlphaPercent(sf::Color const color, float const percent) { return pez::setAlpha(color, static_cast<uint8_t>(percent * 0.01f * 255.0f)); }

float constexpr outline_thickness         = 1.0f;
float constexpr background_radius         = 20.0f;
float constexpr background_outline_shadow = 0.0f;
float constexpr background_shadow         = 10.0f;
Vec2f constexpr shadow_offset             = {0.0f, 5.0f};

sf::Color constexpr clear_color                  = {36, 34, 32};
sf::Color constexpr background_color             = {100, 100, 100};
sf::Color constexpr background_color_dark        = {20, 20, 20, 100};
sf::Color constexpr background_color_transparent = {background_color.r, background_color.g, background_color.g, 100};
//sf::Color constexpr color_primary                = {212, 163, 115};
sf::Color constexpr color_primary                = {150, 150, 150};
sf::Color constexpr color_secondary              = {77, 158, 221};
sf::Color constexpr color_primary_80             = getColorAlphaPercent(color_primary, 80);
sf::Color constexpr color_primary_60             = getColorAlphaPercent(color_primary, 60);
sf::Color constexpr color_primary_40             = getColorAlphaPercent(color_primary, 40);
sf::Color constexpr color_primary_20             = getColorAlphaPercent(color_primary, 20);
sf::Color constexpr color_primary_10             = getColorAlphaPercent(color_primary, 10);
sf::Color constexpr secondary_color              = {106, 225, 128};
sf::Color constexpr color_good                   = {138, 186, 108};
sf::Color constexpr color_danger                 = {228, 97, 81};
sf::Color constexpr color_warning                = {226, 188, 78};
sf::Color constexpr color_text_mid               = {80, 80, 80};
sf::Color constexpr color_text_title             = sf::Color::White;

sf::Color constexpr color_neutral{77, 74, 71};
sf::Color constexpr color_on{color_primary};
sf::Color constexpr color_off{163, 163, 163};
sf::Color constexpr color_text_primary{color_text_title};
sf::Color constexpr color_text_secondary{200, 200, 200};

float constexpr element_spacing = 10.0f;
float constexpr margin       = 20.0f;

int32_t constexpr text_label_big_size = 20;
int32_t constexpr text_label_med_size = 16;
int32_t constexpr text_label_small_size = 14;
int32_t constexpr text_value_size = 28;
int32_t constexpr text_value_small_size = 19;
int32_t constexpr text_title_size = 38;

}  // namespace ui::theme
