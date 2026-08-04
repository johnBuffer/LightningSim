#pragma once
#include <SFML/Graphics.hpp>
#include <iostream>
#include <thread>

#include "peztool/peztool.hpp"
#include "peztool/system/static_interface.hpp"
#include "peztool/utils/configuration_loader.hpp"
#include "peztool/utils/resources.hpp"
#include "peztool/utils/vec.hpp"
#include "system/app_framework.hpp"
#include "utils/event_system/events.hpp"


namespace pez
{
/** This class wraps the window and GUI
 *
 */
class App
{
public:
    App(std::string const& title, std::string const& conf_filename)
    {
        loadConfiguration(conf_filename);
        m_window.setTitle(title);
        setMouseCursorVisible(true);

        // Create default singletons
        GlobalInstance<App>::instance = this;
    }

    void setWindowFrameRateLimit(uint32_t const frame_rate_limit)
    {
        m_window.setFramerateLimit(frame_rate_limit);
    }

    void toggleMaxFramerate()
    {
        unlockFramerate(!m_frame_rate_unlocked);
    }

    void unlockFramerate(bool const unlock)
    {
        if (unlock == m_frame_rate_unlocked) {
            return;
        }
        m_frame_rate_unlocked = unlock;
        if (!m_frame_rate_unlocked) {
            m_window.setFramerateLimit(GCore::getSimulationTickRate());
        } else {
            m_window.setFramerateLimit(0);
        }
    }

    void lockFramerate()
    {
        m_window.setFramerateLimit(GCore::getSimulationTickRate());
        m_frame_rate_unlocked = false;
    }

    void setMouseCursorVisible(bool const b)
    {
        m_window.setMouseCursorVisible(b);
    }

    /// Closes the window and stops the application
    void close()
    {
        m_window.close();
    }

    template<typename TLoop>
    void registerLoop()
    {
        static_assert(std::is_base_of_v<AppFramework, TLoop>, "The loop has to be derived from AppFramework");

        auto&        core = Singleton<Core>::get();
        TLoop* const loop = core.registerLoop<TLoop>(m_window);
        m_app_loop = loop;
        loop->initializeGUI();
        loop->createDefaultControls(m_event_handler);
        setWindowFrameRateLimit(loop->getTickRate());
        while (m_window.isOpen()) {
            processEvents(loop);
            core.executeMainLoop(loop->getDt());
        }
        loop->onExit();
        core.exit();
    }

private:
    friend struct GApp;

    sf::RenderWindow           m_window;
    Vec2u                      m_render_size;
    ResourcesStore             m_resources;
    EventSystem                m_event_handler;
    cload::ConfigurationLoader m_configuration;
    AppFramework const*        m_app_loop = nullptr;

    bool m_frame_rate_unlocked = false;

    /// Reads configuration file and sets the app accordingly
    void loadConfiguration(std::string const& conf_filename)
    {
        // Load user configuration
        m_configuration.loadFromFile(conf_filename);
        // Load window size
        Vec2u window_size{1600, 900};
        m_configuration.tryReadSequenceIntoArray<2>("window_size", &window_size.x);
        m_render_size = window_size;
        // Load state (fullscreen or windowed)
        auto const      fullscreen = m_configuration.tryGetValueAs<bool>("fullscreen").value_or(false);
        sf::State const state{fullscreen ? sf::State::Fullscreen : sf::State::Windowed};
        // Set AA level
        sf::ContextSettings settings{};
        settings.antiAliasingLevel = 8;
        // Create the window
        m_window.create(sf::VideoMode{{window_size.x, window_size.y}}, "", sf::Style::Default, state, settings);
        auto const thread_count = m_configuration.tryGetValueAs<size_t>("thread_count");
        initializeCore(thread_count.value_or(2));
    }

    static void initializeCore(size_t const thread_count)
    {
        // The number of threads to use
        size_t thread_to_use;
        if (thread_count > 1) {
            thread_to_use = thread_count - 1;
        } else if (thread_count == 0) {
            thread_to_use = std::thread::hardware_concurrency();
        } else {
            // Using 1 thread causes deadlocks
            thread_to_use = 2;
        }
        std::cout << "Using " << thread_to_use << " threads for multithreading." << std::endl;
        Singleton<Core>::create(thread_to_use);
    }

    template<typename TLoop>
    void processEvents(TLoop const* const loop)
    {
        while (std::optional<sf::Event> const& event = m_window.pollEvent()) {
            if (!loop->tryProcessEvent(*event)) {
                (void) m_event_handler.tryProcessEvent(*event);
            }
        }
    }
};
}  // namespace pez
