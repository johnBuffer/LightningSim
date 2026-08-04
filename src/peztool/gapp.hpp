#pragma once
#include "./app.hpp"


namespace pez
{

struct GApp
{
    [[nodiscard]]
    static ResourcesStore& getResourceStore()
    {
        return GlobalInstance<App>::instance->m_resources;
    }

    [[nodiscard]]
    static sf::Font const* getFont(std::string const& font_name)
    {
        return getResourceStore().getFont(font_name);
    }

    [[nodiscard]]
    static sf::Texture const* getTexture(std::string const& texture_name)
    {
        return getResourceStore().getTexture(texture_name);
    }

    [[nodiscard]]
    static EventSystem& getEventHandler()
    {
        return GlobalInstance<App>::instance->m_event_handler;
    }

    static void toggleMaxFramerate()
    {
        GlobalInstance<App>::instance->toggleMaxFramerate();
    }

    static void unlockFramerate(bool const lock)
    {
        GlobalInstance<App>::instance->unlockFramerate(lock);
    }

    static bool isFramerateUnlocked()
    {
        return GlobalInstance<App>::instance->m_frame_rate_unlocked;
    }

    static void close()
    {
        GlobalInstance<App>::instance->close();
    }

    static cload::ConfigurationLoader const& getConfigurationLoader()
    {
        return GlobalInstance<App>::instance->m_configuration;
    }

    static size_t getUpdateTime()
    {
        return GlobalInstance<App>::instance->m_app_loop->getUpdateTimeUs();
    }

    static size_t getRenderTime()
    {
        return GlobalInstance<App>::instance->m_app_loop->getRenderTimeUs();
    }
};

}