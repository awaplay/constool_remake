// constool - tab control (UEFI setup style pages and boxed tabs).
#pragma once

#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "constool/core/widget.hpp"

namespace ct {

class TabControl : public Widget {
public:
    enum class Look : uint8_t {
        Uefi,       // one header row " Main  Advanced  Boot  Security  Save & Exit ", active tab in
                    // theme.tabActive, others theme.tabInactive on theme.tabBar; no frame
        Boxed,      // classic ┌──────┐┌─────┐ tabs on top of a framed body (theme.panelBorder)
        Underline,  // modern: titles separated by spaces, active one colored and underlined ▔▔▔
    };

    TabControl();

    Widget* addTab(std::string title);                             // creates an empty page (Widget with no layout)
    Widget* addTab(std::string title, std::unique_ptr<Widget> page);
    template <class T, class... Args>
    T* addPage(std::string title, Args&&... args) {
        auto p = std::make_unique<T>(std::forward<Args>(args)...);
        T* raw = p.get();
        addTab(std::move(title), std::move(p));
        return raw;
    }
    int count() const { return int(tabs_.size()); }
    int currentIndex() const { return current_; }
    void setCurrentIndex(int i);           // focuses the first focusable widget of the page; fires onChange
    Widget* page(int i) const;
    Widget* currentPage() const { return page(current_); }
    void setTabTitle(int i, std::string title);
    const std::string& tabTitle(int i) const;
    void setTabEnabled(int i, bool enabled);
    std::function<void(int index)> onChange;

    void setLook(Look l) { look_ = l; requestLayout(); invalidate(); }
    Look look() const { return look_; }
    // Left/Right not consumed by the page switch tabs (UEFI convention). Default true.
    void setArrowSwitching(bool on) { arrowSwitching_ = on; }
    // Header alignment / spacing for Uefi look.
    void setHeaderAlign(Align a) { headerAlign_ = a; invalidate(); }
    void setHeaderStyle(std::optional<Style> bar) { headerStyle_ = bar; invalidate(); }

    // Keys: Ctrl+Tab / Ctrl+Shift+Tab, Ctrl+PgDn / Ctrl+PgUp, Alt+<hotkey of title>; Left/Right
    // when arrowSwitching. Mouse: click a title. If titles overflow, the header scrolls and
    // shows theme.glyphs.tabLeftMore / tabRightMore indicators.
    Rect contentRect() const override;     // page area (below the header / inside the box)
    void layout() override;                // current page fills contentRect(), others hidden
    void paint(Painter& p) override;
    bool onKey(const KeyEvent& ev) override;
    bool onMouse(const MouseEvent& ev) override;

private:
    struct Tab { std::string title; Widget* page; bool enabled = true; };
    int headerHeight() const;
    std::vector<Tab> tabs_;
    int current_ = -1;
    Look look_ = Look::Uefi;
    bool arrowSwitching_ = true;
    Align headerAlign_ = Align::Left;
    std::optional<Style> headerStyle_;
    int headerScroll_ = 0;
};

}  // namespace ct
