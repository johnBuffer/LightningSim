#pragma once
#include <memory>
#include <SFML/Graphics.hpp>

#include "peztool/utils/event_system/events.hpp"
#include "peztool/utils/vec.hpp"

#include "layout/horizontal_layout.hpp"
#include "layout/layout.hpp"
#include "layout/simple_layout.hpp"
#include "layout/vertical_layout.hpp"

#include "./origin.hpp"

namespace ui
{

struct Widget : sf::Drawable, sf::Transformable
{
    /// Shorthand for handle to widget
    using Ptr = std::shared_ptr<Widget>;
    /// Parent
    Widget* parent = nullptr;
    /// Children widgets
    std::vector<Ptr> children;
    /// Currently hovered child
    Ptr active = nullptr;
    bool layout_override = false;
    bool passthrough = false;
    pez::EventSystem event_system;

    /// Constructor
    explicit
    Widget()
    {
        setRoot<SimpleLayout>(Vec2f{});
    }

    /// Constructor
    explicit
    Widget(Vec2f const size_, float const padding_ = 0.0f)
    {
        setRoot<SimpleLayout>(size_, padding_);
    }

    /// Constructor
    explicit
    Widget(Size const& width, Size const& height, float const padding_ = 0.0f)
    {
        setRoot<SimpleLayout>(width, height, padding_);
    }

    /// Default destructor
    virtual ~Widget() override
    {
        if (m_capturing_events) {
            autoCaptureRelease(this);
        }
    }

    virtual void onCreated()
    {

    }

    [[nodiscard]]
    Vec2f getSize() const
    {
        return m_size;
    }

    void attach(Ptr const& child)
    {
        attach(child, m_root_layout.get());
        child->unclickAll();
    }

    void attach(Ptr const& child, Layout* const layout)
    {
        if (layout) {
            Layout* const child_layout = child->m_root_layout.get();
            child_layout->parent = layout;
            layout->children.push_back(child_layout);
        }
    }

    [[nodiscard]]
    sf::Transform getGlobalTransform() const
    {
        if (parent) {
            return parent->getGlobalTransform() * getTransform();
        }
        return getTransform();
    }

    void setOriginMode(origin::Mode const origin)
    {
        setOrigin(getOriginPosition(origin));
    }

    [[nodiscard]]
    Vec2f getOriginPosition(origin::Mode const origin) const
    {
        return origin::getPosition(origin, m_size);
    }

    /// Skips children for the next onDraw call
    void skipChildrenDraw()
    {
        m_skip_draw_children = true;
    }

    bool tryProcessEvent(sf::Event const& event) const
    {
        // First check if there is a capturing widget
        if (m_event_capture_widget) {
            if (m_event_capture_widget->tryProcessEvent(event)) {
                return true;
            }
        }

        if (active) {
            if (!active->tryProcessEvent(event)) {
                return event_system.tryProcessEvent(event);
            }
            return true;
        }
        return event_system.tryProcessEvent(event);
    }

    /// The top level draw method, should not be called manually
    void draw(sf::RenderTarget& target, sf::RenderStates states) const override
    {
        if (!m_visible) {
            return;
        }
        // Apply local transform
        states.transform *= getTransform();
        // Draw this widget first
        onDraw(target, states);
        if (!m_skip_draw_children) {
            // Then draw its children
            for (auto& child : children) {
                child->draw(target, states);
            }
        }
        onDrawPost(target, states);
    }

    /// The widget specific draw
    virtual void onDraw(sf::RenderTarget& target, sf::RenderStates states) const {}

    /// The widget specific draw after its children
    virtual void onDrawPost(sf::RenderTarget& target, sf::RenderStates states) const {}

    virtual void render()
    {
        for (auto const& c : children) {
            c->render();
        }
    }

    virtual void onRender() { /* By default, widgets do not render anything */ }

    /// Checks if the provided position is within the widget
    [[nodiscard]]
    bool contains(Vec2f const pos) const
    {
        sf::FloatRect const bounding_box{{}, m_size};
        if (bounding_box.contains(getLocalPoint(pos)) || isClicked()) {
            // If the widget contains the position, it's done
            return true;
        }
        // If not, check if a child contains the position
        return m_overflowing_children && std::ranges::any_of(children, [this, pos](Ptr const& c) {
            if (c->isVisible()) {
                Vec2f const child_pos = getLocalPoint(pos);
                return c->contains(child_pos);
            }
            return false;
        });
    }

