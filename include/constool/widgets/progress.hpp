// constool - progress bars / meters.
#pragma once

#include <functional>
#include <optional>
#include <string>

#include "constool/core/widget.hpp"

namespace ct {

class ProgressBar : public Widget {
public:
    enum class Look : uint8_t {
        Blocks,   // █████▌     with 1/8 partial blocks (theme.glyphs.progressEighths)
        Shade,    // ▓▓▓▓▓░░░░
        Ascii,    // #####.....
        Htop,     // [|||||||      45.0%]   label left, value inside brackets
        Line,     // ━━━━━━──────   thin line meter
        Solid,    // filled background color only (text drawn over it, inverted where filled)
    };
    enum class TextMode : uint8_t { None, Percent, Value, Custom };

    ProgressBar();

    void setRange(double minimum, double maximum);
    void setValue(double v);                      // clamped to the range
    double value() const { return value_; }
    double minimum() const { return min_; }
    double maximum() const { return max_; }
    double fraction() const;                      // 0..1

    void setIndeterminate(bool on);               // animated bouncing segment (uses a widget timer)
    bool isIndeterminate() const { return indeterminate_; }
    void setLook(Look l) { look_ = l; invalidate(); }
    void setTextMode(TextMode m) { textMode_ = m; invalidate(); }
    void setFormatter(std::function<std::string(double value, double fraction)> f) { formatter_ = std::move(f); textMode_ = TextMode::Custom; invalidate(); }
    void setLabel(std::string label) { label_ = std::move(label); invalidate(); }   // drawn before the bar
    void setLabelWidth(int w) { labelWidth_ = w; invalidate(); }                    // 0 = label's width
    void setOrientation(Orientation o) { orientation_ = o; invalidate(); }          // Vertical fills bottom-up
    // Fill color by fraction (e.g. green < 60% < yellow < 85% < red). Overrides theme.progressFill.
    void setColorFunction(std::function<Style(double fraction)> fn) { colorFn_ = std::move(fn); invalidate(); }
    void setFillStyle(std::optional<Style> s) { fill_ = s; invalidate(); }
    void setTrackStyle(std::optional<Style> s) { track_ = s; invalidate(); }
    void setTextStyle(std::optional<Style> s) { text_ = s; invalidate(); }
    // Smoothly animate the displayed value toward setValue() targets (default off).
    void setAnimated(bool a) { animated_ = a; }

    Size preferredSize() const override;          // (-1, 1) horizontal, (1, -1) vertical
    void paint(Painter& p) override;

private:
    double min_ = 0.0, max_ = 100.0, value_ = 0.0, shown_ = 0.0;
    bool indeterminate_ = false;
    int phase_ = 0;
    TimerId animTimer_ = 0;
    Look look_ = Look::Blocks;
    TextMode textMode_ = TextMode::Percent;
    std::function<std::string(double, double)> formatter_;
    std::string label_;
    int labelWidth_ = 0;
    Orientation orientation_ = Orientation::Horizontal;
    std::function<Style(double)> colorFn_;
    std::optional<Style> fill_, track_, text_;
    bool animated_ = false;
};

}  // namespace ct
