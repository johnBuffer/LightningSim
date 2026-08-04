#pragma once
#include "../gcore.hpp"


template<typename TEntity, typename TCallback>
void parallelForeachEnumerate(siv::Vector<TEntity>& v, TCallback&& callback)
{
    auto&      data  = v.getData();
    auto const count = v.size();

    auto& tp{pez::GCore::getThreadPool()};
    tp.dispatch(count, [&data, callback](uint32_t const start, uint32_t const end) {
        for (uint32_t i{start}; i < end; ++i) {
            callback(i, data[i]);
        }
    });
}


template<typename TEntity, typename TCallback>
void parallelForeachEnumerate(siv::Vector<TEntity> const& v, TCallback&& callback)
{
    auto const& data  = v.getData();
    auto const  count = data.size();
    auto&       tp{pez::GCore::getThreadPool()};
    tp.dispatch(count, [&data, callback](uint32_t const start, uint32_t const end) {
        for (uint32_t i{start}; i < end; ++i) {
            callback(i, data[i]);
        }
    });
}


template<typename TEntity, typename TCallback>
void parallelForeach(siv::Vector<TEntity>& v, TCallback&& callback)
{
    auto&      data  = v.getData();
    auto const count = data.size();

    auto& tp{pez::GCore::getThreadPool()};
    tp.dispatch(count, [&data, callback](uint32_t const start, uint32_t const end) {
        for (uint32_t i{start}; i < end; ++i) {
            callback(data[i]);
        }
    });
}
