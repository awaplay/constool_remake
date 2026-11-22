// constool - character cell grid.
#pragma once

#include <cstdint>
#include <vector>

#include "constool/core/types.hpp"

namespace ct {

namespace cellflag {
inline constexpr uint8_t None      = 0;
inline constexpr uint8_t WideLead  = 1 << 0;  // first column of a 2-column character
inline constexpr uint8_t WideTrail = 1 << 1;  // second column; ch == 0, style == lead's style
}  // namespace cellflag

struct Cell {
    char32_t ch = U' ';
    Style style{};
    uint8_t flags = cellflag::None;

    constexpr bool isWideLead() const { return (flags & cellflag::WideLead) != 0; }
    constexpr bool isWideTrail() const { return (flags & cellflag::WideTrail) != 0; }
    constexpr bool operator==(const Cell&) const = default;
};

// A width x height grid of cells.
// Invariant maintained by every mutator: a WideLead cell is always immediately followed (same
// row) by its WideTrail cell, and a WideTrail is always preceded by its WideLead. Writing over
// either half of a wide character turns the other half into a space with the same style.
// A wide character that would start in the last column is replaced by a single space.
class ScreenBuffer {
public:
    ScreenBuffer() = default;
    ScreenBuffer(int w, int h, const Style& fill = Style{});

    void resize(int w, int h, const Style& fill = Style{});   // contents are cleared
    int width() const { return w_; }
    int height() const { return h_; }
    Size size() const { return {w_, h_}; }
    bool inBounds(int x, int y) const { return x >= 0 && y >= 0 && x < w_ && y < h_; }

    // Unchecked access (caller guarantees inBounds). Direct writes must respect the invariant.
    Cell& at(int x, int y) { return cells_[size_t(y) * size_t(w_) + size_t(x)]; }
    const Cell& at(int x, int y) const { return cells_[size_t(y) * size_t(w_) + size_t(x)]; }
    const std::vector<Cell>& cells() const { return cells_; }

    void clear(const Style& fill = Style{});
    void fill(const Rect& r, char32_t ch, const Style& s);    // r is clipped to the buffer

    // Write one code point. Width is taken from unicode::charWidth (zero-width code points are
    // ignored and return 0). Returns the number of columns consumed (1 or 2), 0 if nothing
    // was written. Out-of-bounds writes are ignored (but still return the would-be width).
    int put(int x, int y, char32_t ch, const Style& s);

    // Change only the style of a cell (keeps character; keeps wide pairs consistent).
    void setStyle(int x, int y, const Style& s);

    bool operator==(const ScreenBuffer& o) const { return w_ == o.w_ && h_ == o.h_ && cells_ == o.cells_; }

private:
    void breakWideAt(int x, int y);  // helper: blank the partner half of a wide char at (x,y)
    int w_ = 0, h_ = 0;
    std::vector<Cell> cells_;
};

}  // namespace ct
