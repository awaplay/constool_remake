// constool - simple charts: line chart, bar chart, sparkline.
#pragma once

#include <cstddef>
#include <functional>
#include <optional>
#include <string>
#include <vector>

#include "constool/core/widget.hpp"

namespace ct {

struct ChartSeries {
    std::string name;
    std::vector<double> values;
    std::optional<Color> color;          // nullopt = theme.seriesColor(index)
};

// Line chart with a Y axis (labels formatted by yFormatter), optional X labels, legend and grid.
// Render modes:
//   Braille   : 2x4 dots per cell (U+2800..U+28FF) - highest resolution
//   HalfBlock : 1x2 "pixels" per cell using ▀ ▄ █ (works with every font incl. LaffStd + fallback)
//   Block     : column bars (area) using ▁▂▃▄▅▆▇█
//   Ascii     : '*' points joined with '.', always safe
// In a cell where several series overlap the later series wins (Braille merges dots).
class LineChart : public Widget {
public:
    enum class Mode : uint8_t { Braille, HalfBlock, Block, Ascii };

    explicit LineChart(std::string title = {});

    int addSeries(std::string name, std::optional<Color> color = std::nullopt);
    int seriesCount() const { return int(series_.size()); }
    ChartSeries& series(int i) { return series_[size_t(i)]; }
    void setSeriesData(int s, std::vector<double> values);
    void push(int s, double value);      // appends; drops oldest beyond capacity()
    void setCapacity(size_t n) { capacity_ = n; }
    size_t capacity() const { return capacity_; }
    void clearData();

    void setTitle(std::string t) { title_ = std::move(t); invalidate(); }
    void setMode(Mode m) { mode_ = m; invalidate(); }
    void setYRange(double minimum, double maximum);    // fixed range
    void setAutoRange(bool includeZero = true);         // default
    void setShowAxes(bool a) { axes_ = a; invalidate(); }
    void setShowLegend(bool l) { legend_ = l; invalidate(); }
    void setShowGrid(bool g) { grid_ = g; invalidate(); }
    void setFill(bool f) { fill_ = f; invalidate(); }   // HalfBlock/Braille: fill area under the first series
    void setYFormatter(std::function<std::string(double)> f) { yFmt_ = std::move(f); invalidate(); }
    void setXLabels(std::vector<std::string> labels) { xLabels_ = std::move(labels); invalidate(); }
    // Points are right-aligned (newest at the right edge) when true (monitoring), else stretched.
    void setScrolling(bool s) { scrolling_ = s; invalidate(); }

    Size preferredSize() const override { return {-1, -1}; }
    void paint(Painter& p) override;

private:
    std::string title_;
    std::vector<ChartSeries> series_;
    size_t capacity_ = 240;
    Mode mode_ = Mode::Braille;
    bool autoRange_ = true, includeZero_ = true;
    double ymin_ = 0.0, ymax_ = 100.0;
    bool axes_ = true, legend_ = true, grid_ = false, fill_ = false, scrolling_ = true;
    std::function<std::string(double)> yFmt_;
    std::vector<std::string> xLabels_;
};

// Bar chart: vertical columns or horizontal bars, 1/8 block precision, value labels,
// per-bar colors, stacked segments (Bar::stack with seriesNames colors).
class BarChart : public Widget {
public:
    struct Bar {
        std::string label;
        double value = 0.0;
        std::optional<Color> color;
        std::vector<double> stack;       // if non-empty: stacked segments (value ignored)
    };

    explicit BarChart(std::string title = {});

    void setBars(std::vector<Bar> bars) { bars_ = std::move(bars); invalidate(); }
    std::vector<Bar>& bars() { return bars_; }
    void setValue(int i, double v);
    void setTitle(std::string t) { title_ = std::move(t); invalidate(); }
    void setOrientation(Orientation o) { orientation_ = o; invalidate(); }   // Vertical = columns
    void setMax(double m) { max_ = m; invalidate(); }                        // <= 0 = auto
    void setShowValues(bool v) { showValues_ = v; invalidate(); }
    void setValueFormatter(std::function<std::string(double)> f) { fmt_ = std::move(f); invalidate(); }
    void setBarWidth(int w) { barWidth_ = w; invalidate(); }                 // columns per bar (0 = auto)
    void setGap(int g) { gap_ = g; invalidate(); }
    void setSeriesNames(std::vector<std::string> names) { seriesNames_ = std::move(names); invalidate(); }
    void setShowLegend(bool l) { legend_ = l; invalidate(); }

    Size preferredSize() const override { return {-1, -1}; }
    void paint(Painter& p) override;

private:
    std::string title_;
    std::vector<Bar> bars_;
    Orientation orientation_ = Orientation::Vertical;
    double max_ = 0.0;
    bool showValues_ = true;
    std::function<std::string(double)> fmt_;
    int barWidth_ = 0;
    int gap_ = 1;
    std::vector<std::string> seriesNames_;
    bool legend_ = true;
};

// One-line (or multi-line) mini chart using ▁▂▃▄▅▆▇█.
class Sparkline : public Widget {
public:
    Sparkline();
    void push(double v);
    void setData(std::vector<double> v) { data_ = std::move(v); invalidate(); }
    void setCapacity(size_t n) { capacity_ = n; }
    void setRange(double minimum, double maximum) { min_ = minimum; max_ = maximum; auto_ = false; invalidate(); }
    void setAutoRange() { auto_ = true; invalidate(); }
    void setStyle(std::optional<Style> s) { style_ = s; invalidate(); }
    void setColorFunction(std::function<Color(double fraction)> fn) { colorFn_ = std::move(fn); invalidate(); }

    Size preferredSize() const override { return {-1, 1}; }
    void paint(Painter& p) override;

private:
    std::vector<double> data_;
    size_t capacity_ = 120;
    double min_ = 0.0, max_ = 100.0;
    bool auto_ = true;
    std::optional<Style> style_;
    std::function<Color(double)> colorFn_;
};

}  // namespace ct
