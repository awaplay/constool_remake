// constool - basic geometry, color and style types.
#pragma once

#include <algorithm>
#include <array>
#include <cstdint>
#include <string>
#include <string_view>

namespace ct {

struct Point {
    int x = 0;
    int y = 0;
    constexpr Point() = default;
    constexpr Point(int x_, int y_) : x(x_), y(y_) {}
    constexpr Point operator+(Point o) const { return {x + o.x, y + o.y}; }
    constexpr Point operator-(Point o) const { return {x - o.x, y - o.y}; }
    constexpr bool operator==(const Point&) const = default;
};

struct Size {
    int w = 0;
    int h = 0;
    constexpr Size() = default;
    constexpr Size(int w_, int h_) : w(w_), h(h_) {}
    constexpr bool empty() const { return w <= 0 || h <= 0; }
    constexpr bool operator==(const Size&) const = default;
};

struct Margins {
    int left = 0, top = 0, right = 0, bottom = 0;
    constexpr Margins() = default;
    constexpr explicit Margins(int all) : left(all), top(all), right(all), bottom(all) {}
    constexpr Margins(int h, int v) : left(h), top(v), right(h), bottom(v) {}
    constexpr Margins(int l, int t, int r, int b) : left(l), top(t), right(r), bottom(b) {}
    constexpr bool operator==(const Margins&) const = default;
};

struct Rect {
    int x = 0, y = 0, w = 0, h = 0;
    constexpr Rect() = default;
    constexpr Rect(int x_, int y_, int w_, int h_) : x(x_), y(y_), w(w_), h(h_) {}
    constexpr Rect(Point p, Size s) : x(p.x), y(p.y), w(s.w), h(s.h) {}

    constexpr int left() const { return x; }
    constexpr int top() const { return y; }
    constexpr int right() const { return x + w; }    // exclusive
    constexpr int bottom() const { return y + h; }   // exclusive
    constexpr Point pos() const { return {x, y}; }
    constexpr Size size() const { return {w, h}; }
    constexpr bool empty() const { return w <= 0 || h <= 0; }
    constexpr bool contains(Point p) const { return p.x >= x && p.y >= y && p.x < x + w && p.y < y + h; }
    constexpr bool contains(int px, int py) const { return contains(Point{px, py}); }
    constexpr Rect translated(int dx, int dy) const { return {x + dx, y + dy, w, h}; }
    constexpr Rect translated(Point d) const { return translated(d.x, d.y); }
    constexpr Rect inset(int l, int t, int r, int b) const {
        return {x + l, y + t, std::max(0, w - l - r), std::max(0, h - t - b)};
    }
    constexpr Rect inset(int n) const { return inset(n, n, n, n); }
    constexpr Rect inset(const Margins& m) const { return inset(m.left, m.top, m.right, m.bottom); }
    constexpr Rect intersect(const Rect& o) const {
        int nx = std::max(x, o.x), ny = std::max(y, o.y);
        int nr = std::min(right(), o.right()), nb = std::min(bottom(), o.bottom());
        if (nr <= nx || nb <= ny) return {nx, ny, 0, 0};
        return {nx, ny, nr - nx, nb - ny};
    }
    constexpr bool intersects(const Rect& o) const { return !intersect(o).empty(); }
    constexpr bool operator==(const Rect&) const = default;
};

enum class Align : uint8_t { Left, Center, Right };
enum class VAlign : uint8_t { Top, Middle, Bottom };
enum class Orientation : uint8_t { Horizontal, Vertical };
enum class Direction : uint8_t { Up, Down, Left, Right };

// ---------------------------------------------------------------- colors

// Color is either "default" (backend default fg/bg = palette[7]/palette[0]),
// one of the 16 palette entries (Windows-console / UEFI EFI_* order), or 24-bit RGB.
struct Color {
    enum class Kind : uint8_t { Default, Indexed, Rgb };
    Kind kind = Kind::Default;
    uint8_t r = 0, g = 0, b = 0;   // for Indexed: r = palette index 0..15

    constexpr Color() = default;
    static constexpr Color rgb(uint8_t r, uint8_t g, uint8_t b) { Color c; c.kind = Kind::Rgb; c.r = r; c.g = g; c.b = b; return c; }
    static constexpr Color hex(uint32_t rrggbb) { return rgb(uint8_t(rrggbb >> 16), uint8_t(rrggbb >> 8), uint8_t(rrggbb)); }
    static constexpr Color indexed(uint8_t i) { Color c; c.kind = Kind::Indexed; c.r = uint8_t(i & 15); return c; }
    static constexpr Color none() { return Color{}; }

