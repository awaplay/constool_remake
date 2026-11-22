// constool - push button.
#pragma once

#include <functional>
#include <optional>
#include <string>

#include "constool/core/widget.hpp"

namespace ct {

class Button : public Widget {
public:
    enum class Decoration : uint8_t {
        Brackets,   // "[ OK ]"   (theme.glyphs.buttonLeft/Right; focused: buttonFocusLeft/Right)
        Angle,      // "< OK >"   (newt / Debian installer)
        Plain,      // " OK "
        Shadow,     // Turbo-Vision style: " OK " with a half-block shadow (▄ below, █/▀ right); shifts when pressed
    };

    explicit Button(std::string text = {}, std::function<void()> onClick = {});

    void setText(std::string t);                  // "&OK": Alt+O (or O when focus is on a button) activates
    const std::string& text() const { return text_; }
    void setDecoration(Decoration d) { deco_ = d; requestParentLayout(); invalidate(); }
    Decoration decoration() const { return deco_; }
    void setMinWidth(int w) { minWidth_ = w; requestParentLayout(); }
    // Style overrides (nullopt = theme.button / buttonFocused / buttonHot)
    void setStyle(std::optional<Style> normal, std::optional<Style> focused = std::nullopt);

    void click();                                 // run onClick (if enabled)
    std::function<void()> onClick;

    Size preferredSize() const override;          // text width + decoration, height 1 (Shadow: 2)
    void paint(Painter& p) override;
    bool onKey(const KeyEvent& ev) override;      // Enter, Space
    bool onMouse(const MouseEvent& ev) override;  // press shows pressed state, release inside clicks
    char32_t hotkey() const override;
    bool activate() override;

private:
    std::string text_;
    Decoration deco_ = Decoration::Brackets;
    int minWidth_ = 0;
    bool pressed_ = false;
    std::optional<Style> style_, focusedStyle_;
};

}  // namespace ct
