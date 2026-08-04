#pragma once
#include <SFML/Graphics.hpp>
#include <memory>

#include "../utils/render/blur/blur.hpp"
#include "../utils/render/card/shader.hpp"
#include "peztool/gcore.hpp"


class BlurGUI
{
public:
    static void initialize(sf::RenderTexture& texture) { s_instance = std::unique_ptr<BlurGUI>(new BlurGUI{texture}); }

    static void destroy() { s_instance = nullptr; }

    static void update()
    {
        // Current perf: 200us
        s_instance->updateInternal();
    }

    static void resize(Vec2u const new_size)
    {
        s_instance->blur.resizeTexture(new_size);
    }

private:
    inline static std::unique_ptr<BlurGUI> s_instance;
    sf::RenderTexture*                     src_texture;
    Blur                                   blur;

    explicit BlurGUI(sf::RenderTexture& texture)
        : src_texture{&texture}
        , blur{texture.getSize()}
    {
        CardShader::get().setTexture(texture.getTexture());
        blur.kernel.setRadius(1.0f);
    }

    void updateInternal()
    {
        src_texture->display();
        auto const& texture = blur.apply(src_texture->getTexture());
        CardShader::get().setTexture(texture);
    }
};
