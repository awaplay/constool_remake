// constool - static text.
#pragma once

#include <optional>
#include <string>
#include <vector>

#include "constool/core/text.hpp"
#include "constool/core/widget.hpp"

namespace ct {

class Label : public Widget {
public:
    explicit Label(std::string text = {});

    // Plain text (may contain '\n'). With a buddy set, "&Name:" marks a hotkey that focuses it.
    void setText(std::string t);
    const std::string& text() const { return text_; }
    // Rich text using the markup of text.hpp ("[red]Error[/] details"). Replaces setText content.
    void setMarkup(std::string markup);
    void setRichLines(std::vector<RichLine> lines);

    void setAlign(Align a) { align_ = a; invalidate(); }
    void setVAlign(VAlign v) { valign_ = v; invalidate(); }
    void setWrap(bool w) { wrap_ = w; requestParentLayout(); invalidate(); }
    void setStyle(std::optional<Style> s) { style_ = s; invalidate(); }   // nullopt = theme.text
    void setBuddy(Widget* w) { buddy_ = w; }

    Size preferredSize() const override;   // widest line x line count (wrap: (-1, lines at current width))
    void paint(Painter& p) override;
    char32_t hotkey() const override;
    bool activate() override;

private:
    std::string text_;
    std::vector<RichLine> rich_;      // non-empty when markup/rich text is used
    Align align_ = Align::Left;
    VAlign valign_ = VAlign::Top;
    bool wrap_ = false;
    std::optional<Style> style_;
    Widget* buddy_ = nullptr;
};

}  // namespace ct
