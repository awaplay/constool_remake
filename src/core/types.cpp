// constool - palettes and color helpers.
#include "constool/core/types.hpp"

#include <cctype>
#include <climits>
#include <string>

namespace ct {

Palette Palette::vga() {
    return Palette{{0x000000, 0x0000AA, 0x00AA00, 0x00AAAA, 0xAA0000, 0xAA00AA, 0xAA5500, 0xAAAAAA,
                    0x555555, 0x5555FF, 0x55FF55, 0x55FFFF, 0xFF5555, 0xFF55FF, 0xFFFF55, 0xFFFFFF}};
}

Palette Palette::uefi() {
    // EDK II GraphicsConsole mGraphicsEfiColors (converted from BGR).
    return Palette{{0x000000, 0x000098, 0x009800, 0x009898, 0x980000, 0x980098, 0x989800, 0x989898,
                    0x303030, 0x0000FF, 0x00FF00, 0x00FFFF, 0xFF0000, 0xFF00FF, 0xFFFF00, 0xFFFFFF}};
}

Palette Palette::campbell() {
    return Palette{{0x0C0C0C, 0x0037DA, 0x13A10E, 0x3A96DD, 0xC50F1F, 0x881798, 0xC19C00, 0xCCCCCC,
                    0x767676, 0x3B78FF, 0x16C60C, 0x61D6D6, 0xE74856, 0xB4009E, 0xF9F1A5, 0xF2F2F2}};
}

uint32_t resolveRgb(const Color& c, const Palette& pal, bool isBackground) {
    switch (c.kind) {
        case Color::Kind::Rgb: return c.toHex();
        case Color::Kind::Indexed: return pal.rgb[c.index() & 15];
        default: return isBackground ? pal.rgb[0] : pal.rgb[7];
    }
}

int nearestPaletteIndex(uint32_t rgb, const Palette& pal) {
    const int r = int((rgb >> 16) & 0xFF), g = int((rgb >> 8) & 0xFF), b = int(rgb & 0xFF);
    int best = 0;
    long long bestD = LLONG_MAX;
    for (int i = 0; i < 16; ++i) {
        const uint32_t p = pal.rgb[size_t(i)];
        const int pr = int((p >> 16) & 0xFF), pg = int((p >> 8) & 0xFF), pb = int(p & 0xFF);
        const long long rmean = (r + pr) / 2;
        const long long dr = r - pr, dg = g - pg, db = b - pb;
        // "redmean" perceptual approximation
        const long long d = (((512 + rmean) * dr * dr) >> 8) + 4 * dg * dg + (((767 - rmean) * db * db) >> 8);
        if (d < bestD) { bestD = d; best = i; }
    }
    return best;
}

bool parseColor(std::string_view text, Color& out) {
    std::string s;
    for (char ch : text)
        if (ch != ' ' && ch != '_' && ch != '-') s.push_back(char(std::tolower(static_cast<unsigned char>(ch))));
    if (s.empty()) return false;
    auto hexVal = [](char ch) -> int {
        if (ch >= '0' && ch <= '9') return ch - '0';
        if (ch >= 'a' && ch <= 'f') return ch - 'a' + 10;
        return -1;
    };
    std::string hex = s[0] == '#' ? s.substr(1) : s;
    bool allHex = !hex.empty();
    for (char ch : hex) allHex = allHex && hexVal(ch) >= 0;
    if (allHex && (hex.size() == 6 || (hex.size() == 3 && s[0] == '#'))) {
        if (hex.size() == 3) hex = {hex[0], hex[0], hex[1], hex[1], hex[2], hex[2]};
        uint32_t v = 0;
        for (char ch : hex) v = (v << 4) | uint32_t(hexVal(ch));
        out = Color::hex(v);
        return true;
    }
    struct Named { const char* name; int index; };
    static const Named names[] = {
        {"black", 0}, {"blue", 1}, {"darkblue", 1}, {"navy", 1}, {"green", 2}, {"darkgreen", 2},
        {"cyan", 3}, {"darkcyan", 3}, {"teal", 3}, {"red", 4}, {"darkred", 4}, {"maroon", 4},
        {"magenta", 5}, {"darkmagenta", 5}, {"purple", 5}, {"brown", 6}, {"darkyellow", 6}, {"olive", 6},
        {"lightgray", 7}, {"lightgrey", 7}, {"gray", 7}, {"grey", 7}, {"silver", 7},
        {"darkgray", 8}, {"darkgrey", 8}, {"brightblack", 8},
        {"lightblue", 9}, {"brightblue", 9}, {"lightgreen", 10}, {"brightgreen", 10}, {"lime", 10},
        {"lightcyan", 11}, {"brightcyan", 11}, {"aqua", 11}, {"lightred", 12}, {"brightred", 12}, {"pink", 12},
        {"lightmagenta", 13}, {"brightmagenta", 13}, {"fuchsia", 13}, {"yellow", 14}, {"brightyellow", 14},
        {"white", 15}, {"brightwhite", 15},
    };
    if (s == "default" || s == "none") { out = Color{}; return true; }
    for (const auto& n : names) {
        if (s == n.name) { out = Color::indexed(uint8_t(n.index)); return true; }
    }
    return false;
}

}  // namespace ct
