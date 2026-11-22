// constool - layout constraints and box layouts.
//
// Layouts are recomputed whenever a container is resized (Widget::layout()), so every screen
// adapts to console/window size changes: sizes are re-split, frames are re-drawn at the new
// size, and nothing is left over from the previous geometry.
#pragma once

#include <climits>
#include <initializer_list>
#include <memory>
#include <vector>

#include "constool/core/types.hpp"

namespace ct {

class Widget;

// Size constraint along one axis.
struct Constraint {
    enum class Kind : uint8_t {
        Auto,      // use the widget's preferred size along the axis (flex 1 if it has none)
        Fixed,     // exactly `value` cells
        Percent,   // `value` percent (0..100) of the available length
        Flex,      // share of the space left after Fixed/Percent/Auto, proportional to `value`
    };
    Kind kind = Kind::Auto;
    float value = 0.0f;
    int min = 0;
    int max = INT_MAX;

    static constexpr Constraint autoSize() { return {}; }
    static constexpr Constraint fixed(int n) { Constraint c; c.kind = Kind::Fixed; c.value = float(n); return c; }
    static constexpr Constraint percent(float p) { Constraint c; c.kind = Kind::Percent; c.value = p; return c; }
    static constexpr Constraint flex(float weight = 1.0f) { Constraint c; c.kind = Kind::Flex; c.value = weight; return c; }
    constexpr Constraint withMin(int m) const { Constraint c = *this; c.min = m; return c; }
    constexpr Constraint withMax(int m) const { Constraint c = *this; c.max = m; return c; }
    constexpr Constraint clamp(int lo, int hi) const { Constraint c = *this; c.min = lo; c.max = hi; return c; }
};

// Split `total` cells among constraints. `preferred[i]` is used for Auto items (<=0 => flex 1).
// Results always sum to <= total, are >= 0, honor min/max when possible (if the mins don't fit,
// items shrink proportionally - never negative), and leftover rounding goes to flex items.
std::vector<int> solveConstraints(int total, const std::vector<Constraint>& cs,
                                  const std::vector<int>& preferred = {}, int spacing = 0);

// Convenience rectangle splitting.
std::vector<Rect> splitHorizontal(const Rect& r, const std::vector<Constraint>& cs, int spacing = 0);  // columns
std::vector<Rect> splitVertical(const Rect& r, const std::vector<Constraint>& cs, int spacing = 0);    // rows
Rect centeredRect(const Rect& outer, Size s);    // s clamped to outer
Rect alignedRect(const Rect& outer, Size s, Align h, VAlign v);

// A layout positions the visible children of a container inside an area (container-local).
class Layout {
public:
    virtual ~Layout() = default;
    virtual void apply(Widget& container, const Rect& area) = 0;
    // Preferred size of the container's content (for nested auto-sizing). Default: unknown (-1,-1).
    virtual Size preferredSize(const Widget& container) const { (void)container; return {-1, -1}; }
};

// Stacks children vertically (VBox) or horizontally (HBox). Main-axis size of each child comes
// from its Widget::widthHint()/heightHint() constraint; on the cross axis children fill the area
// (or use their preferred size when crossAlign != Fill).
class BoxLayout : public Layout {
public:
    enum class CrossAlign : uint8_t { Fill, Start, Center, End };

    explicit BoxLayout(Orientation o, int spacing = 0, Margins margins = {})
        : orientation(o), spacing(spacing), margins(margins) {}

    void apply(Widget& container, const Rect& area) override;
    Size preferredSize(const Widget& container) const override;

    Orientation orientation;
    int spacing = 0;
    Margins margins;
    CrossAlign crossAlign = CrossAlign::Fill;
};

inline std::unique_ptr<Layout> vbox(int spacing = 0, Margins m = {}) { return std::make_unique<BoxLayout>(Orientation::Vertical, spacing, m); }
inline std::unique_ptr<Layout> hbox(int spacing = 0, Margins m = {}) { return std::make_unique<BoxLayout>(Orientation::Horizontal, spacing, m); }

// Two-column form: each pair of consecutive children is (label, field). Labels get the width of
// the widest label (capped by maxLabelWidth), fields take the rest. Row height = max of the two
// preferred heights (>= 1). Rows that don't fit are hidden.
class FormLayout : public Layout {
public:
    explicit FormLayout(int rowSpacing = 0, int columnSpacing = 1, Margins margins = {})
        : rowSpacing(rowSpacing), columnSpacing(columnSpacing), margins(margins) {}
    void apply(Widget& container, const Rect& area) override;
    Size preferredSize(const Widget& container) const override;
    int rowSpacing = 0;
    int columnSpacing = 1;
    Margins margins;
    int maxLabelWidth = 40;
};

}  // namespace ct
