#pragma once
#include <SFML/Graphics.hpp>

#include "peztool/gui/theme.hpp"
#include "peztool/gui/themed_widget.hpp"
#include "./top_menu_entry.hpp"


namespace ui
{
struct TopMenuBar : ThemedWidget
{
    using Ptr = std::shared_ptr<TopMenuBar>;

    Layout* menu_zone = nullptr;

    std::vector<Widget::Ptr> entries;

    explicit
    TopMenuBar()
    {
        setRoot<HorizontalLayout>(Size::stretch(), Size::fit(), theme::element_spacing, theme::element_spacing);
        setOverflowingChildren(true);

        menu_zone = createLayout<HorizontalLayout>(Size::fit(), Size::stretch(), 0.0f, theme::element_spacing);
    }

    TopMenuEntry::Ptr addMenu(std::string const& label)
    {
        auto const entry = createChildIn<TopMenuEntry>(menu_zone, label);
        entries.push_back(entry);
        return entry;
    }

    bool onClick(sf::Mouse::Button const, Vec2f const) override
    {
        return true;
    }

    void clearEntries()
    {
        for (auto const& entry : entries) {
            detach(entry);
        }
        entries.clear();
    }
};
}
