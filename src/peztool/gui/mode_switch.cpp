#include "./mode_switch.hpp"


ModeSwitch::ModeSwitch()
    : font{*pez::GApp::getFont("font_medium")}
{
    m_root = setRoot<ui::HorizontalLayout>(ui::Size::fit(), ui::Size::fit(), 0.0f, ui::theme::element_spacing);

    background.setFillColor(ui::theme::background_color);
    background.setOutlineColor(ui::theme::color_primary);
    background.background.blur_background = true;
    background.background.setShadowSize(ui::theme::background_shadow);
    background.background.shadow_offset = ui::theme::shadow_offset;
    background.setOutlineThickness(s_outline_thickness);
    background.setOutlineColor(ui::theme::color_primary_40);

    selection_background.setColor(ui::theme::color_primary_40);
    selection_background.setShadowSize(0.0f);

    float constexpr speed{2.0f};
    selection_x.setInterpolationSpeed(speed);
    selection_x.useRealtime();
    selection_width.setInterpolationSpeed(speed);
    selection_width.useRealtime();
}

void ModeSwitch::setColor(sf::Color const color)
{
    m_color = color;
    background.setOutlineColor(pez::setAlpha(m_color, 40));
    selection_background.setColor(pez::setAlpha(m_color, 40));
    for (auto const& m : modes) {
        m.button->hover_color = pez::setAlpha(m_color, 10);
        m.button->text_label->setFillColor(m_color);
    }
}

void ModeSwitch::setCharacterSize(int32_t const char_size)
{
    m_character_size = char_size;
    for (auto const& m : modes) {
        m.button->text_label->setCharacterSize(m_character_size);
    }
}

void ModeSwitch::setPadding(float const padding)
{
    m_padding = padding;
    for (auto const& m : modes) {
        m.button->setPadding(m_padding);
    }
}

void ModeSwitch::setElementSpacing(float const spacing) const
{
    m_root->setMargins(0.0f, spacing);
}

void ModeSwitch::addMode(std::string const& label, std::function<void()> const& on_selected)
{
    size_t const idx = modes.size();
    modes.push_back({createChild<ui::Button>(sf::Color::Transparent, label, font), on_selected});
    auto const& mode = modes.back();
    mode.button->noShadow();
    mode.button->setPadding(m_padding);
    mode.button->hover_color = pez::setAlpha(m_color, 10);
    mode.button->text_label->setFillColor(m_color);
    mode.button->text_label->setCharacterSize(m_character_size);
    mode.button->setSizePolicy(ui::Axis::Vertical, ui::Size::stretch());
    mode.button->setOnClickCallback([this, idx] {
        select(idx);
    });
}

void ModeSwitch::onUpdate(float const)
{
    selection_background.setPosition({selection_x, s_outline_thickness + s_padding});
    selection_background.setWidth(selection_width);
    if (selected_mode == std::numeric_limits<size_t>::max()) {
        select(0);
    }

    if (!selection_x.isDone()) {
        float const ratio{1.0f - selection_x.getInterpolationRatio()};
        modes[selected_mode].button->hover_card.setScale({ratio, ratio});
    }

    if (m_next_select) {
        select(*m_next_select, false);
    }
}

void ModeSwitch::onDraw(sf::RenderTarget& target, sf::RenderStates const states) const
{
    target.draw(background, states);
    target.draw(selection_background, states);
}

void ModeSwitch::onLayoutResize(Vec2f const size)
{
    background.setOuterSize(size);
    background.setRadius(size.y * 0.5f);

    float const height = size.y - s_outline_vec.y;
    selection_background.setSize({0.0f, height});
    selection_background.setCornerRadius(height * 0.5f);

    for (auto const& m: modes) {
        auto& card = m.button->hover_card;
        card.setSize(card.size - s_outline_vec, true);
        card.setCornerRadius(card.size.y * 0.5f);
        card.setOrigin(card.size * 0.5f);
    }

    select(selected_mode, true);
}

void ModeSwitch::select(size_t const idx, bool force)
{
    if (!selection_x.isDone()) {
        m_next_select = idx;
        return;
    }
    if ((idx != selected_mode || force) && idx < modes.size()) {
        if (selected_mode < modes.size()) {
            modes[selected_mode].button->hover_card.setScale({1.0f, 1.0f});
        }
        selected_mode   = idx;
        selection_x     = modes[idx].button->getPosition().x + s_outline_vec.x * 0.5f;
        selection_width = modes[idx].button->getSize().x - s_outline_vec.x;
        modes[idx].on_selected();
    }
    m_next_select = std::nullopt;
}
