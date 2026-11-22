// constool - rich text spans and a small inline markup language.
//
// Markup syntax (used by Label::setMarkup, LogView::appendMarkup, Painter::markupText, ...):
//   [red]text[/]            foreground by name (any name accepted by parseColor) or #RRGGBB
//   [fg=#ff8800 bg=blue]..[/]   explicit fg / bg
//   [on blue]..[/]          background shorthand
//   [b] [i] [u] [r] [dim] [s]   bold, italic, underline, reverse, dim, strike (combine: [b u red])
//   [/]                     pops the most recent tag; [/all] resets to the base style
//   [[                      literal '['
// Unknown tags are rendered literally. Tags nest (a stack of styles).
#pragma once

#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "constool/core/types.hpp"

namespace ct {

struct TextSpan {
    std::string text;              // UTF-8, no '\n'
    std::optional<Style> style;    // nullopt = use the base style of whoever draws it

    TextSpan() = default;
    TextSpan(std::string t) : text(std::move(t)) {}
    TextSpan(const char* t) : text(t) {}
    TextSpan(std::string t, Style s) : text(std::move(t)), style(s) {}
};

// One line of styled text.
struct RichLine {
    std::vector<TextSpan> spans;

    RichLine() = default;
    RichLine(std::string plain) { spans.emplace_back(std::move(plain)); }
    RichLine(const char* plain) { spans.emplace_back(plain); }
    RichLine(std::vector<TextSpan> s) : spans(std::move(s)) {}

    RichLine& add(std::string text) { spans.emplace_back(std::move(text)); return *this; }
    RichLine& add(std::string text, Style s) { spans.emplace_back(std::move(text), s); return *this; }
    int width() const;              // display columns
    std::string plainText() const;  // concatenated text
    bool empty() const { return spans.empty(); }
};

// Parse markup into lines (split on '\n'). Spans carry fully resolved styles derived from `base`
// (spans without any tag get nullopt so they follow the drawer's base style).
std::vector<RichLine> parseMarkup(std::string_view markup, const Style& base = Style{});
RichLine parseMarkupLine(std::string_view markup, const Style& base = Style{});
// Remove markup tags, returning plain text.
std::string stripMarkup(std::string_view markup);
// Escape '[' so the text renders literally inside markup.
std::string escapeMarkup(std::string_view text);

// Word-wrap a rich line to `width` columns (same breaking rules as unicode::wrap).
std::vector<RichLine> wrapRich(const RichLine& line, int width);

// "&File" hotkey convention used by buttons, menus, labels and tabs:
//   '&' marks the next character as the hotkey, "&&" is a literal '&'.
struct HotkeyText {
    std::string text;      // display text with '&' markers removed
    int hotIndex = -1;     // byte offset of the hotkey character within `text`, -1 if none
    char32_t hotkey = 0;   // lower-cased hotkey code point, 0 if none
};
HotkeyText parseHotkey(std::string_view textWithAmp);

}  // namespace ct
