#pragma once
#include <cmath>

#include "../quad_vertex_array.hpp"


namespace pez
{
struct Scale final : public sf::Drawable, sf::Transformable
{
    /// The width of the large ticks
    static float constexpr large_tick_width = 1.0f;
    /// The width of the small ticks
    static float constexpr small_tick_width = 0.5f;
    /// A tick every @p tick_period values
    size_t tick_period = 100;
    /// A large tick every @p tick_large_period ticks
    size_t tick_large_period = 5;
    /// Target number of value ticks (Y axis); actual count follows nice steps
    size_t value_tick_count = 5;
    /// The size of the scale, if used with a chart, should match its size
    Vec2f size;
    /// The ticks geometry
    QuadVertexArray ticks;

    explicit
    Scale(Vec2f const size_ = {})
        : size{size_}
    {}

    void updateGeometry(Vec2f const x_range, Vec2f const y_range)
    {
        ticks.clear();
        if ((x_range.y - x_range.x) > 0) {
            generateAbscissaTicks(x_range);
            generateValueTicks(y_range);
            ticks.setAllQuadColor({255, 255, 255, 50});
        }
    }

    void draw(sf::RenderTarget& target, sf::RenderStates states) const override
    {
        states.transform *= getTransform();
        target.draw(ticks, states);
    }

    /// Iterates nice Y-axis steps. Non-const when the callback may mutate this Scale.
    template<typename TCallable>
    void foreachStep(Vec2f const extremes, TCallable&& callable)
    {
        foreachStepImpl(this, extremes, std::forward<TCallable>(callable));
    }

    /// Read-only overload for const Scale (callback must not mutate the scale).
    template<typename TCallable>
    void foreachStep(Vec2f const extremes, TCallable&& callable) const
    {
        foreachStepImpl(this, extremes, std::forward<TCallable>(callable));
    }

    [[nodiscard]]
    float getScaledY(float const value, Vec2f const extremes) const
    {
        return size.y - getNormalized(value, extremes) * size.y;
    }

    [[nodiscard]]
    float getScaledX(float const value, Vec2f const extremes) const
    {
        return getNormalized(value, extremes) * size.x;
    }

private:
    template<typename TSelf, typename TCallable>
    static void foreachStepImpl(TSelf* self, Vec2f const extremes, TCallable&& callable)
    {
        float const min_v = extremes.x;
        float const max_v = extremes.y;
        float const span  = max_v - min_v;
        if (span <= 0.0f || self->value_tick_count == 0) {
            return;
        }

        float const step  = niceStep(span / static_cast<float>(self->value_tick_count));
        float const first = std::ceil(min_v / step) * step;
        // Guard against floating-point drift past max.
        float const last = max_v + step * 1.0e-4f;

        for (float v = first; v <= last; v += step) {
            callable(v);
        }
    }

    /// Generates Y-axis ticks from auto-scaled extremes using nice step sizes
    void generateValueTicks(Vec2f const extremes)
    {
        foreachStep(extremes, [&](float const v) {
            ticks.appendAlignedRectangle(
                Vec2f{size.x, small_tick_width},
                Vec2f{size.x * 0.5f, getScaledY(v, extremes)}
            );
        });
    }

    /// Generates Y-axis ticks from auto-scaled extremes using nice step sizes
    void generateAbscissaTicks(Vec2f const extremes)
    {
        foreachStep(extremes, [&](float const v) {
            ticks.appendAlignedRectangle(
                Vec2f{small_tick_width, size.y},
                Vec2f{getScaledX(v, extremes), size.y * 0.5f}
            );
        });
    }

    [[nodiscard]]
    static float getNormalized(float const value, Vec2f const extremes)
    {
        float const width = extremes.y - extremes.x;
        return (width != 0.0f) ? (value - extremes.x) / width : 0.5f;
    }

    /// Round a rough step to 1 / 2 / 5 * 10^n
    [[nodiscard]]
    static float niceStep(float const rough)
    {
        if (rough <= 0.0f) {
            return 1.0f;
        }

        float const exp     = std::floor(std::log10(rough));
        float const pow10   = std::pow(10.0f, exp);
        float const frac    = rough / pow10;
        float       nice_frac;
        if (frac <= 1.0f) {
            nice_frac = 1.0f;
        } else if (frac <= 2.0f) {
            nice_frac = 2.0f;
        } else if (frac <= 5.0f) {
            nice_frac = 5.0f;
        } else {
            nice_frac = 10.0f;
        }
        return nice_frac * pow10;
    }
};
}
