// constool - separator, spin box and combo box.
#pragma once

#include <functional>
#include <optional>
#include <string>
#include <vector>

#include "constool/core/widget.hpp"

namespace ct {

// A horizontal (or vertical) line, optionally with a caption: "── Network ──────".
class Separator : public Widget {
public:
    explicit Separator(std::string title = {}, Orientation o = Orientation::Horizontal);
    void setTitle(std::string t) { title_ = std::move(t); invalidate(); }
    void setLineStyle(LineStyle ls) { line_ = ls; invalidate(); }
    void setStyle(std::optional<Style> s) { style_ = s; invalidate(); }   // nullopt = theme.textDim
    void setTitleAlign(Align a) { align_ = a; invalidate(); }
    Size preferredSize() const override;   // (-1,1) or (1,-1)
    void paint(Painter& p) override;

private:
    std::string title_;
    Orientation orientation_;
    LineStyle line_ = LineStyle::Light;
    std::optional<Style> style_;
    Align align_ = Align::Left;
};

// Integer input: "[  1000 ms ]". +/- (and Left/Right when focused... see below), PgUp/PgDn
// (x10 step), Home/End (min/max), digits type a new value (Enter/blur commits, Esc reverts).
// Up/Down are NOT consumed (they keep moving focus) unless setArrowKeys(true).
class SpinBox : public Widget {
public:
    SpinBox(int value = 0, int minimum = 0, int maximum = 100, int step = 1);
    int value() const { return value_; }
    void setValue(int v);                    // clamped (or wrapped); fires onChange if changed
    void setRange(int minimum, int maximum);
    void setStep(int s) { step_ = s; }
    void setSuffix(std::string s) { suffix_ = std::move(s); invalidate(); }
    void setPrefix(std::string s) { prefix_ = std::move(s); invalidate(); }
    void setWrap(bool w) { wrap_ = w; }
    void setArrowKeys(bool a) { arrowKeys_ = a; }   // Up/Down change the value
    void setLeftRightKeys(bool a) { leftRight_ = a; } // Left/Right change the value (default true)
    std::function<void(int)> onChange;

    Size preferredSize() const override;
    void paint(Painter& p) override;
    bool onKey(const KeyEvent& ev) override;
    bool onMouse(const MouseEvent& ev) override;    // click on ◄/► halves, wheel
    bool cursorPosition(Point& out) const override;
    void onFocusChanged(bool focused) override;

private:
    int value_, min_, max_, step_;
    std::string prefix_, suffix_;
    bool wrap_ = false;
    bool arrowKeys_ = false;
    bool leftRight_ = true;
    bool editing_ = false;
    std::string editText_;
};

// Drop-down selection: "[ 115200      ▼]".
//  * Enter / Space / Alt+Down / F4 / click: opens the popup list (Dropdown below the box, or a
//    centered titled dialog in BIOS style with PopupMode::CenteredDialog).
//  * +/- (and PgUp/PgDn) change the selection without opening (BIOS convention).
//  * Typing letters jumps to the next item starting with them.
class ComboBox : public Widget {
public:
    enum class PopupMode : uint8_t { Dropdown, CenteredDialog };

    explicit ComboBox(std::vector<std::string> items = {}, int selected = 0);
    void setItems(std::vector<std::string> items);
    const std::vector<std::string>& items() const { return items_; }
    int addItem(std::string item);
    int selectedIndex() const { return selected_; }
    void setSelectedIndex(int i);            // fires onChange if changed
    std::string selectedText() const;
    void setPopupMode(PopupMode m) { popupMode_ = m; }
    void setPopupTitle(std::string t) { popupTitle_ = std::move(t); }   // CenteredDialog title
    void setPreferredWidth(int w) { prefWidth_ = w; requestParentLayout(); }
    void setStyle(std::optional<Style> normal, std::optional<Style> focused = std::nullopt);
    void openPopup();
    bool isPopupOpen() const { return popupOpen_; }
    std::function<void(int index)> onChange;

    Size preferredSize() const override;     // widest item + arrow, or preferred width
    void paint(Painter& p) override;
    bool onKey(const KeyEvent& ev) override;
    bool onMouse(const MouseEvent& ev) override;
    bool activate() override;                // opens the popup

private:
    std::vector<std::string> items_;
    int selected_ = 0;
    PopupMode popupMode_ = PopupMode::Dropdown;
    std::string popupTitle_;
    int prefWidth_ = 0;
    bool popupOpen_ = false;
    std::optional<Style> style_, focusedStyle_;
};

}  // namespace ct
