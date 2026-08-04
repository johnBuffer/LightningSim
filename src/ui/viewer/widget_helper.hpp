#pragma once
#include "peztool/gui/render/layer.hpp"
#include "peztool/utils/event_system/events.hpp"


inline void addZoomOnScroll(pez::EventSystem& event_system, pez::Viewport& viewport)
{
    event_system.addCallback<sf::Event::MouseWheelScrolled>([&viewport](sf::Event::MouseWheelScrolled const& event) {
        float constexpr zoom{1.1f};
        if (event.delta == 0.0f) {
            return;
        }
        viewport.zoom(event.delta > 0.0f ?  zoom : 1.0f / zoom);
    });
}