    void mouseEnter()
    {
        onMouseEnter();
    }

    void mouseExit()
    {
        if (active) {
            active->mouseExit();
            active = nullptr;
        }
        onMouseExit();
    }

    void refreshActive()
    {
        Widget* parent_ = parent;
        while (parent_) {

        }
    }

    void mouseMove(Vec2f const pos)
    {
        Vec2f const local_pos = getLocalPoint(pos);
        onMouseMove(local_pos);
        Vec2f const view_pos = getViewLocalPoint(local_pos);
        Ptr const hovered = getHoveredChild(view_pos);

        // Check if there is an active widget
        if (active) {
            if (hovered && (active != hovered) && !m_descendant_clicked) {
                active->mouseExit();
                active = nullptr;
            } else if (active->contains(view_pos)) {
                active->mouseMove(view_pos);
            } else {
                active->mouseExit();
                active = nullptr;
            }
        }

        // Not using an else because active may have been invalidated during previous if
        if (!active && hovered) {
            active = hovered;
            active->mouseEnter();
            active->mouseMove(view_pos);
        }
    }

    bool click(sf::Mouse::Button const button, Vec2f const pos)
    {
        Vec2f const local_pos = getLocalPoint(pos);
        if (active) {
            m_descendant_clicked = active->click(button, getViewLocalPoint(local_pos));
            if (m_descendant_clicked) {
                return true;
            }
        }
        m_clicked = onClick(button, local_pos);
        return m_clicked;
    }

    void unclick(sf::Mouse::Button const button, Vec2f const pos)
    {
        Vec2f const local_pos = getLocalPoint(pos);
        if (active) {
            active->unclick(button, local_pos);
            m_descendant_clicked = false;
        }
        if (m_clicked) {
            m_clicked = false;
            onUnclick(button, local_pos);
        }
        mouseMove(pos);
    }

    /** Called when the mouse moved inside the widget
     *
     * @param pos The local mouse position (relative to the widget's position)
     */
    virtual void onMouseMove(Vec2f const pos)
    {

    }

    virtual void onMouseEnter()
    {

    }

    virtual void onMouseExit()
    {

    }

    /**
     * @param button The pressed button
     * @param pos    The position relative to the widget's position
     * @return A flag telling if the click has been consumed by the widget
     */
    [[nodiscard]]
    virtual bool onClick(sf::Mouse::Button const button, Vec2f const pos)
    {
        return false;
    }

    virtual void onUnclick(sf::Mouse::Button const button, Vec2f const pos)
    {

    }

    void setAlignment(Align const alignment) const
    {
        m_root_layout->alignment = alignment;
    }

    /** Creates a non managed child widget.
     *  It has to be manually placed or attached to a layout explicitly.
     */
    template<typename TWidget, typename... Args>
    std::shared_ptr<TWidget> createNoAttach(Args&&... args)
    {
        auto w = std::make_shared<TWidget>(std::forward<Args>(args)...);
        w->parent = this;
        w->onCreated();
        children.push_back(w);
        return w;
    }

    template<typename TWidget, typename... Args>
    std::shared_ptr<TWidget> createChild(Args&&... args)
    {
        auto w = createNoAttach<TWidget>(std::forward<Args>(args)...);
        attach(w, m_root_layout.get());
        return w;
    }

    template<typename TWidget, typename... Args>
    std::shared_ptr<TWidget> createChildIn(Layout* const layout, Args&&... args)
    {
        auto w = createNoAttach<TWidget>(std::forward<Args>(args)...);
        attach(w, layout);
        return w;
    }

    [[nodiscard]]
    Vec2f getCenterPosition() const
    {
        return getPosition() + m_size * 0.5f - getOrigin();
    }

    void update(float const dt)
    {
        m_skip_draw_children = false;
        onUpdate(dt);
        for (auto const& child : children) {
            child->update(dt);
        }
    }

    virtual void onUpdate(float const dt)
    {

    }

    [[nodiscard]]
    bool isClicked() const
    {
        return m_clicked || m_descendant_clicked;
    }

