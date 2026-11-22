// constool - menu bar and popup (context) menus.
#pragma once

#include <functional>
#include <string>
#include <vector>

#include "constool/core/window.hpp"

namespace ct {

struct MenuItem {
    std::string text;                 // "&Open..." ('&' = hotkey)
    std::string shortcut;             // "Ctrl+O": shown right-aligned; MenuBar binds it on its window
    std::function<void()> action;
    std::vector<MenuItem> submenu;    // non-empty = opens a submenu (shows theme.glyphs.submenuArrow)
    bool enabled = true;
    bool separator = false;
    bool checkable = false;           // toggled automatically when activated; shows theme.glyphs.menuCheck
    bool checked = false;
    std::string id;

    MenuItem() = default;
    MenuItem(std::string t, std::function<void()> a = {}, std::string sc = {})
        : text(std::move(t)), shortcut(std::move(sc)), action(std::move(a)) {}
    static MenuItem sep() { MenuItem m; m.separator = true; return m; }
    static MenuItem sub(std::string t, std::vector<MenuItem> items) { MenuItem m(std::move(t)); m.submenu = std::move(items); return m; }
    static MenuItem check(std::string t, bool on, std::function<void()> a = {}) { MenuItem m(std::move(t), std::move(a)); m.checkable = true; m.checked = on; return m; }
};

class MenuBar;

// Popup menu window (Role::Popup, closeOnOutsideClick, closeOnResize, shadow).
// Keys: Up/Down (skip separators/disabled), Home/End, Enter/Space activate, Right opens a
// submenu (or moves to the next menu-bar menu), Left closes a submenu (or previous menu-bar
// menu), Esc closes one level, hotkey letters activate. Mouse: hover highlights, click
// activates, click outside closes.
class PopupMenu : public Window {
public:
    explicit PopupMenu(std::vector<MenuItem> items);

    // Open a context menu with its top-left near `screenPos` (flipped/clamped to stay on screen).
    static PopupMenu* show(Point screenPos, std::vector<MenuItem> items);

    std::vector<MenuItem>& items() { return items_; }
    int currentIndex() const { return current_; }
    void setCurrentIndex(int i);
    std::function<void()> onDismiss;       // closed without activating an item

    // framework links
    void setAnchor(Point screenPos) { anchor_ = screenPos; }
    void setMenuBar(MenuBar* bar, int menuIndex) { bar_ = bar; barIndex_ = menuIndex; }
    void setParentMenu(PopupMenu* parent) { parentMenu_ = parent; }
    void closeAll();                       // close this menu and all parent menus

    Size preferredSize() const override;
    void paint(Painter& p) override;
    bool onKey(const KeyEvent& ev) override;
    bool onMouse(const MouseEvent& ev) override;

private:
    void activateCurrent();
    void openSubmenu();
    std::vector<MenuItem> items_;
    int current_ = -1;
    Point anchor_{};
    MenuBar* bar_ = nullptr;
    int barIndex_ = -1;
    PopupMenu* parentMenu_ = nullptr;
    PopupMenu* childMenu_ = nullptr;
    bool activated_ = false;
};

// Horizontal menu bar ("  File  Edit  View  Help "). F10 (configurable) or Alt+<hotkey>
// opens a menu; Left/Right move between menus (also while a menu is open); Down/Enter open;
// Esc closes. Item shortcuts are bound on the bar's window when attached.
class MenuBar : public Widget {
public:
    MenuBar();
    ~MenuBar() override;

    int addMenu(std::string title, std::vector<MenuItem> items);
    int menuCount() const { return int(menus_.size()); }
    std::vector<MenuItem>& menuItems(int index) { return menus_[size_t(index)].items; }
    MenuItem* findItem(std::string_view id);
    void setActivationKey(const KeyChord& k) { activationKey_ = k; }
    void setRightText(std::string text) { rightText_ = std::move(text); invalidate(); }   // e.g. a clock

    void openMenu(int index);              // opens the popup below the title
    void closeMenus();
    bool isMenuOpen() const { return openMenu_ != nullptr; }
    int highlighted() const { return highlighted_; }

    Size preferredSize() const override { return {-1, 1}; }
    void paint(Painter& p) override;
    bool onKey(const KeyEvent& ev) override;
    bool onMouse(const MouseEvent& ev) override;
    void onAttached() override;            // registers activation key, Alt+hotkeys and item shortcuts

    // framework (PopupMenu)
    void menuClosed(PopupMenu* m);
    void moveToMenu(int delta);            // from an open popup: close it and open the neighbour

private:
    struct Menu { std::string title; std::vector<MenuItem> items; int x = 0; int w = 0; };
    void bindShortcuts(std::vector<MenuItem>& items);
    std::vector<Menu> menus_;
    int highlighted_ = -1;                 // keyboard-selected title (bar active without popup)
    PopupMenu* openMenu_ = nullptr;
    KeyChord activationKey_{Key::F10};
    std::string rightText_;
    bool bound_ = false;
};

}  // namespace ct
