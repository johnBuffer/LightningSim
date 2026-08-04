#pragma once
#include "./widget.hpp"
#include "peztool/utils/render/chart/scale.hpp"
#include "peztool/utils/render/chart/smooth_line_chart.hpp"


namespace ui
{

template<typename TChart>
struct ChartWidget final : Widget
{
    using Ptr = std::shared_ptr<ChartWidget>;

    TChart     chart;
    pez::Scale scale;

    sf::Font const& label_font;

    bool draw_scale = true;

    bool need_geometry_update = false;

    explicit ChartWidget(Size const& width, Size const& height)
        : Widget{width, height, 0.0f}
        , label_font{*pez::GApp::getFont("font_regular")}
    {
        setDebugName("Chart");
    }

    void onDraw(sf::RenderTarget& target, sf::RenderStates states) const override
    {
        states.texture = nullptr;
        if (draw_scale) {
            target.draw(scale, states);
        }
        target.draw(chart, states);

        if (!draw_scale) {
            return;
        }

        sf::Text text{label_font};
        text.setCharacterSize(ui::theme::text_label_small_size);
        text.setFillColor(sf::Color::Black);

        float constexpr padding = 5.0f;
        pez::Card label_card{{}, padding, {200, 200, 200}};
        label_card.setShadowSize(8.0f);
        label_card.shadow_offset = {0.0f, 4.0f};

        Vec2f const chart_size     = chart.size;

        auto const x_range = static_cast<Vec2f>(chart.getRangeIndexes());
        scale.foreachStep(x_range, [&](float const value) {
            text.setString(std::format("{:.0f}", value));
            auto const  bounds = text.getLocalBounds();
            Vec2f const position{scale.getScaledX(value, x_range) - bounds.size.x * 0.5f - bounds.position.x,
                                 chart_size.y - bounds.size.y - bounds.position.y - padding};

            Vec2f const card_size{bounds.size + 2.0f * Vec2f{padding, padding}};
            bool const  left_side_ok  = position.x - card_size.x * 0.5f > theme::margin;
            bool const  right_side_ok = position.x + card_size.x * 0.5f < chart_size.x - theme::margin;
            if (left_side_ok && right_side_ok) {
                label_card.setSize(card_size);
                label_card.setPosition(bounds.position + position - Vec2f{padding, padding});
                target.draw(label_card, states);

                text.setPosition(position);
                target.draw(text, states);
            }
        });

        label_card.setColor(chart.color);
        Vec2f const y_range = chart.extremes;
        scale.foreachStep(y_range, [&](float const value) {
            text.setString(std::format("{:.1f}", value));
            auto const  bounds = text.getLocalBounds();
            Vec2f const position{2.0f * padding, -bounds.position.y - bounds.size.y * 0.5f + chart.getScaledY(value)};

            Vec2f const card_size{bounds.size + 2.0f * Vec2f{padding, padding}};
            bool const  top_side_ok = position.y - card_size.y * 0.5f > 0.0f;
            bool const  bot_side_ok = position.y + card_size.y * 0.5f < chart_size.y;

            if (top_side_ok && bot_side_ok) {
                label_card.setSize(bounds.size + 2.0f * Vec2f{padding, padding});
                label_card.setPosition(bounds.position + position - Vec2f{padding, padding});
                target.draw(label_card, states);

                text.setPosition(position);
                target.draw(text, states);
            }
        });
    }

    void addValue(float const x, bool const skip_geometry_update)
    {
        chart.addValue(x, skip_geometry_update);
        scale.updateGeometry(static_cast<Vec2f>(chart.getRangeIndexes()), chart.extremes);
    }

    void clear()
    {
        chart.clear();
        scale.updateGeometry(static_cast<Vec2f>(chart.getRangeIndexes()), chart.extremes);
    }

    void setColor(sf::Color const color)
    {
        chart.setColor(color);
    }

    void setMaxValueCount(size_t const count)
    {
        chart.values.setCapacity(count);
    }

    void setPeriodX(size_t const p)
    {
        scale.tick_period = p;
    }

    float getCurrentValue() const
    {
        return chart.values.get();
    }

    void onLayoutResize(Vec2f const size) override
    {
        chart.setSize(size);
        scale.size = size;
        /*if (line_chart.values.getCount() == 0) {
            addValue(0.0f, false);
        }*/
    }
};
}  // namespace ui
