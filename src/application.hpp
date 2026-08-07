#pragma once
#include "peztool/gapp.hpp"
#include "peztool/gui/carousel.hpp"
#include "peztool/gui/theme.hpp"
#include "peztool/system/app_framework.hpp"
#include "ui/viewer/simulation_viewer.hpp"


struct LightningSim : pez::AppFramework
{
    SimulationViewer::Ptr viewer;

    explicit LightningSim(sf::RenderWindow& window)
        : AppFramework{window}
    {
        auto& event_handler = pez::GApp::getEventHandler();
        event_handler.addCallback<sf::Event::Closed>([](sf::Event::Closed) {
            pez::GApp::close();
        });
        event_handler.onKeyPressed(sf::Keyboard::Key::Escape, [](sf::Event::KeyPressed) {
            pez::GApp::close();
        });
        event_handler.addCallback<sf::Event::Resized>([this, &window](sf::Event::Resized const& e) {
            auto const          new_size = static_cast<Vec2f>(e.size);
            sf::FloatRect const visibleArea({}, new_size);
            window.setView(sf::View(visibleArea));
            m_root->setViewportSize(new_size);
            m_root->initializeLayout();
            BlurGUI::resize(e.size);
        });
        loadResources();
        m_root->setClearColor({50, 50, 50});
    }

    void onInitializeGUI() override
    {
        viewer = m_root->createChild<SimulationViewer>();

        setGUIScale(1.5f);
    }

    void onExit() override
    {
    }

    static void loadResources()
    {
        pez::ResourcesStore& store = pez::GApp::getResourceStore();
        // Fonts
        store.registerFont("res/roboto_regular.ttf", "font_regular");
        store.registerFont("res/roboto_medium.ttf", "font_medium");
        // Textures
        store.registerTexture("res/soft_circle.png", "light");
        store.registerTexture("res/soft_circle_dark.png", "dark");
        store.registerTexture("res/arrow.png", "field_arrow");
    }

    void onTick() override
    {

    }
};
