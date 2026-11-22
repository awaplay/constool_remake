// constool - UTF-8 / UTF-16 conversion and terminal display width.
//
// All public string APIs in constool take UTF-8 (compile with /utf-8).
// Display width rules (shared by every backend so layout is identical everywhere):
//   * 0  : NUL, C0/C1 controls, combining marks (Mn/Me), ZWJ/ZWNJ/ZWSP, variation selectors, soft hyphen
//   * 2  : East Asian Wide (W) and Fullwidth (F) code points, CJK ideographs incl. extensions,
//          Hangul syllables, emoji with default emoji presentation (U+1F300.., U+1F900.., etc.)
//   * 1  : everything else. East Asian *Ambiguous* characters (box drawing, arrows, "…", "•",
//          Greek, Cyrillic, ...) are deliberately NARROW. Backends make sure the glyphs agree
//          (the conhost backend selects a console font whose box-drawing glyphs are narrow).
#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace ct::unicode {

inline constexpr char32_t ReplacementChar = 0xFFFD;

// Decode one code point at byte offset i and advance i. Invalid / truncated
// sequences yield U+FFFD and advance by one byte. Requires i < s.size().
char32_t decode(std::string_view s, size_t& i);
void appendUtf8(std::string& out, char32_t cp);
std::string toUtf8(char32_t cp);
std::string toUtf8(std::u32string_view s);
std::u32string toU32(std::string_view utf8);
std::wstring toWide(std::string_view utf8);       // UTF-16
std::string fromWide(std::wstring_view utf16);    // lone surrogates -> U+FFFD
inline bool isHighSurrogate(char32_t c) { return c >= 0xD800 && c <= 0xDBFF; }
inline bool isLowSurrogate(char32_t c) { return c >= 0xDC00 && c <= 0xDFFF; }
inline char32_t combineSurrogates(char32_t hi, char32_t lo) { return 0x10000 + ((hi - 0xD800) << 10) + (lo - 0xDC00); }

int charWidth(char32_t cp);                        // 0, 1 or 2 (see rules above)
int stringWidth(std::string_view utf8);
int stringWidth(std::u32string_view s);
size_t codepointCount(std::string_view utf8);

// Byte offset of the first code point whose start column is >= col (clamped to size()).
size_t byteOffsetForColumn(std::string_view utf8, int col);

// Truncate to at most maxWidth columns. If truncation happens and ellipsis is non-empty, the
// ellipsis is appended (counted in the width). Never splits a wide character: a wide char that
// does not fit is dropped (the result may then be 1 column narrower than maxWidth).
std::string truncate(std::string_view utf8, int maxWidth, std::string_view ellipsis = "...");
// Same, but keeps the *end* of the string ("...ixed/path").
std::string truncateLeft(std::string_view utf8, int maxWidth, std::string_view ellipsis = "...");
// Pad with spaces (or truncate) to exactly `width` columns using the given alignment
// (0 = left, 1 = center, 2 = right).
std::string pad(std::string_view utf8, int width, int align = 0);

// Wrap text to lines no wider than `width` columns. Honors '\n'. Latin text breaks at spaces
// (very long words are hard-broken); CJK text may break between any two wide characters;
// closing punctuation (，。、！？）」 etc.) is kept off the start of a line where possible.
// Trailing spaces at wrap points are dropped. width <= 0 returns the input split on '\n'.
std::vector<std::string> wrap(std::string_view utf8, int width);

// Split on '\n' (a trailing "\r" on each line is removed).
std::vector<std::string> splitLines(std::string_view utf8);

// Case-insensitive (ASCII + Latin-1 folding) substring search, used by filters/type-ahead.
bool containsIgnoreCase(std::string_view haystack, std::string_view needle);
bool startsWithIgnoreCase(std::string_view s, std::string_view prefix);
std::string toLowerAscii(std::string_view s);

}  // namespace ct::unicode