    [[nodiscard]]
    bool isClicked(sf::Mouse::Button const button) const
    {
        return m_clicked && sf::Mouse::isButtonPressed(button);
    }

    void setVisible(bool const visible)
    {
        m_visible = visible;
    }

    [[nodiscard]]
    bool isVisible() const
    {
        return m_visible;
    }

    void setChildrenVisibility(bool const visible) const
    {
        for (auto const& child : children) {
            child->setVisible(visible);
        }
    }

    [[nodiscard]]
    Vec2f getEffectiveSize() const
    {
        return m_size.componentWiseMul(getScale());
    }

    virtual void onHiding()
    {
        // Does nothing by default
    }

    virtual void onShowing() { /* Does nothing by default */ }

    virtual Vec2f getSize()
    {
        return m_size;
    }

    void initializeLayout()
    {
        m_root_layout->initialized = false;
        m_root_layout->computeFitSize();
        m_root_layout->computeSlots(false);
        updateTransformFromLayout();
    }

    virtual void onLayoutUpdated() {}

    void updateTransformFromLayout()
    {
        if (!m_root_layout->initialized) {
            return;
        }
        m_size = m_root_layout->getFinalSize();
        // If no parent, then the widget is manually managed
        if (m_root_layout->parent && !layout_override) {
            setPosition(m_root_layout->position);
        }
        for (auto const& child : children) {
            child->updateTransformFromLayout();
        }
    }

    virtual void onLayoutResize(Vec2f const size)
    {
        // Does nothing by default
    }

    virtual void onLayoutMove(Vec2f const new_position)
    {
        // Does nothing by default
    }

    template<typename TLayout, typename... TArgs>
    TLayout* setRoot(TArgs&&... args)
    {
        std::unique_ptr<TLayout> new_layout = std::make_unique<TLayout>(std::forward<TArgs>(args)...);
        TLayout* layout_ptr = new_layout.get();
        m_root_layout = std::move(new_layout);
        m_root_layout->leaf = true;
        m_root_layout->on_resize_callback = [this] {
            m_size = m_root_layout->getFinalSize();
            onLayoutResize(m_size);
        };
        m_root_layout->on_move_callback = [this] {
            if (!layout_override) {
                setPosition(m_root_layout->position);
                onLayoutMove(getPosition());
            }
        };
        return layout_ptr;
    }

    void setRootSize(Vec2f const size_)
    {
        m_size = size_;
        m_root_layout->setSizePolicy(size_);
    }

    [[nodiscard]]
    Size::Policy getSizePolicy(Axis const axis) const
    {
        return m_root_layout->getSizePolicy(axis);
    }

    void setSizePolicy(Axis const axis, Size const& size_) const
    {
        m_root_layout->setSizePolicy(axis, size_);
    }

    void setSizePolicy(Size const& width_, Size const& height_) const
    {
        m_root_layout->setSizePolicy(Axis::Horizontal, width_);
        m_root_layout->setSizePolicy(Axis::Vertical, height_);
    }

    template<typename TLayout, typename... TArgs>
    TLayout* createLayout(TArgs&&... args)
    {
        return m_root_layout->create<TLayout>(std::forward<TArgs>(args)...);
    }

    [[nodiscard]]
    Vec2f getLayoutPosition() const
    {
        return m_root_layout->position;
    }

    void updateLayout()
    {
        m_root_layout->updateLayout();
    }

    void setDebugName(std::string const& name)
    {
        m_debug_name = name;
        m_root_layout->debug_name = m_debug_name;
    }

    void setPositionOverrideLayout(Vec2f const p)
    {
        layout_override = true;
        setPosition(p);
    }

    void resetLayoutPositionOverride()
    {
        layout_override = false;
    }

    void detach(Ptr const& child)
    {
        detach(child.get());
    }

    void detach(Widget const* const child)
    {
        for (auto it = children.begin(); it != children.end(); ++it) {
            if (it->get() == child) {
                Widget const* const w = it->get();
                w->m_root_layout->parent->remove(w->m_root_layout.get());
                children.erase(it);
                // If the child happens to be the active widget then reset it
                if (child == active.get()) {
                    active->unclickAll();
                    active = nullptr;
                }
                return;
            }
        }
        std::cout << "WARNING: The widget is not a child of this widget\n";
    }

