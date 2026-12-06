// constool - rich text spans and inline markup.
#include "constool/core/text.hpp"

#include <sstream>

#include "constool/core/unicode.hpp"

namespace ct {

int RichLine::width() const {
    int w = 0;
    for (const auto& s : spans) w += unicode::stringWidth(s.text);
    return w;
}

std::string RichLine::plainText() const {
    std::string out;
    for (const auto& s : spans) out += s.text;
    return out;
}

namespace {

// Applies one tag body ("b u red on blue", "fg=#ff0000 bg=blue", "/"...) to a style.
// Returns false if any token is not understood (the tag is then rendered literally).
bool applyTag(std::string_view body, Style& st) {
    std::istringstream in{std::string(body)};
    std::string tok;
    bool any = false;
    bool expectBg = false;
    while (in >> tok) {
        any = true;
        std::string low = unicode::toLowerAscii(tok);
        Color c;
        if (expectBg) {
            if (!parseColor(low, c)) return false;
            st.bg = c;
            expectBg = false;
            continue;
        }
        if (low == "b" || low == "bold") st.attrs |= attr::Bold;
        else if (low == "i" || low == "italic") st.attrs |= attr::Italic;
        else if (low == "u" || low == "underline") st.attrs |= attr::Underline;
        else if (low == "r" || low == "reverse") st.attrs |= attr::Reverse;
        else if (low == "dim") st.attrs |= attr::Dim;
        else if (low == "s" || low == "strike") st.attrs |= attr::Strike;
        else if (low == "blink") st.attrs |= attr::Blink;
        else if (low == "on") expectBg = true;
        else if (low.rfind("fg=", 0) == 0) { if (!parseColor(low.substr(3), c)) return false; st.fg = c; }
        else if (low.rfind("bg=", 0) == 0) { if (!parseColor(low.substr(3), c)) return false; st.bg = c; }
        else if (parseColor(low, c)) st.fg = c;
        else return false;
    }
    return any && !expectBg;
}

}  // namespace

std::vector<RichLine> parseMarkup(std::string_view markup, const Style& base) {
    std::vector<RichLine> lines(1);
    std::vector<Style> stack;           // active styles (empty = base / unstyled)
    std::string cur;
    auto flush = [&]() {
        if (cur.empty()) return;
        TextSpan sp(std::move(cur));
        if (!stack.empty()) sp.style = stack.back();
        lines.back().spans.push_back(std::move(sp));
        cur.clear();
    };
    size_t i = 0;
    while (i < markup.size()) {
        char ch = markup[i];
        if (ch == '\n') {
            flush();
            lines.emplace_back();
            ++i;
            continue;
        }
        if (ch == '\r') { ++i; continue; }
        if (ch == '[') {
            if (i + 1 < markup.size() && markup[i + 1] == '[') {
                cur.push_back('[');
                i += 2;
                continue;
            }
            size_t close = markup.find(']', i + 1);
            size_t nl = markup.find('\n', i + 1);
            if (close != std::string_view::npos && (nl == std::string_view::npos || close < nl)) {
                std::string_view body = markup.substr(i + 1, close - i - 1);
                if (body == "/") {
                    flush();
                    if (!stack.empty()) stack.pop_back();
                    i = close + 1;
                    continue;
                }
                if (body == "/all") {
                    flush();
                    stack.clear();
                    i = close + 1;
                    continue;
                }
                Style st = stack.empty() ? base : stack.back();
                if (applyTag(body, st)) {
                    flush();
                    stack.push_back(st);
                    i = close + 1;
                    continue;
                }
            }
        }
        cur.push_back(ch);
        ++i;
    }
    flush();
    return lines;
}

RichLine parseMarkupLine(std::string_view markup, const Style& base) {
    auto lines = parseMarkup(markup, base);
    RichLine out;
    for (size_t k = 0; k < lines.size(); ++k) {
        if (k > 0) out.spans.emplace_back(" ");
        for (auto& s : lines[k].spans) out.spans.push_back(std::move(s));
    }
    return out;
}

std::string stripMarkup(std::string_view markup) {
    std::string out;
    auto lines = parseMarkup(markup);
    for (size_t k = 0; k < lines.size(); ++k) {
        if (k > 0) out.push_back('\n');
        out += lines[k].plainText();
    }
    return out;
}

std::string escapeMarkup(std::string_view text) {
    std::string out;
    out.reserve(text.size());
    for (char c : text) {
        if (c == '[') out += "[[";
        else out.push_back(c);
    }
    return out;
}

std::vector<RichLine> wrapRich(const RichLine& line, int width) {
    // Flatten to code points with a span index, wrap the plain text, then re-split by spans.
    std::u32string chars;
    std::vector<size_t> spanOf;
    for (size_t s = 0; s < line.spans.size(); ++s) {
        for (char32_t c : unicode::toU32(line.spans[s].text)) {
            chars.push_back(c);
            spanOf.push_back(s);
        }
    }
    std::vector<RichLine> out;
    if (width <= 0 || unicode::stringWidth(std::u32string_view(chars)) <= width) {
        out.push_back(line);
        return out;
    }
    std::vector<std::string> wrapped = unicode::wrap(unicode::toUtf8(std::u32string_view(chars)), width);
    // Map wrapped lines back onto the original code point sequence.
    size_t pos = 0;
    for (const auto& wl : wrapped) {
        std::u32string w = unicode::toU32(wl);
        // Skip separators (spaces) dropped at wrap points.
        while (pos < chars.size() && (w.empty() || chars[pos] != w[0]) && chars[pos] == U' ') ++pos;
        RichLine rl;
        size_t k = 0;
        while (k < w.size() && pos < chars.size()) {
            size_t s = spanOf[pos];
            std::string piece;
            while (k < w.size() && pos < chars.size() && spanOf[pos] == s) {
                unicode::appendUtf8(piece, chars[pos]);
                ++pos;
                ++k;
            }
            TextSpan sp(std::move(piece));
            sp.style = line.spans[s].style;
            rl.spans.push_back(std::move(sp));
        }
        out.push_back(std::move(rl));
    }
    return out;
}

HotkeyText parseHotkey(std::string_view textWithAmp) {
    HotkeyText h;
    for (size_t i = 0; i < textWithAmp.size();) {
        if (textWithAmp[i] == '&') {
            if (i + 1 < textWithAmp.size() && textWithAmp[i + 1] == '&') {
                h.text.push_back('&');
                i += 2;
                continue;
            }
            if (i + 1 < textWithAmp.size() && h.hotIndex < 0) {
                size_t j = i + 1;
                char32_t c = unicode::decode(textWithAmp, j);
                h.hotIndex = int(h.text.size());
                h.hotkey = (c >= U'A' && c <= U'Z') ? c + 32 : c;
                h.text.append(textWithAmp.substr(i + 1, j - i - 1));
                i = j;
                continue;
            }
            ++i;
            continue;
        }
        h.text.push_back(textWithAmp[i]);
        ++i;
    }
    return h;
}

}  // namespace ct