    constexpr bool isDefault() const { return kind == Kind::Default; }
    constexpr bool isIndexed() const { return kind == Kind::Indexed; }
    constexpr bool isRgb() const { return kind == Kind::Rgb; }
    constexpr uint8_t index() const { return r; }
    constexpr uint32_t toHex() const { return (uint32_t(r) << 16) | (uint32_t(g) << 8) | b; }
    constexpr bool operator==(const Color&) const = default;
};

// Named palette colors (Windows console / EFI order).
namespace colors {
inline constexpr Color Default      = Color{};
inline constexpr Color Black        = Color::indexed(0);
inline constexpr Color Blue         = Color::indexed(1);
inline constexpr Color Green        = Color::indexed(2);
inline constexpr Color Cyan         = Color::indexed(3);
inline constexpr Color Red          = Color::indexed(4);
inline constexpr Color Magenta      = Color::indexed(5);
inline constexpr Color Brown        = Color::indexed(6);   // dark yellow
inline constexpr Color LightGray    = Color::indexed(7);
inline constexpr Color DarkGray     = Color::indexed(8);
inline constexpr Color LightBlue    = Color::indexed(9);
inline constexpr Color LightGreen   = Color::indexed(10);
inline constexpr Color LightCyan    = Color::indexed(11);
inline constexpr Color LightRed     = Color::indexed(12);
inline constexpr Color LightMagenta = Color::indexed(13);
inline constexpr Color Yellow       = Color::indexed(14);
inline constexpr Color White        = Color::indexed(15);
}  // namespace colors

// 16-entry palette, 0xRRGGBB values. Backends use it to resolve indexed colors
// (VT / emulated) or write it into the console color table (conhost).
struct Palette {
    std::array<uint32_t, 16> rgb{};
    static Palette vga();    // classic VGA/CGA: 0000AA, 00AA00, ... AA5500 brown
    static Palette uefi();   // EDK II GraphicsConsole colors (0x98 / 0xFF / 0x30 levels)
    static Palette campbell(); // Windows Terminal "Campbell"
    constexpr bool operator==(const Palette&) const = default;
};

// Resolve any color to RGB through a palette. Default fg -> palette[7], default bg -> palette[0].
uint32_t resolveRgb(const Color& c, const Palette& pal, bool isBackground);
// Nearest palette index for an RGB value (perceptual weighted distance).
int nearestPaletteIndex(uint32_t rgb, const Palette& pal);
// Parse "#RRGGBB", "RRGGBB", or a color name ("red", "lightblue", "darkgray", "default", "brown", ...).
bool parseColor(std::string_view text, Color& out);

// ---------------------------------------------------------------- style

namespace attr {
inline constexpr uint16_t None      = 0;
inline constexpr uint16_t Bold      = 1 << 0;  // conhost/indexed: rendered as bright color
inline constexpr uint16_t Dim       = 1 << 1;
inline constexpr uint16_t Italic    = 1 << 2;
inline constexpr uint16_t Underline = 1 << 3;
inline constexpr uint16_t Reverse   = 1 << 4;
inline constexpr uint16_t Strike    = 1 << 5;
inline constexpr uint16_t Blink     = 1 << 6;
}  // namespace attr

struct Style {
    Color fg{};
    Color bg{};
    uint16_t attrs = attr::None;

    constexpr Style() = default;
    constexpr Style(Color f, Color b, uint16_t a = attr::None) : fg(f), bg(b), attrs(a) {}

    constexpr Style withFg(Color c) const { Style s = *this; s.fg = c; return s; }
    constexpr Style withBg(Color c) const { Style s = *this; s.bg = c; return s; }
    constexpr Style withAttrs(uint16_t a) const { Style s = *this; s.attrs = a; return s; }
    constexpr Style plus(uint16_t a) const { Style s = *this; s.attrs = uint16_t(s.attrs | a); return s; }
    constexpr Style minus(uint16_t a) const { Style s = *this; s.attrs = uint16_t(s.attrs & ~a); return s; }
    constexpr Style inverted() const { return Style{bg, fg, attrs}; }
    constexpr bool operator==(const Style&) const = default;
};

}  // namespace ct
