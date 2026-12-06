// constool - character cell grid (see buffer.hpp for the wide-character invariant).
#include "constool/core/buffer.hpp"

#include <algorithm>

#include "constool/core/unicode.hpp"

namespace ct {

namespace {

constexpr Cell blankCell(const Style& s) {
    Cell c;
    c.ch = U' ';
    c.style = s;
    c.flags = cellflag::None;
    return c;
}

}  // namespace

ScreenBuffer::ScreenBuffer(int w, int h, const Style& fill) {
    resize(w, h, fill);
}

void ScreenBuffer::resize(int w, int h, const Style& fill) {
    w_ = std::max(0, w);
    h_ = std::max(0, h);
    if (w_ == 0 || h_ == 0) {
        // Keep both dimensions consistent with an empty cell vector.
        cells_.clear();
        return;
    }
    cells_.assign(size_t(w_) * size_t(h_), blankCell(fill));
}

void ScreenBuffer::clear(const Style& fill) {
    std::fill(cells_.begin(), cells_.end(), blankCell(fill));
}

// Turns the wide character that (x,y) is part of into two independent spaces, each keeping
// its style. Afterwards neither (x,y) nor its former partner carries a wide flag, so the
// caller may overwrite (x,y) freely without breaking the invariant.
void ScreenBuffer::breakWideAt(int x, int y) {
    if (!inBounds(x, y)) return;
    Cell& c = at(x, y);
    if (c.isWideLead()) {
        if (x + 1 < w_) {
            Cell& t = at(x + 1, y);
            if (t.isWideTrail()) {
                t.ch = U' ';
                t.flags = cellflag::None;
            }
        }
        c.ch = U' ';
        c.flags = cellflag::None;
    } else if (c.isWideTrail()) {
        if (x > 0) {
            Cell& l = at(x - 1, y);
            if (l.isWideLead()) {
                l.ch = U' ';
                l.flags = cellflag::None;
            }
        }
        c.ch = U' ';
        c.flags = cellflag::None;
    }
}

void ScreenBuffer::fill(const Rect& r, char32_t ch, const Style& s) {
    const Rect clip = r.intersect(Rect{0, 0, w_, h_});
    if (clip.empty()) return;

    int cw = unicode::charWidth(ch);
    if (cw == 0) {
        // A zero-width "fill character" cannot occupy a cell; fill with blanks instead so the
        // style still applies (fill(r, 0, s) behaves like a style-only clear).
        ch = U' ';
        cw = 1;
    }

    if (cw == 1) {
        for (int y = clip.y; y < clip.bottom(); ++y) {
            // Only the wide characters cut by the left/right edge need fixing up; everything
            // strictly inside the rectangle is overwritten anyway.
            breakWideAt(clip.x, y);
            breakWideAt(clip.right() - 1, y);
            Cell* row = &at(clip.x, y);
            const Cell c = Cell{ch, s, cellflag::None};
            std::fill(row, row + clip.w, c);
        }
        return;
    }

    // Wide fill character: tile pairs from the left edge; an odd last column gets a space.
    for (int y = clip.y; y < clip.bottom(); ++y) {
        int x = clip.x;
        for (; x + 1 < clip.right(); x += 2) put(x, y, ch, s);
        if (x < clip.right()) put(x, y, U' ', s);
    }
}

int ScreenBuffer::put(int x, int y, char32_t ch, const Style& s) {
    const int cw = unicode::charWidth(ch);
    if (cw == 0) return 0;
    if (y < 0 || y >= h_ || w_ == 0) return cw;

    if (cw == 1) {
        if (x < 0 || x >= w_) return 1;
        breakWideAt(x, y);
        at(x, y) = Cell{ch, s, cellflag::None};
        return 1;
    }

    // Two-column character.
    if (x == -1) {
        // Only the right half would be visible: show it as a blank, as clipping does.
        breakWideAt(0, y);
        at(0, y) = blankCell(s);
        return 2;
    }
    if (x < 0 || x >= w_) return 2;
    if (x == w_ - 1) {
        // Would start in the last column: replaced by a single space.
        breakWideAt(x, y);
        at(x, y) = blankCell(s);
        return 2;
    }
    breakWideAt(x, y);
    breakWideAt(x + 1, y);
    at(x, y) = Cell{ch, s, cellflag::WideLead};
    at(x + 1, y) = Cell{0, s, cellflag::WideTrail};
    return 2;
}

void ScreenBuffer::setStyle(int x, int y, const Style& s) {
    if (!inBounds(x, y)) return;
    Cell& c = at(x, y);
    c.style = s;
    // Both halves of a wide character always share one style.
    if (c.isWideLead() && x + 1 < w_) {
        Cell& t = at(x + 1, y);
        if (t.isWideTrail()) t.style = s;
    } else if (c.isWideTrail() && x > 0) {
        Cell& l = at(x - 1, y);
        if (l.isWideLead()) l.style = s;
    }
}

}  // namespace ct
