#pragma once

#include <cassert>
#include <vector>

#include "../../simulation/render/render_configuration.hpp"
#include "neat/network.hpp"
#include "peztool/utils/interpolation/standard_interpolated_value.hpp"
#include "peztool/utils/render/card/card.hpp"
#include "peztool/utils/render/card/card_empty.hpp"
#include "peztool/utils/render/quad_vertex_array.hpp"
#include "peztool/utils/tostring.hpp"
#include "ui/ui_configuration.hpp"


struct NetworkRenderer final : sf::Transformable, sf::Drawable
{
    struct DrawableNode
    {
        Vec2f                  position;
        uint32_t               layer    = 0;
        pez::InterpolatedFloat value;
        uint32_t               depth    = 0;

        DrawableNode()
        {
            value.setInterpolationSpeed(10.0f);
            value.setInterpolationFunction(pez::InterpolationFunction::Linear);
            value.setValueDirect(0.0f);
        }
    };

    struct DrawableConnection
    {
        Vec2f                  start;
        Vec2f                  end;
        pez::InterpolatedFloat width;

        DrawableConnection()
        {
            width.setInterpolationSpeed(25.0f);
            width.setInterpolationFunction(pez::InterpolationFunction::Linear);
        }
    };

    struct NetworkArchitecture
    {
        std::vector<uint32_t> layers;
        uint32_t              max_layer_size = 0;

        void reset()
        {
            layers.clear();
        }
    };

    Vec2f node_spacing = {16.0f, 16.0f};
    float node_radius  = 9.0f;

    NetworkArchitecture architecture;

    sf::Text                 text_label;
    std::vector<std::string> labels;
    float                    label_offset = 0.0f;

    float margin = node_radius + 5.0f;
    nt::Network const* network{nullptr};
    std::vector<DrawableNode>       nodes;
    std::vector<DrawableConnection> connections;

    Vec2f size     = {};
    Vec2f position = {};

    pez::QuadVertexArray connections_va;

    float background_padding = 20.0f;

    pez::Card      background;
    pez::CardEmpty background_outline;

    bool disable_info = false;

    explicit
    NetworkRenderer(sf::Font const& font)
        : text_label{font, "", 16}
        , background{{}, ui::background_radius, render::background_color}
        , background_outline{{}, ui::outline_thickness, sf::Color::White, ui::outline_thickness}
    {
        text_label.setFillColor(sf::Color::White);

        background.setPosition(ui::outline_vec);
    }

    void initialize(nt::Network const& nw)
    {
        network = &nw;

        architecture.reset();
        nodes.clear();
        connections.clear();

        label_offset = 0.0f;
        for (auto const& l : labels) {
            text_label.setString(l);
            label_offset = std::max(label_offset + margin * 0.5f, text_label.getGlobalBounds().size.x);
        }

        // Create nodes
        float const total_padding = ui::outline_thickness + background_padding;
        uint32_t const layer_count = getMaxDepth() + 1;
        architecture.layers.resize(layer_count, 0);

        float const layer_width = static_cast<float>(layer_count) * (node_radius * 2.0f + node_spacing.x) - node_spacing.x;
        size.x = layer_width + 2.0f * total_padding;

        nodes.resize(nw.info.getNodeCount());
        for (uint32_t i{0}; i < nw.info.getNodeCount(); ++i) {
            auto& node = nodes[i];
            auto const& n = nw.slots[i].node;
            node.layer    = n.depth;
            /* Little hack to ensure the output layer is last even with no connections.
             * A better solution would be to do this directly when building the network. */
            if (i >= nw.info.inputs && i < nw.info.inputs + nw.info.outputs && n.depth == 0) {
                node.layer = 1;
            }
            //node.position.x = total_padding + label_offset + static_cast<float>(node.layer) * (node_radius * 2.0f + node_spacing.x);
            node.position.x = node_radius + static_cast<float>(node.layer) * (2.0f * node_radius + node_spacing.x);
            node.position.y = node_radius + static_cast<float>(architecture.layers[node.layer]) * (node_radius * 2.0f + (i ? node_spacing.y : 0.0f));
            ++architecture.layers[node.layer];
        }

        // Center layers
        auto const layer_size = std::max_element(architecture.layers.begin(), architecture.layers.end());
        float const max_layer_height = getLayerHeight(*layer_size);
        architecture.max_layer_size = *layer_size;

        size.y = max_layer_height + 2.0f * total_padding;

        for (auto& n : nodes) {
            // Center layers
            float const node_layer_height = getLayerHeight(architecture.layers[n.layer]);
            float const offset            = (max_layer_height - node_layer_height) * 0.5f;
            n.position.y += offset;
            n.position += sf::Vector2f{total_padding, total_padding};
        }

        // Create connections
        {
            uint32_t connection_idx = 0;
            uint32_t const node_count = nw.info.getNodeCount();
            for (uint32_t i{0}; i < node_count; ++i) {
                const uint32_t connection_count = nw.getNode(i).connection_count;
                for (uint32_t k{0}; k < connection_count; ++k) {
                    auto const& connection = nw.getConnection(connection_idx);
                    auto& c = connections.emplace_back();
                    c.start = nodes[i].position;
                    c.end   = nodes[connection.to].position;
                    ++connection_idx;
                }
            }

            assert(connection_idx == network->connection_count);
        }

        {
            connections_va.resize(connections.size());
            uint32_t i{0};
            for (auto const& c : connections) {
                connections_va.createLine(i, c.start, c.end, 2.0f, sf::Color::White);
                ++i;
            }
        }

        updateBackground();
    }

