#pragma once
#include <vector>
#include <array>


namespace pez
{
template<typename T>
struct Grid
{
    struct HitPoint
    {
        const T* cell;
        float dist;

        HitPoint()
            : cell(nullptr)
            , dist(0.0f)
        {}
    };

    int32_t width{};
    int32_t height{};
    std::vector<T> data;

    Grid() = default;

    Grid(int32_t const width_, int32_t const height_)
    {
        resize(width_, height_);
    }

    void resize(int32_t const width_, int32_t const height_)
    {
        width = width_;
        height = height_;
        data.resize(width * height);
    }

    template<typename Vec2Type>
    bool checkCoord(Vec2Type const& v) const
    {
        return checkCoord(static_cast<int32_t>(v.x), static_cast<int32_t>(v.y));
    }

    [[nodiscard]]
    bool checkCoord(int32_t const x, int32_t const y) const
    {
        return (x > 0) && (x < (width - 1)) &&
               (y > 0) && (y < (height - 1));
    }

    const T& get(int32_t const x, int32_t const y) const
    {
        return data[y * width + x];
    }

    template<typename Vec2Type>
    T& get(const Vec2Type& v)
    {
        return get(static_cast<int32_t>(v.x), static_cast<int32_t>(v.y));
    }

    template<typename Vec2Type>
    T const& get(const Vec2Type& v) const
    {
        return get(static_cast<int32_t>(v.x), static_cast<int32_t>(v.y));
    }

    template<typename Vec2Type>
    const T& getWrap(Vec2Type v) const
    {
        return getWrap(v.x, v.y);
    }

    T& get(int32_t const x, int32_t const y)
    {
        return data[y * width + x];
    }

    template<typename Vec2Type>
    void set(const Vec2Type& v, const T& obj)
    {
        set(v.x, v.y, obj);
    }

    void set(int32_t const x, int32_t const y, const T& obj)
    {
        data[y * width + x] = obj;
    }

    /** Iterates on all cells
     *
     * @tparam TCallable Inferred, the callable's type
     * @param callable The callback to use for each cell, required signature void(int32_t x, int32_t y)
     */
    template<typename TCallable>
    void forEachCell(TCallable&& callable)
    {
        for (int32_t y{0}; y < height; ++y) {
            for (int32_t x{0}; x < width; ++x) {
                callable(x, y, get(x, y));
            }
        }
    }
};
}
