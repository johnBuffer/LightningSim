#pragma once
#include "peztool/utils/configuration_loader.hpp"


#define LOAD_PARAMETER(P) loadInto(loader, #P, &P)

struct Parameters
{
    explicit
    Parameters(cload::ConfigurationLoader const& loader)
    {
#ifndef DEMO
#endif
    }

    template<typename TType>
    static void loadInto(cload::ConfigurationLoader const& loader, std::string const& key, TType* const attribute)
    {
        if (loader.tryReadValueInto(key, attribute)) {
            std::cout << '"' << key << "\" loaded with value: " << *attribute << std::endl;
        } else {
            std::cout << "[WARNING] \"" << key << "\" could not be loaded, using default value of " << *attribute << std::endl;
        }
    }
};
