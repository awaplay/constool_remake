// constool - containers: Panel (optional frame + title), ScrollPanel, Stack.
#pragma once

#include <functional>
#include <optional>
#include <string>

#include "constool/core/widget.hpp"

namespace ct {

class Panel : public Widget {
public:
    explicit Panel(std::string title = {}, BorderStyle border = BorderStyle::None);

    void setTitle(std::string t) { title_ = std::move(t); invalidate(); }
    const std::string& title() const { return title_; }
    void setTitleAlign(Align a) { titleAlign_ = a; invalidate(); }
    void setBorder(BorderStyle b) { border_ = b; requestLayout(); invalidate(); }
    BorderStyle border() const { return border_; }
    void setFill(bool f) { fill_ = f; invalidate(); }             // paint the background (default true)
    void setStyle(std::optional<Style> body) { body_ = body; invalidate(); }        // nullopt = theme.panel
    void setBorderColor(std::optional<Style> s) { borderStyle_ = s; invalidate(); } // nullopt = theme.panelBorder
    void setTitleStyle(std::optional<Style> s) { titleStyle_ = s; invalidate(); }   // nullopt = theme.panelTitle
    // Highlight the frame when a descendant has focus (uses theme.windowTitle for the border).
    void setFocusHighlight(bool h) { focusHighlight_ = h; invalidate(); }
    Style bodyStyle() const;

    Rect contentRect() const override;    // inside the border (if any) and padding
    Size preferredSize() const override;  // layout preferred + border + padding
    void paint(Painter& p) override;

private:
    std::string title_;
    Align titleAlign_ = Align::Left;
    BorderStyle border_;
    bool fill_ = true;
    bool focusHighlight_ = false;
    std::optional<Style> body_, borderStyle_, titleStyle_;
};

// Vertically scrolling container. Children are laid out by the layout manager into a virtual
// area as wide as the viewport (minus the scrollbar column when needed) and as tall as
// max(viewport height, layout preferred height, setContentHeight()). The view follows the
// focused descendant; PgUp/PgDn, Ctrl+Home/End and the mouse wheel scroll. A scrollbar is
// drawn at the right edge when the content is taller than the viewport. This keeps long forms
// usable when the console is made smaller.
class ScrollPanel : public Panel {
public:
    explicit ScrollPanel(std::string title = {}, BorderStyle border = BorderStyle::None);

    void setContentHeight(int h) { contentHeight_ = h; requestLayout(); }   // 0 = automatic
    int contentHeight() const;
    int scrollY() const { return scrollY_; }
    void scrollTo(int y);
    void scrollBy(int dy) { scrollTo(scrollY_ + dy); }
    void ensureVisible(const Widget* descendant);
    bool scrollbarVisible() const;

    Point scrollOffset() const override { return {0, scrollY_}; }
    Rect contentRect() const override;    // viewport (excludes scrollbar column)
    void layout() override;
    void paintOverlay(Painter& p) override;
    bool onKey(const KeyEvent& ev) override;
    bool onMouse(const MouseEvent& ev) override;

private:
    int contentHeight_ = 0;
    int virtualHeight_ = 0;
    int scrollY_ = 0;
    const Widget* lastFocus_ = nullptr;
};

// Shows exactly one child at a time (wizard steps, pages). Children fill contentRect().
class Stack : public Widget {
public:
    Stack() = default;
    int currentIndex() const { return current_; }
    void setCurrentIndex(int i);          // hides others; focuses the first focusable of the new page
    void setCurrent(Widget* page);
    Widget* currentPage() const { return childAt(size_t(current_ < 0 ? 0 : current_)); }
    std::function<void(int)> onChange;
    void layout() override;

protected:
    void onChildAdded(Widget* child) override;

private:
    int current_ = 0;
};

}  // namespace ct
