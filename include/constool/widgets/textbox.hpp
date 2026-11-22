// constool - single-line text input (full Unicode / CJK aware, IME friendly).
#pragma once

#include <functional>
#include <optional>
#include <string>

#include "constool/core/widget.hpp"

namespace ct {

class TextBox : public Widget {
public:
    explicit TextBox(std::string text = {});

    void setText(std::string t);                     // UTF-8; cursor moves to the end; fires onChange
    const std::string& text() const { return text_; }
    void setPlaceholder(std::string p) { placeholder_ = std::move(p); invalidate(); }
    void setPassword(bool p) { password_ = p; invalidate(); }      // shows theme.glyphs.passwordMask
    void setMaxLength(int codepoints) { maxLength_ = codepoints; } // 0 = unlimited
    void setReadOnly(bool r) { readOnly_ = r; invalidate(); }
    bool isReadOnly() const { return readOnly_; }
    void setFilter(std::function<bool(char32_t)> accept) { filter_ = std::move(accept); }   // typed chars
    void setValidator(std::function<bool(const std::string&)> v) { validator_ = std::move(v); invalidate(); }
    bool isValid() const;                            // no validator -> true; invalid text drawn with theme.error
    void setPreferredWidth(int w) { prefWidth_ = w; requestParentLayout(); }
    void setStyle(std::optional<Style> normal, std::optional<Style> focused = std::nullopt);

    // Editing state (indices are code point indices into text()).
    int cursor() const { return cursor_; }
    void setCursor(int cp);
    void selectAll();
    void clearSelection();
    bool hasSelection() const { return selAnchor_ >= 0 && selAnchor_ != cursor_; }
    std::string selectedText() const;
    void insertText(std::string_view utf8);          // replaces the selection, honors filter/maxLength
    void setOverwriteMode(bool o) { overwrite_ = o; }
    bool overwriteMode() const { return overwrite_; }

    std::function<void(const std::string&)> onChange;
    std::function<void(const std::string&)> onSubmit;   // Enter; when unset Enter bubbles (default button)

    // Keys: Left/Right, Home/End, Ctrl+Left/Right (words), Shift+(any of these) selects,
    // Backspace/Delete, Ctrl+Backspace/Ctrl+Delete (words), Ctrl+A, Ctrl+C/X/V (clipboard),
    // Shift+Insert paste, Insert toggles overwrite, Ctrl+Z undo, Esc bubbles.
    Size preferredSize() const override;             // (prefWidth or 20, 1)
    void paint(Painter& p) override;                 // horizontally scrolled, wide chars never split
    bool onKey(const KeyEvent& ev) override;
    bool onMouse(const MouseEvent& ev) override;     // click places cursor, drag selects, double click selects all
    bool cursorPosition(Point& out) const override;
    void onFocusChanged(bool focused) override;

private:
    void edited(std::u32string next, int nextCursor);
    void ensureCursorVisible();

    std::string text_;
    std::u32string chars_;
    std::string placeholder_;
    bool password_ = false;
    bool readOnly_ = false;
    bool overwrite_ = false;
    int maxLength_ = 0;
    int cursor_ = 0;
    int selAnchor_ = -1;
    int scrollCol_ = 0;      // first visible display column
    int prefWidth_ = 20;
    std::function<bool(char32_t)> filter_;
    std::function<bool(const std::string&)> validator_;
    std::optional<Style> style_, focusedStyle_;
    std::u32string undo_;
    int undoCursor_ = 0;
    bool mouseSelecting_ = false;
};

}  // namespace ct
