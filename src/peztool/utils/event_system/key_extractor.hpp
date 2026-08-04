#pragma once

namespace pez
{

template<typename, typename>
struct KeyExtractor
{

};

#define ADD_KEY_EXTRACTOR(TKey, TEvent, member) \
template<>                                      \
struct KeyExtractor<TKey, TEvent>               \
{                                               \
    static TKey getKey(TEvent const& e)         \
    {                                           \
        return e.member;                        \
    }                                           \
};

}