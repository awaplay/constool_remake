// constool - Widget: the base class of everything on screen.
//
// Ownership: a parent owns its children (std::unique_ptr). User code keeps raw pointers
// returned by add<T>(). removeChild()/clearChildren() defer destruction to the end of the
// current event-loop iteration when an Application exists, so a widget may safely remove
// itself (or its parent) from inside its own event handler.
//
// Coordinates: bounds() is in the parent's local space (0,0 = parent's top-left corner).
// Children are laid out inside the parent's contentRect(), drawn clipped to it, and shifted
// by -scrollOffset() of the parent. Painter calls and MouseEvents use local coordinates.
//
// Key dispatch (see Application): starting at the focused widget of the active window and
// bubbling to the window, each widget first tries its key bindings (bind()) and then onKey().
// The first one returning true stops the event.
#pragma once

#include <functional>
#include <memory>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "constool/core/event.hpp"
#include "constool/core/layout.hpp"
#include "constool/core/painter.hpp"
#include "constool/core/theme.hpp"
#include "constool/core/types.hpp"

namespace ct {

class Application;
class Window;

using TimerId = uint64_t;

class Widget {
public:
    Widget();
    virtual ~Widget();
    Widget(const Widget&) = delete;
    Widget& operator=(const Widget&) = delete;

    // ------------------------------------------------------------------ tree
    template <class T, class... Args>
    T* add(Args&&... args) {
        auto p = std::make_unique<T>(std::forward<Args>(args)...);
        T* raw = p.get();
        addChild(std::move(p));
        return raw;
    }
    Widget* addChild(std::unique_ptr<Widget> child);
    Widget* insertChild(size_t index, std::unique_ptr<Widget> child);
    std::unique_ptr<Widget> takeChild(Widget* child);    // detach without destroying (nullptr if not a child)
    void removeChild(Widget* child);                      // detach + destroy (deferred, see above)
    void clearChildren();
    Widget* parent() const { return parent_; }
    const std::vector<std::unique_ptr<Widget>>& children() const { return children_; }
    size_t childCount() const { return children_.size(); }
    Widget* childAt(size_t i) const { return i < children_.size() ? children_[i].get() : nullptr; }
    int indexOf(const Widget* child) const;
    Widget* root();                                       // top-most ancestor (or this)
    Window* window() const;                               // root if it is a Window, else nullptr
    Application* app() const;                             // the Application singleton (may be nullptr)
    bool isAncestorOf(const Widget* w) const;             // true if w is a (strict) descendant

    // ------------------------------------------------------------------ identity
    void setId(std::string id) { id_ = std::move(id); }
    const std::string& id() const { return id_; }
    Widget* findById(std::string_view id);                // depth-first, includes this
    template <class T> T* find(std::string_view id) { return dynamic_cast<T*>(findById(id)); }

    // ------------------------------------------------------------------ geometry
    void setBounds(const Rect& r);       // if the size changed: onResize() then layout()
    const Rect& bounds() const { return bounds_; }
    int width() const { return bounds_.w; }
    int height() const { return bounds_.h; }
    Size size() const { return bounds_.size(); }
    Rect localRect() const { return {0, 0, bounds_.w, bounds_.h}; }
    virtual Rect contentRect() const;    // local area for children; default localRect() inset by padding()
    void setPadding(const Margins& m);
    const Margins& padding() const { return padding_; }
    virtual Point scrollOffset() const { return {0, 0}; }   // children shift by -scrollOffset()
    Rect screenRect() const;             // absolute (screen) rectangle, accounting for scroll offsets
    Point mapToScreen(Point local) const;
    Point mapFromScreen(Point screen) const;
    // Visible part of this widget on screen (intersection with all ancestors' content clips).
    Rect visibleScreenRect() const;

    // ------------------------------------------------------------------ layout
    void setLayout(std::unique_ptr<Layout> layout);
    Layout* layoutManager() const { return layout_.get(); }
    void setWidthHint(const Constraint& c) { widthHint_ = c; requestParentLayout(); }
    void setHeightHint(const Constraint& c) { heightHint_ = c; requestParentLayout(); }
    void setHints(const Constraint& w, const Constraint& h) { widthHint_ = w; heightHint_ = h; requestParentLayout(); }
    const Constraint& widthHint() const { return widthHint_; }
    const Constraint& heightHint() const { return heightHint_; }
    // Preferred size in cells; -1 in a dimension = no preference (flexible). Default: the
    // layout manager's preferred size plus padding, or (-1,-1).
    virtual Size preferredSize() const;
    virtual void layout();               // default: layoutManager()->apply(*this, contentRect())
    virtual void onResize() {}           // size changed (before layout())
    void requestLayout();                // re-run layout() before the next paint
    void requestParentLayout();          // the parent's layout depends on our hints/preferred size
    bool needsLayout() const { return needsLayout_; }
    void layoutIfNeeded();               // framework: run pending layouts in this subtree

