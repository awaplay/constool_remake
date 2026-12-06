// constool - UTF-8 / UTF-16 conversion and terminal display width.
#include "constool/core/unicode.hpp"

#include <algorithm>
#include <iterator>

namespace ct::unicode {

namespace {

struct CodeRange { char32_t first, last; };
#include "unicode_tables.inc"

template <size_t N>
bool inTable(const CodeRange (&table)[N], char32_t cp) {
    if (cp < table[0].first || cp > table[N - 1].last) return false;
    size_t lo = 0, hi = N;
    while (lo < hi) {
        size_t mid = (lo + hi) / 2;
        if (cp > table[mid].last) lo = mid + 1;
        else if (cp < table[mid].first) hi = mid;
        else return true;
    }
    return false;
}

inline bool isWideChar(char32_t cp) {
    return inTable(kWideRanges, cp);
}

// Characters that may not begin a line (kinsoku) - CJK and ASCII closing punctuation.
bool isNoLineStart(char32_t c) {
    switch (c) {
        case U'，': case U'。': case U'、': case U'；': case U'：': case U'！': case U'？':
        case U'）': case U'」': case U'』': case U'】': case U'〕': case U'〉': case U'》': case U'”':
        case U'’': case U'…': case U'・': case U'〜': case U'～':
        case U'.': case U',': case U';': case U':': case U'!': case U'?': case U')': case U']': case U'}':
            return true;
        default:
            return false;
    }
}

char32_t foldLatin(char32_t c) {
    if (c >= U'A' && c <= U'Z') return c + 32;
    if (c >= 0xC0 && c <= 0xDE && c != 0xD7) return c + 32;
    return c;
}

}  // namespace

char32_t decode(std::string_view s, size_t& i) {
    const unsigned char c0 = static_cast<unsigned char>(s[i]);
    if (c0 < 0x80) { ++i; return c0; }
    int len;
    char32_t cp;
    char32_t minVal;
    if ((c0 & 0xE0) == 0xC0) { len = 2; cp = c0 & 0x1F; minVal = 0x80; }
    else if ((c0 & 0xF0) == 0xE0) { len = 3; cp = c0 & 0x0F; minVal = 0x800; }
    else if ((c0 & 0xF8) == 0xF0) { len = 4; cp = c0 & 0x07; minVal = 0x10000; }
    else { ++i; return ReplacementChar; }
    if (i + size_t(len) > s.size()) { ++i; return ReplacementChar; }
    for (int k = 1; k < len; ++k) {
        const unsigned char c = static_cast<unsigned char>(s[i + size_t(k)]);
        if ((c & 0xC0) != 0x80) { ++i; return ReplacementChar; }
        cp = (cp << 6) | (c & 0x3F);
    }
    if (cp < minVal || cp > 0x10FFFF || (cp >= 0xD800 && cp <= 0xDFFF)) { ++i; return ReplacementChar; }
    i += size_t(len);
    return cp;
}

void appendUtf8(std::string& out, char32_t cp) {
    if (cp > 0x10FFFF || (cp >= 0xD800 && cp <= 0xDFFF)) cp = ReplacementChar;
    if (cp < 0x80) {
        out.push_back(char(cp));
    } else if (cp < 0x800) {
        out.push_back(char(0xC0 | (cp >> 6)));
        out.push_back(char(0x80 | (cp & 0x3F)));
    } else if (cp < 0x10000) {
        out.push_back(char(0xE0 | (cp >> 12)));
        out.push_back(char(0x80 | ((cp >> 6) & 0x3F)));
        out.push_back(char(0x80 | (cp & 0x3F)));
    } else {
        out.push_back(char(0xF0 | (cp >> 18)));
        out.push_back(char(0x80 | ((cp >> 12) & 0x3F)));
        out.push_back(char(0x80 | ((cp >> 6) & 0x3F)));
        out.push_back(char(0x80 | (cp & 0x3F)));
    }
}

std::string toUtf8(char32_t cp) {
    std::string s;
    appendUtf8(s, cp);
    return s;
}

std::string toUtf8(std::u32string_view s) {
    std::string out;
    out.reserve(s.size());
    for (char32_t c : s) appendUtf8(out, c);
    return out;
}

std::u32string toU32(std::string_view utf8) {
    std::u32string out;
    out.reserve(utf8.size());
    for (size_t i = 0; i < utf8.size();) out.push_back(decode(utf8, i));
    return out;
}

std::wstring toWide(std::string_view utf8) {
    std::wstring out;
    out.reserve(utf8.size());
    for (size_t i = 0; i < utf8.size();) {
        char32_t c = decode(utf8, i);
        if (c >= 0x10000) {
            c -= 0x10000;
            out.push_back(wchar_t(0xD800 + (c >> 10)));
            out.push_back(wchar_t(0xDC00 + (c & 0x3FF)));
        } else {
            out.push_back(wchar_t(c));
        }
    }
    return out;
}

std::string fromWide(std::wstring_view w) {
    std::string out;
    out.reserve(w.size());
    for (size_t i = 0; i < w.size(); ++i) {
        char32_t c = char32_t(w[i]);
        if (isHighSurrogate(c)) {
            if (i + 1 < w.size() && isLowSurrogate(char32_t(w[i + 1]))) {
                c = combineSurrogates(c, char32_t(w[i + 1]));
                ++i;
            } else {
                c = ReplacementChar;
            }
        } else if (isLowSurrogate(c)) {
            c = ReplacementChar;
        }
        appendUtf8(out, c);
    }
    return out;
}

int charWidth(char32_t cp) {
    if (cp < 0x7F) return cp >= 0x20 ? 1 : 0;
    if (cp < 0xA0) return 0;                       // DEL + C1 controls
    if (cp < 0x300) return cp == 0xAD ? 0 : 1;     // Latin-1 / Latin Extended fast path
    if (inTable(kZeroWidthRanges, cp)) return 0;
    return isWideChar(cp) ? 2 : 1;
}

int stringWidth(std::string_view utf8) {
    int w = 0;
    for (size_t i = 0; i < utf8.size();) {
        const unsigned char c = static_cast<unsigned char>(utf8[i]);
        if (c >= 0x20 && c < 0x7F) { ++w; ++i; continue; }
        w += charWidth(decode(utf8, i));
    }
    return w;
}

int stringWidth(std::u32string_view s) {
    int w = 0;
    for (char32_t c : s) w += charWidth(c);
    return w;
}

size_t codepointCount(std::string_view utf8) {
    size_t n = 0;
    for (size_t i = 0; i < utf8.size();) { decode(utf8, i); ++n; }
    return n;
}

size_t byteOffsetForColumn(std::string_view utf8, int col) {
    int w = 0;
    size_t i = 0;
    while (i < utf8.size()) {
        if (w >= col) return i;
        w += charWidth(decode(utf8, i));
    }
    return utf8.size();
}

std::string truncate(std::string_view utf8, int maxWidth, std::string_view ellipsis) {
    if (maxWidth <= 0) return {};
    if (stringWidth(utf8) <= maxWidth) return std::string(utf8);
    int ew = stringWidth(ellipsis);
    if (ew > maxWidth) { ellipsis = {}; ew = 0; }
    const int budget = maxWidth - ew;
    std::string out;
    int w = 0;
    for (size_t i = 0; i < utf8.size();) {
        size_t start = i;
        int cw = charWidth(decode(utf8, i));
        if (w + cw > budget) break;
        out.append(utf8.substr(start, i - start));
        w += cw;
    }
    out.append(ellipsis);
    return out;
}

std::string truncateLeft(std::string_view utf8, int maxWidth, std::string_view ellipsis) {
    if (maxWidth <= 0) return {};
    if (stringWidth(utf8) <= maxWidth) return std::string(utf8);
    int ew = stringWidth(ellipsis);
    if (ew > maxWidth) { ellipsis = {}; ew = 0; }
    const int budget = maxWidth - ew;
    std::u32string cps = toU32(utf8);
    int w = 0;
    size_t start = cps.size();
    while (start > 0) {
        int cw = charWidth(cps[start - 1]);
        if (w + cw > budget) break;
        w += cw;
        --start;
    }
    std::string out(ellipsis);
    out += toUtf8(std::u32string_view(cps).substr(start));
    return out;
}

std::string pad(std::string_view utf8, int width, int align) {
    if (width <= 0) return {};
    std::string s = truncate(utf8, width, "");
    int w = stringWidth(s);
    int extra = width - w;
    if (extra <= 0) return s;
    int left = align == 1 ? extra / 2 : (align == 2 ? extra : 0);
    int right = extra - left;
    return std::string(size_t(left), ' ') + s + std::string(size_t(right), ' ');
}

std::vector<std::string> splitLines(std::string_view utf8) {
    std::vector<std::string> lines;
    size_t start = 0;
    for (;;) {
        size_t nl = utf8.find('\n', start);
        std::string_view line = utf8.substr(start, nl == std::string_view::npos ? std::string_view::npos : nl - start);
        if (!line.empty() && line.back() == '\r') line.remove_suffix(1);
        lines.emplace_back(line);
        if (nl == std::string_view::npos) break;
        start = nl + 1;
    }
    return lines;
}

namespace {

// Wraps a single logical line (no '\n') into `out`.
void wrapLine(const std::u32string& line, int width, std::vector<std::string>& out) {
    if (line.empty()) { out.emplace_back(); return; }
    size_t pos = 0;
    const size_t n = line.size();
    while (pos < n) {
        // Skip leading spaces of continuation lines.
        if (pos > 0) while (pos < n && line[pos] == U' ') ++pos;
        if (pos >= n) break;
        int w = 0;
        size_t end = pos;
        size_t lastBreak = std::u32string::npos;   // index where the next line may start
        size_t lastBreakEnd = 0;                   // end of text before that break
        while (end < n) {
            char32_t c = line[end];
            int cw = charWidth(c);
            if (w + cw > width) break;
            w += cw;
            ++end;
            // Break opportunities: after a space, or between wide characters (respecting kinsoku).
            if (c == U' ') {
                lastBreak = end;
                lastBreakEnd = end - 1;
            } else if (end < n) {
                char32_t next = line[end];
                bool cjkHere = cw == 2;
                bool cjkNext = charWidth(next) == 2;
                if ((cjkHere || cjkNext) && next != U' ' && !isNoLineStart(next)) {
                    lastBreak = end;
                    lastBreakEnd = end;
                }
            }
        }
        if (end >= n) {
            out.push_back(toUtf8(std::u32string_view(line).substr(pos, n - pos)));
            break;
        }
        if (line[end] == U' ') {
            // The overflow is a space: break right here.
            out.push_back(toUtf8(std::u32string_view(line).substr(pos, end - pos)));
            pos = end;
            continue;
        }
        if (lastBreak != std::u32string::npos && lastBreak > pos) {
            size_t textEnd = lastBreakEnd;
            while (textEnd > pos && line[textEnd - 1] == U' ') --textEnd;
            out.push_back(toUtf8(std::u32string_view(line).substr(pos, textEnd - pos)));
            pos = lastBreak;
        } else {
            if (end == pos) end = pos + 1;   // a single char wider than the line: emit it anyway
            out.push_back(toUtf8(std::u32string_view(line).substr(pos, end - pos)));
            pos = end;
        }
    }
}

}  // namespace

std::vector<std::string> wrap(std::string_view utf8, int width) {
    std::vector<std::string> lines = splitLines(utf8);
    if (width <= 0) return lines;
    std::vector<std::string> out;
    for (const auto& l : lines) {
        std::u32string u = toU32(l);
        // Trailing spaces never matter for display.
        while (!u.empty() && u.back() == U' ') u.pop_back();
        wrapLine(u, width, out);
    }
    return out;
}

bool containsIgnoreCase(std::string_view haystack, std::string_view needle) {
    if (needle.empty()) return true;
    std::u32string h = toU32(haystack), n = toU32(needle);
    if (n.size() > h.size()) return false;
    for (auto& c : h) c = foldLatin(c);
    for (auto& c : n) c = foldLatin(c);
    return h.find(n) != std::u32string::npos;
}

bool startsWithIgnoreCase(std::string_view s, std::string_view prefix) {
    std::u32string a = toU32(s), b = toU32(prefix);
    if (b.size() > a.size()) return false;
    for (size_t i = 0; i < b.size(); ++i)
        if (foldLatin(a[i]) != foldLatin(b[i])) return false;
    return true;
}

std::string toLowerAscii(std::string_view s) {
    std::string out(s);
    for (char& c : out)
        if (c >= 'A' && c <= 'Z') c = char(c + 32);
    return out;
}

}  // namespace ct::unicode