    void requestLayoutRefresh(bool const refresh_children = false) const
    {
        m_root_layout->requestRefresh(refresh_children);
    }

    void layoutRefresh() const
    {
        m_root_layout->updateLayout();
    }

    void setOverflowingChildren(bool const overflowing)
    {
        m_overflowing_children = overflowing;
    }

    void setLayoutSize(Vec2f const size_)
    {
        auto* const root_layout = dynamic_cast<SimpleLayout*>(m_root_layout.get());
        if (!root_layout) {
            std::cout << "WARNING: The layout is not a simple layout\n";
            return;
        }
        root_layout->setSize(size_);
        onLayoutResize(size_);
    }

    void clearChildren()
    {
        children.clear();
        m_root_layout->children.clear();
        m_root_layout->slots.clear();
    }

    [[nodiscard]]
    bool isInitialized() const
    {
        return m_root_layout->initialized;
    }

    // --- Layout helpers ---
    [[nodiscard]]
    HorizontalLayout* createRow(Size const& width = Size::fit(), Size const& height = Size::fit()) const
    {
        return createRow(m_root_layout.get(), width, height);
    }

    [[nodiscard]]
    static HorizontalLayout* createRow(Layout* const parent_layout, Size const& width = Size::fit(), Size const& height = Size::fit())
    {
        return parent_layout->create<HorizontalLayout>(width, height, 0.0f, 40.0f);
    }

    [[nodiscard]]
    VerticalLayout* createColumn(Size const& width = Size::fit(), Size const& height = Size::fit()) const
    {
        return createColumn(m_root_layout.get(), width, height);
    }

    [[nodiscard]]
    static VerticalLayout* createColumn(Layout* const parent_layout, Size const& width = Size::fit(), Size const& height = Size::fit())
    {
        return parent_layout->create<VerticalLayout>(width, height, 0.0f, 20.0f);
    }

    [[nodiscard]]
    Vec2f getLocalPoint(Vec2f const point) const
    {
        return getTransform().getInverse().transformPoint(point);
    }

    [[nodiscard]]
    virtual Vec2f getViewLocalPoint(Vec2f const local_point) const
    {
        return local_point;
    }

    void captureEventsGlobal()
    {
        m_capturing_events = true;
        propagateCapture(this);
    }

    void captureEventsParent()
    {
        if (parent) {
            m_capturing_events = true;
            parent->m_event_capture_widget = this;
        }
    }

    void releaseEventsCapture()
    {
        propagateCapture(nullptr);
    }

private:
    /// If any mouse button is currently being pressed
    bool m_clicked = false;
    /// Whether this widget can have children outside out its bounds
    bool m_overflowing_children = false;
    /// If any descendant is being clicked
    bool m_descendant_clicked = false;
    /// Whether the widget is visible or not
    bool m_visible = true;
    /// Flag to skip children rendering
    bool m_skip_draw_children = false;
    /// The widget's size
    Vec2f m_size;

    /// The widget that captures event, its handler will be called before all the other
    Widget* m_event_capture_widget = nullptr;
    bool    m_capturing_events = false;

    /// Name for debug purposes
    std::string m_debug_name = "Widget";
    std::unique_ptr<Layout> m_root_layout;

    Ptr getHoveredChild(Vec2f const local_pos)
    {
        // Currently not taking order into account. Should be last checked first but I will
        // assume that there is no overlap
        for (auto it{children.rbegin()}; it != children.rend(); ++it) {
            auto const& child{*it};
            if (child->isVisible() && !child->passthrough && child->contains(local_pos)) {
                return child;
            }
        }

        return nullptr;
    }

    void propagateCapture(Widget* const w)
    {
        if (parent) {
            parent->propagateCapture(w);
        } else if (w != this) {
            m_event_capture_widget = w;
        }
    }

    void autoCaptureRelease(Widget* const w)
    {
        if (w == m_event_capture_widget) {
            m_event_capture_widget = nullptr;
        }

        if (parent) {
            parent->autoCaptureRelease(w);
        }
    }

    void unclickAll()
    {
        m_clicked = false;
        for (auto const& child : children) {
            child->unclickAll();
        }
    }
};

}