    // ------------------------------------------------------------------ state
    void setVisible(bool v);
    bool isVisible() const { return visible_; }           // own flag
    bool isShown() const;                                 // own + all ancestors visible
    void show() { setVisible(true); }
    void hide() { setVisible(false); }
    void setEnabled(bool e);
    bool isEnabled() const;                               // own + all ancestors enabled
    bool isSelfEnabled() const { return enabled_; }
    void setFocusable(bool f);
    bool isFocusable() const { return focusable_; }
    bool canFocus() const;                                // focusable && shown && enabled
    bool focus();                                         // become the focused widget of window()
    bool hasFocus() const;                                // focused widget of an *active* window
    bool isFocusedInWindow() const;                       // focused widget of its window (active or not)
    bool focusWithin() const;                             // hasFocus() on this or a descendant
    void setHelpText(std::string t) { helpText_ = std::move(t); }
    const std::string& helpText() const { return helpText_; }
    void setToolTip(std::string t) { toolTip_ = std::move(t); }   // shown in status bars
    const std::string& toolTip() const { return toolTip_; }

    // ------------------------------------------------------------------ painting
    void invalidate();                                    // schedule a repaint
    virtual void paint(Painter& p);                       // draw self (default: nothing)
    virtual void paintOverlay(Painter& p) { (void)p; }    // drawn after the children
    void paintTree(Painter& p);                           // framework: self, children, overlay

    // ------------------------------------------------------------------ events
    virtual bool onKey(const KeyEvent& ev);               // default: false
    virtual bool onMouse(const MouseEvent& ev);           // local coords; default: false
    virtual void onFocusChanged(bool focused) { (void)focused; }
    virtual void onAttached() {}                          // root window was opened in the app
    virtual void onDetached() {}
    virtual void onThemeChanged() {}
    virtual void onVisibilityChanged(bool shown) { (void)shown; }
    // Text cursor position (local) for the focused widget; false = cursor hidden.
    virtual bool cursorPosition(Point& out) const { (void)out; return false; }
    // Hotkey ('&' in captions). Lowercase code point or 0.
    virtual char32_t hotkey() const { return 0; }
    // Primary action (button press, checkbox toggle, label -> focus buddy). Used by hotkeys and
    // the window's default widget. Returns true if something happened.
    virtual bool activate() { return false; }
    // Child under a local point (deepest visible). Framework hit-testing; override rarely.
    virtual Widget* hitTest(Point local);

    // ------------------------------------------------------------------ key bindings
    void bind(const KeyChord& chord, std::function<void()> action);
    void bind(std::string_view chord, std::function<void()> action);
    void unbind(const KeyChord& chord);
    bool handleBindings(const KeyEvent& ev);              // runs the first matching binding

    // ------------------------------------------------------------------ timers (auto-cancelled
    // when this widget is destroyed; no-ops returning 0 without an Application)
    TimerId setTimeout(int ms, std::function<void()> fn);
    TimerId setInterval(int ms, std::function<void()> fn);
    void cancelTimer(TimerId id);

    // ------------------------------------------------------------------ theme
    void setTheme(std::shared_ptr<Theme> t);              // subtree override
    const Theme& theme() const;                           // own -> ancestors -> app -> Theme::classic()
    std::shared_ptr<Theme> themePtr() const;

protected:
    virtual void onChildAdded(Widget* child) { (void)child; }
    virtual void onChildRemoved(Widget* child) { (void)child; }
    // Framework notification helpers
    void notifyAttached();       // recursive onAttached
    void notifyDetached();
    void notifyThemeChanged();

private:
    friend class Window;
    friend class Application;
    void destroyChildrenNow();

    // NOTE: children_ is declared first so it is destroyed last.
    std::vector<std::unique_ptr<Widget>> children_;
    Widget* parent_ = nullptr;
    bool isWindow_ = false;           // set by Window
    Widget* windowFocus_ = nullptr;   // only used when isWindow_: focused descendant
    std::string id_;
    Rect bounds_{};
    Margins padding_{};
    std::unique_ptr<Layout> layout_;
    Constraint widthHint_{}, heightHint_{};
    bool visible_ = true;
    bool enabled_ = true;
    bool focusable_ = false;
    bool needsLayout_ = true;
    std::string helpText_;
    std::string toolTip_;
    std::shared_ptr<Theme> theme_;
    struct Binding { KeyChord chord; std::function<void()> action; };
    std::vector<Binding> bindings_;
    std::vector<TimerId> timers_;
};

}  // namespace ct
