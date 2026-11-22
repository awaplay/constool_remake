// constool - top-level windows (root screen, dialogs, popups).
#pragma once

#include <functional>
#include <optional>
#include <string>

#include "constool/core/widget.hpp"

namespace ct {

class Window : public Widget {
public:
    // Visual role: selects theme styles. Plain = no frame, theme.desktop background (root screen).
    enum class Role : uint8_t { Plain, Window, Dialog, Popup };
    enum class Placement : uint8_t {
        Manual,   // bounds set by the user; clamped into the screen on resize
        Center,   // centered; size = preferredWindowSize (or preferredSize()) clamped to the screen
        Fill,     // whole screen
        Custom,   // placementFunction(screenSize)
    };

    explicit Window(std::string title = {}, Role role = Role::Window);
    ~Window() override;

    // ---- appearance
    void setTitle(std::string t) { title_ = std::move(t); invalidate(); }
    const std::string& title() const { return title_; }
    void setTitleAlign(Align a) { titleAlign_ = a; invalidate(); }
    void setRole(Role r) { role_ = r; invalidate(); }
    Role role() const { return role_; }
    void setBorderStyle(std::optional<BorderStyle> bs) { border_ = bs; requestLayout(); }   // nullopt = theme's
    BorderStyle borderStyle() const;
    void setShadow(std::optional<bool> s) { shadow_ = s; invalidate(); }     // nullopt = Dialog/Popup + theme.shadows
    bool hasShadow() const;
    // Override styles (nullopt = from theme according to role)
    void setBodyStyle(std::optional<Style> s) { bodyStyle_ = s; invalidate(); }
    void setBorderColor(std::optional<Style> s) { borderStyleOverride_ = s; invalidate(); }
    void setTitleStyle(std::optional<Style> s) { titleStyle_ = s; invalidate(); }
    Style bodyStyle() const;
    Style frameStyle() const;
    Style titleStyle() const;

    // ---- placement
    void setPlacement(Placement p) { placement_ = p; }
    Placement placement() const { return placement_; }
    void setPlacementFunction(std::function<Rect(Size screen)> fn) { placementFn_ = std::move(fn); placement_ = Placement::Custom; }
    void setPreferredWindowSize(Size s) { preferredWindowSize_ = s; }   // -1 component = from preferredSize()
    Size preferredWindowSize() const { return preferredWindowSize_; }
    void setMargin(int m) { screenMargin_ = m; }                         // min distance to screen edge for Center
    void place(Size screen);                                             // framework: compute bounds
    Size preferredSize() const override;                                 // content preferred + frame

    // ---- behavior
    void setModal(bool m) { modal_ = m; }
    bool isModal() const { return modal_; }
    void setCloseOnEscape(bool b) { closeOnEscape_ = b; }
    bool closeOnEscape() const { return closeOnEscape_; }
    void setCloseOnOutsideClick(bool b) { closeOnOutsideClick_ = b; }
    bool closeOnOutsideClick() const { return closeOnOutsideClick_; }
    void setCloseOnResize(bool b) { closeOnResize_ = b; }
    bool closeOnResize() const { return closeOnResize_; }
    void setMovable(bool b) { movable_ = b; }             // drag by the title bar with the mouse
    void setArrowNavigation(bool b) { arrowNav_ = b; }    // unconsumed arrows move focus spatially
    bool arrowNavigation() const { return arrowNav_; }
    void setTabNavigation(bool b) { tabNav_ = b; }        // Tab / Shift+Tab cycle focus
    void setDefaultWidget(Widget* w) { defaultWidget_ = w; }   // activate() on unconsumed Enter
    Widget* defaultWidget() const { return defaultWidget_; }
    void setCancelWidget(Widget* w) { cancelWidget_ = w; }     // activate() on Escape (instead of close)

    // ---- lifetime
    void close(int result = 0);           // deferred: removed from the app (and destroyed) after the current event
    bool isOpen() const { return open_; }
    int result() const { return result_; }
    std::function<void(int result)> onClose;   // called when actually closed
    std::function<void()> onOpen;              // called after being opened and placed
    std::function<bool()> onEscape;            // return true if handled (before closeOnEscape)

    // ---- focus
    bool isActive() const;                // top-most open window
    Widget* focusedWidget() const;
    bool setFocusedWidget(Widget* w);     // w must be this or a descendant that canFocus()
    bool focusNext(bool backwards = false);       // depth-first order, wraps
    bool focusFirst();
    bool focusLast();
    bool focusInDirection(Direction d);   // nearest focusable widget in that direction (screen geometry)
    void ensureValidFocus();              // if focus is gone/hidden/disabled: focus the next valid one
    void setInitialFocus(Widget* w) { initialFocus_ = w; }

    // ---- Widget overrides
    Rect contentRect() const override;    // inside the frame (if any)
    void paint(Painter& p) override;
    bool onKey(const KeyEvent& ev) override;       // Tab/arrow navigation, Enter default, Esc, hotkeys
    bool onMouse(const MouseEvent& ev) override;   // title-bar dragging

    // framework
    void setOpen(bool o) { open_ = o; }

private:
    bool handleHotkey(const KeyEvent& ev);

    std::string title_;
    Align titleAlign_ = Align::Center;
    Role role_;
    std::optional<BorderStyle> border_;
    std::optional<bool> shadow_;
    std::optional<Style> bodyStyle_, borderStyleOverride_, titleStyle_;
    Placement placement_ = Placement::Center;
    std::function<Rect(Size)> placementFn_;
    Size preferredWindowSize_{-1, -1};
    int screenMargin_ = 1;
    bool modal_ = true;
    bool closeOnEscape_ = true;
    bool closeOnOutsideClick_ = false;
    bool closeOnResize_ = false;
    bool movable_ = true;
    bool arrowNav_ = true;
    bool tabNav_ = true;
    bool open_ = false;
    int result_ = 0;
    Widget* defaultWidget_ = nullptr;
    Widget* cancelWidget_ = nullptr;
    Widget* initialFocus_ = nullptr;
    bool dragging_ = false;
    Point dragOffset_{};
    bool manualPlaced_ = false;
};

}  // namespace ct
