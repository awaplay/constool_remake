// constool - key chords.
#include "constool/core/event.hpp"

#include <vector>

#include "constool/core/unicode.hpp"

namespace ct {

namespace {

struct KeyNameEntry { const char* name; Key key; };
const KeyNameEntry kKeyNames[] = {
    {"enter", Key::Enter}, {"return", Key::Enter}, {"esc", Key::Escape}, {"escape", Key::Escape},
    {"tab", Key::Tab}, {"backspace", Key::Backspace}, {"bs", Key::Backspace},
    {"ins", Key::Insert}, {"insert", Key::Insert}, {"del", Key::Delete}, {"delete", Key::Delete},
    {"home", Key::Home}, {"end", Key::End}, {"pgup", Key::PageUp}, {"pageup", Key::PageUp},
    {"pgdn", Key::PageDown}, {"pagedown", Key::PageDown}, {"up", Key::Up}, {"down", Key::Down},
    {"left", Key::Left}, {"right", Key::Right},
};

char32_t lower(char32_t c) { return (c >= U'A' && c <= U'Z') ? c + 32 : c; }

}  // namespace

std::string keyName(Key k) {
    switch (k) {
        case Key::Enter: return "Enter";
        case Key::Escape: return "Esc";
        case Key::Tab: return "Tab";
        case Key::Backspace: return "Backspace";
        case Key::Insert: return "Ins";
        case Key::Delete: return "Del";
        case Key::Home: return "Home";
        case Key::End: return "End";
        case Key::PageUp: return "PgUp";
        case Key::PageDown: return "PgDn";
        case Key::Up: return "Up";
        case Key::Down: return "Down";
        case Key::Left: return "Left";
        case Key::Right: return "Right";
        case Key::Char: return "Char";
        case Key::None: return "None";
        default: break;
    }
    if (k >= Key::F1 && k <= Key::F12) return "F" + std::to_string(int(k) - int(Key::F1) + 1);
    return "?";
}

KeyChord KeyChord::parse(std::string_view text) {
    KeyChord c;
    // Split on '+' but allow a trailing '+' key ("Ctrl++") and a lone "+".
    std::vector<std::string> parts;
    std::string cur;
    for (size_t i = 0; i < text.size(); ++i) {
        char ch = text[i];
        if (ch == '+' && !cur.empty()) {
            parts.push_back(cur);
            cur.clear();
        } else if (ch == '+' && cur.empty() && i + 1 == text.size()) {
            cur = "+";
        } else if (ch != ' ' || cur.size() > 0) {
            cur.push_back(ch);
        }
    }
    if (!cur.empty()) parts.push_back(cur);
    if (parts.empty()) return c;
    uint8_t mods = mod::None;
    for (size_t i = 0; i + 1 < parts.size(); ++i) {
        std::string m = unicode::toLowerAscii(parts[i]);
        if (m == "ctrl" || m == "control") mods |= mod::Ctrl;
        else if (m == "alt") mods |= mod::Alt;
        else if (m == "shift") mods |= mod::Shift;
        else return KeyChord{};
    }
    std::string last = parts.back();
    std::string low = unicode::toLowerAscii(last);
    for (const auto& e : kKeyNames) {
        if (low == e.name) return KeyChord(e.key, mods);
    }
    if (low.size() >= 2 && low[0] == 'f') {
        bool digits = true;
        for (size_t i = 1; i < low.size(); ++i) digits = digits && low[i] >= '0' && low[i] <= '9';
        if (digits) {
            int n = std::stoi(low.substr(1));
            if (n >= 1 && n <= 12) return KeyChord(Key(int(Key::F1) + n - 1), mods);
        }
    }
    if (low == "space") return KeyChord(U' ', mods);
    if (low == "plus") return KeyChord(U'+', mods);
    if (low == "minus") return KeyChord(U'-', mods);
    if (unicode::codepointCount(last) == 1) {
        size_t i = 0;
        char32_t ch = unicode::decode(last, i);
        return KeyChord(lower(ch), mods);
    }
    return KeyChord{};
}

bool KeyChord::matches(const KeyEvent& ev) const {
    if (key != ev.key) return false;
    if (key != Key::Char) return mods == ev.mods;
    if (!(mods & (mod::Ctrl | mod::Alt))) {
        if (ev.mods & (mod::Ctrl | mod::Alt)) return false;
        return lower(ev.ch) == lower(ch);
    }
    return mods == ev.mods && lower(ev.ch) == lower(ch);
}

std::string KeyChord::toString() const {
    std::string s;
    if (mods & mod::Ctrl) s += "Ctrl+";
    if (mods & mod::Alt) s += "Alt+";
    if (mods & mod::Shift) s += "Shift+";
    if (key == Key::Char) {
        if (ch == U' ') s += "Space";
        else {
            char32_t c = (ch >= U'a' && ch <= U'z') ? ch - 32 : ch;
            unicode::appendUtf8(s, c);
        }
    } else {
        s += keyName(key);
    }
    return s;
}

}  // namespace ct