    void updateBackground()
    {
        background.size = size - 2.0f * ui::outline_vec;
        background.updateGeometry(false);
        background_outline.size = size;
        background_outline.updateGeometry(false);
    }

    void render(pez::RenderContext& context)
    {
        if (!network) {
            return;
        }

        context.draw(background_outline);
        context.draw(background);

        sf::Transform transform;
        transform.translate(position);

        context.draw(connections_va.asVertexArray(), transform);

        float constexpr node_outline_thickness = 2.0f;
        float constexpr node_padding = 1.0f;
        float constexpr node_total_padding = node_outline_thickness + node_padding;

        float const out_radius = node_radius + node_total_padding;
        sf::CircleShape shape{out_radius};
        shape.setOrigin({out_radius, out_radius});
        shape.setOutlineColor(sf::Color::White);
        shape.setFillColor(sf::Color::Black);
        shape.setOutlineThickness(node_outline_thickness);

        uint32_t node_idx = 0;
        for (auto const& n : nodes) {
            shape.setPosition(n.position);
            context.draw(shape, transform);

            float const radius = std::min(n.value.getCurrentValue(), 1.0f) * node_radius;
            sf::CircleShape shape_in{radius};
            shape_in.setOrigin({radius, radius});
            sf::Color const color = (n.value.getCurrentValue() > 0.0f) ? sf::Color{188, 226, 158} : sf::Color{255, 135, 135};
            shape_in.setFillColor(color);
            shape_in.setPosition(n.position);

            context.draw(shape_in, transform);

            ++node_idx;
        }

        float const total_padding = ui::outline_thickness + background_padding;
        float label_y = 4.0f;
        for (auto const& l : labels) {
            text_label.setString(l);
            float const width = text_label.getGlobalBounds().size.x;
            text_label.setPosition({total_padding + label_offset - width - 12.0f, total_padding + label_y});
            label_y += 2.0f * node_radius + node_spacing.y;
            context.draw(text_label, transform);
        }
    }

    void draw(sf::RenderTarget& target, sf::RenderStates states) const override
    {
        if (!network) {
            return;
        }

        states.transform *= getTransform();

        target.draw(background_outline, states);
        target.draw(background, states);

        //states.transform.translate(position);

        target.draw(connections_va.asVertexArray(), states);

        float constexpr node_outline_thickness = 2.0f;
        float constexpr node_padding = 1.0f;
        float constexpr node_total_padding = node_outline_thickness + node_padding;

        float const out_radius = node_radius + node_total_padding;
        sf::CircleShape shape{out_radius};
        shape.setOrigin({out_radius, out_radius});
        shape.setOutlineColor(sf::Color::White);
        shape.setFillColor(sf::Color::Black);
        shape.setOutlineThickness(node_outline_thickness);

        uint32_t node_idx = 0;
        for (auto const& n : nodes) {
            shape.setPosition(n.position);
            target.draw(shape, states);

            float const radius = std::min(n.value.getCurrentValue(), 1.0f) * node_radius;
            sf::CircleShape shape_in{radius};
            shape_in.setOrigin({radius, radius});
            sf::Color const color = (n.value.getCurrentValue() > 0.0f) ? sf::Color{188, 226, 158} : sf::Color{255, 135, 135};
            shape_in.setFillColor(color);
            shape_in.setPosition(n.position);

            target.draw(shape_in, states);

            ++node_idx;
        }
    }

    void update()
    {
        if (!network) {
            return;
        }

        if (connections.size() != network->connection_count) {
            std::cout << "Network mismatch, aborting" << std::endl;
            return;
        }
        for (uint32_t i{0}; i < network->connection_count; ++i) {
            auto& c = connections[i];

            c.width = static_cast<float>(network->getConnection(i).value) * 20.0f;
            float const sign = pez::sign(c.width.getCurrentValue());
            float const width = std::max(1.0f, std::min(node_radius, std::abs(c.width.getCurrentValue())));

            sf::Color const color = (sign > 0.0f) ? sf::Color{188, 226, 158} : sf::Color{255, 135, 135};
            connections_va.createLine(i, c.start, c.end, width, color);
        }

        {
            network->foreachNode([this](nt::Network::Node const& n, uint32_t i) {
                float value;
                if (i < network->info.inputs) {
                    value = static_cast<float>(n.sum);
                } else {
                    value = static_cast<float>(n.getValue());
                }
                nodes[i].value.setValueDirect(pez::clampAmplitude(value, 1.0f));
            });
        }
    }

    // Utils //////////////////////////

    [[nodiscard]]
    uint32_t getMaxDepth() const
    {
        return std::max(1u, network->getDepth());
    }

    [[nodiscard]]
    float getLayerHeight(uint32_t const height) const
    {
        return static_cast<float>(height) * (2.0f * node_radius + node_spacing.y) - node_spacing.y;
    }
};