// constool - clipped drawing on a ScreenBuffer.
#pragma once

#include <string>
#include <string_view>

#include "constool/core/buffer.hpp"
#include "constool/core/text.hpp"
#include "constool/core/types.hpp"

namespace ct {

enum class BorderStyle : uint8_t {
    None,
    Single,       // ┌─┐│└┘
    Double,       // ╔═╗║╚╝
    Rounded,      // ╭─╮│╰╯
    Heavy,        // ┏━┓┃┗┛
    DoubleTop,    // ╒═╕│╘╛  (double horizontal, single vertical)
    DoubleSide,   // ╓─╖║╙╜  (single horizontal, double vertical)
    Ascii,        // +-+|++
    Block,        // █▀█ █ █▄█ (solid frame using block elements)
    Spaces,       // frame drawn with spaces (only the style shows)
};

enum class LineStyle : uint8_t { Light, Heavy, Double, Ascii, Dashed };

// Box-drawing junction arithmetic (U+2500..U+257F). A box character is decomposed into four arms
// (up, right, down, left), each with a weight: 0 none, 1 light, 2 heavy, 3 double.
namespace boxdraw {
struct Arms { uint8_t up = 0, right = 0, down = 0, left = 0; constexpr bool empty() const { return !up && !right && !down && !left; } };
bool decompose(char32_t ch, Arms& out);          // false if ch is not a (supported) box char
char32_t compose(const Arms& arms);              // best matching box char, 0 if none
// Merge a line char drawn over an existing char: union of arms (new weights win on overlap).
// Returns `incoming` when either is not a box char or no glyph represents the union.
char32_t merge(char32_t existing, char32_t incoming);
}  // namespace boxdraw

// A Painter draws into a ScreenBuffer through a local coordinate system (origin) and a clip
// rectangle. All coordinates passed to drawing calls are LOCAL (0,0 = origin).
// Wide characters straddling the clip's left/right edge are replaced by a space in the visible half.
class Painter {
public:
    explicit Painter(ScreenBuffer& buf);
    Painter(ScreenBuffer& buf, Point origin, Rect clipScreen);

    // Child painter: origin moves to local r.pos(), clip becomes clip ∩ r (in screen space).
    Painter sub(const Rect& localRect) const;
    // Same origin, narrower clip.
    Painter clipped(const Rect& localRect) const;

    ScreenBuffer& buffer() const { return *buf_; }
    Point origin() const { return origin_; }
    Rect clipScreen() const { return clip_; }
    Rect clipLocal() const { return clip_.translated(-origin_.x, -origin_.y); }
    bool visible(int x, int y) const { return clip_.contains(origin_.x + x, origin_.y + y); }
    Point toScreen(Point local) const { return local + origin_; }

    // ---- primitives
    void put(int x, int y, char32_t ch, const Style& s);                 // honors wide chars
    void fill(const Rect& r, char32_t ch, const Style& s);
    void fill(const Rect& r, const Style& s) { fill(r, U' ', s); }
    void setStyle(const Rect& r, const Style& s);                         // restyle, keep chars
    // Patch only fg and/or bg of existing cells (Color::Default in an argument = keep).
    void tint(const Rect& r, Color fg, Color bg);
    const Cell* cellAt(int x, int y) const;                               // nullptr if clipped

    // ---- text (UTF-8). Returns the number of columns the text occupies (even if clipped).
    int text(int x, int y, std::string_view utf8, const Style& s);
    // Draw within [x, x+width): truncates (with ellipsis if `ellipsis`) and aligns. Pads the
    // remaining columns with spaces in style s when `padFill` is true.
    int text(int x, int y, std::string_view utf8, const Style& s, int width, Align align,
             bool ellipsis = true, bool padFill = false);
    // "&Hotkey" text: the hotkey character is drawn with `hot`.
    int hotkeyText(int x, int y, std::string_view textWithAmp, const Style& normal, const Style& hot);
    // Rich text: spans without style use `base`. Clipped to `width` columns if width >= 0.
    int rich(int x, int y, const RichLine& line, const Style& base, int width = -1);
    int markupText(int x, int y, std::string_view markup, const Style& base, int width = -1);
    // Multi-line text inside r: wraps (if wrap) or truncates, with horizontal + vertical alignment.
    // Returns number of lines drawn.
    int textBox(const Rect& r, std::string_view utf8, const Style& s, Align align = Align::Left,
                VAlign valign = VAlign::Top, bool wrap = true);

    // ---- lines & boxes. With merge=true, line chars combine with existing box chars to form
    // correct junctions (├ ┼ ╬ ╞ ...), which keeps grids/tables intact at any size.
    void hline(int x, int y, int len, const Style& s, LineStyle ls = LineStyle::Light, bool merge = false);
    void vline(int x, int y, int len, const Style& s, LineStyle ls = LineStyle::Light, bool merge = false);
    void box(const Rect& r, const Style& s, BorderStyle bs, bool merge = false);
    // Border + optional title drawn on the top edge: "┤ Title ├" style is NOT used; the title is
    // drawn as " Title " over the top line, aligned, truncated to fit.
    void frame(const Rect& r, const Style& border, BorderStyle bs, std::string_view title = {},
               const Style& titleStyle = Style{}, Align titleAlign = Align::Left, bool merge = false);
    // Horizontal separator across a frame: ├────┤ joined to the frame's vertical borders.
    void separator(int x, int y, int width, const Style& s, BorderStyle frameStyle, LineStyle ls = LineStyle::Light);

    // ---- effects
    // Drop shadow for a window occupying `windowRect` (local): darkens the strip to the right
    // (offset.x columns) and below (offset.y rows), shifted by `offset`. Existing characters are
    // kept and recolored with `shadowStyle` when keepChars, otherwise replaced by spaces.
    void shadow(const Rect& windowRect, const Style& shadowStyle, Point offset = {2, 1}, bool keepChars = true);

    // Scrollbar along a vertical (or horizontal) strip `r` (1 column/row thick).
    void scrollbar(const Rect& r, Orientation o, int total, int visible, int offset,
                   const Style& track, const Style& thumb, char32_t trackCh = U'░', char32_t thumbCh = U'█',
                   bool arrows = false);

private:
    void lineChar(int x, int y, char32_t ch, const Style& s, bool merge);
    ScreenBuffer* buf_;
    Point origin_;
    Rect clip_;
};

// Characters used by box()/frame() for a style: [0]=TL [1]=T [2]=TR [3]=L [4]=R [5]=BL [6]=B [7]=BR
struct BorderChars { char32_t c[8]; };
BorderChars borderChars(BorderStyle bs);
char32_t lineCharH(LineStyle ls);
char32_t lineCharV(LineStyle ls);

}  // namespace ct
