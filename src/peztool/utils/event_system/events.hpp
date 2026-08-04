#pragma once
#include <memory>
#include <vector>
#include <functional>
#include <SFML/Window/Window.hpp>

#include "./event_handler.hpp"


namespace pez
{

ADD_KEY_EXTRACTOR(sf::Keyboard::Key, sf::Event::KeyPressed, code)
ADD_KEY_EXTRACTOR(sf::Keyboard::Key, sf::Event::KeyReleased, code)
ADD_KEY_EXTRACTOR(sf::Mouse::Button, sf::Event::MouseButtonPressed, button)
ADD_KEY_EXTRACTOR(sf::Mouse::Button, sf::Event::MouseButtonReleased, button)

/**
 *
 */
class EventSystem
{
public:
    using KeyPressCallback     = DispatchEventHandler<sf::Keyboard::Key, sf::Event::KeyPressed>::Callback;
    using KeyReleaseCallback   = DispatchEventHandler<sf::Keyboard::Key, sf::Event::KeyReleased>::Callback;
    using MousePressCallback   = DispatchEventHandler<sf::Mouse::Button, sf::Event::MouseButtonPressed>::Callback;
    using MouseReleaseCallback = DispatchEventHandler<sf::Mouse::Button, sf::Event::MouseButtonReleased>::Callback;

    explicit
    EventSystem()
    {
        m_key_press_handler     = addProcessor<DispatchEventHandler<sf::Keyboard::Key, sf::Event::KeyPressed>>();
        m_key_release_handler   = addProcessor<DispatchEventHandler<sf::Keyboard::Key, sf::Event::KeyReleased>>();
        m_mouse_press_handler   = addProcessor<DispatchEventHandler<sf::Mouse::Button, sf::Event::MouseButtonPressed>>();
        m_mouse_release_handler = addProcessor<DispatchEventHandler<sf::Mouse::Button, sf::Event::MouseButtonReleased>>();
    }

    template<typename TEvent>
    void addCallback(std::function<void(TEvent const&)> callback)
    {
        m_event_processors.push_back(std::make_unique<GenericEventCallback<TEvent>>(std::move(callback)));
    }

    void processEvents(sf::Window& window) const
    {
        while (std::optional<sf::Event> const& event = window.pollEvent()) {
            (void) tryProcessEvent(*event);
        }
    }

    bool tryProcessEvent(sf::Event const& event) const
    {
        for (auto const& processor : m_event_processors) {
            if (processor->tryProcess(event)) {
                return true;
            }
        }
        return false;
    }

    void onKeyPressed(sf::Keyboard::Key const key, KeyPressCallback const& callback) const
    {
        m_key_press_handler->add(key, callback);
    }

    void onKeyReleased(sf::Keyboard::Key const key, KeyReleaseCallback const& callback) const
    {
        m_key_release_handler->add(key, callback);
    }

    void onMousePressed(sf::Mouse::Button const button, MousePressCallback const& callback) const
    {
        m_mouse_press_handler->add(button, callback);
    }

    void onMouseReleased(sf::Mouse::Button const button, MouseReleaseCallback const& callback) const
    {
        m_mouse_release_handler->add(button, callback);
    }

    void onMouseMoved(std::function<void(sf::Event::MouseMoved)> callback)
    {
        addCallback<sf::Event::MouseMoved>(std::move(callback));
    }

    void onMouseWheelScrolled(std::function<void(sf::Event::MouseWheelScrolled)> callback)
    {
        addCallback<sf::Event::MouseWheelScrolled>(std::move(callback));
    }

private:
    std::vector<std::unique_ptr<IEventProcessor>> m_event_processors;

    DispatchEventHandler<sf::Keyboard::Key, sf::Event::KeyPressed>*          m_key_press_handler;
    DispatchEventHandler<sf::Keyboard::Key, sf::Event::KeyReleased>*         m_key_release_handler;
    DispatchEventHandler<sf::Mouse::Button, sf::Event::MouseButtonPressed>*  m_mouse_press_handler;
    DispatchEventHandler<sf::Mouse::Button, sf::Event::MouseButtonReleased>* m_mouse_release_handler;

    template<typename TEventProcessor>
    TEventProcessor* addProcessor()
    {
        auto processor = std::make_unique<TEventProcessor>();
        TEventProcessor* const ptr = processor.get();
        m_event_processors.push_back(std::move(processor));
        return ptr;
    }
};

}
