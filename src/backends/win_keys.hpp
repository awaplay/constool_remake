// constool (internal) - Windows virtual-key translation shared by the console and GDI backends.
// Implements the KeyEvent normalization rules documented in constool/core/event.hpp.
#pragma once

#include <windows.h>

#include "constool/core/event.hpp"

namespace ct::detail {

inline Key keyFromVirtualKey(unsigned vk) {
    switch (vk) {
        case VK_RETURN: return Key::Enter;
        case VK_ESCAPE: return Key::Escape;
        case VK_TAB: return Key::Tab;
        case VK_BACK: return Key::Backspace;
        case VK_INSERT: return Key::Insert;
        case VK_DELETE: return Key::Delete;
        case VK_HOME: return Key::Home;
        case VK_END: return Key::End;
        case VK_PRIOR: return Key::PageUp;
        case VK_NEXT: return Key::PageDown;
        case VK_UP: return Key::Up;
        case VK_DOWN: return Key::Down;
        case VK_LEFT: return Key::Left;
        case VK_RIGHT: return Key::Right;
        default: break;
    }
    if (vk >= VK_F1 && vk <= VK_F12) return Key(unsigned(Key::F1) + (vk - VK_F1));
    return Key::None;
}

// Unshifted, lower-case character of a virtual key ('a' for 'A', '1', '-', ...) or 0.
inline char32_t charFromVirtualKey(unsigned vk) {
    if (vk >= 'A' && vk <= 'Z') return char32_t(vk - 'A' + 'a');
    if (vk >= '0' && vk <= '9') return char32_t(vk);
    if (vk >= VK_NUMPAD0 && vk <= VK_NUMPAD9) return char32_t('0' + (vk - VK_NUMPAD0));
    switch (vk) {
        case VK_SPACE: return U' ';
        case VK_ADD: return U'+';
        case VK_SUBTRACT: return U'-';
        case VK_MULTIPLY: return U'*';
        case VK_DIVIDE: return U'/';
        case VK_DECIMAL: return U'.';
        default: break;
    }
    UINT ch = MapVirtualKeyW(vk, MAPVK_VK_TO_CHAR) & 0x7FFFFFFFu;   // high bit = dead key
    if (ch >= 0x20 && ch != 0x7F) {
        if (ch >= 'A' && ch <= 'Z') ch = ch - 'A' + 'a';
        return char32_t(ch);
    }
    return 0;
}

inline bool isModifierVirtualKey(unsigned vk) {
    switch (vk) {
        case VK_SHIFT: case VK_LSHIFT: case VK_RSHIFT:
        case VK_CONTROL: case VK_LCONTROL: case VK_RCONTROL:
        case VK_MENU: case VK_LMENU: case VK_RMENU:
        case VK_LWIN: case VK_RWIN: case VK_CAPITAL: case VK_NUMLOCK: case VK_SCROLL:
            return true;
        default:
            return false;
    }
}

// Console dwControlKeyState -> mod flags.
inline uint8_t modsFromConsoleState(DWORD st) {
    uint8_t m = mod::None;
    if (st & SHIFT_PRESSED) m |= mod::Shift;
    if (st & (LEFT_CTRL_PRESSED | RIGHT_CTRL_PRESSED)) m |= mod::Ctrl;
    if (st & (LEFT_ALT_PRESSED | RIGHT_ALT_PRESSED)) m |= mod::Alt;
    return m;
}

// Current keyboard state -> mod flags (GDI backend; call while handling a key message).
inline uint8_t modsFromKeyboardState() {
    uint8_t m = mod::None;
    if (GetKeyState(VK_SHIFT) & 0x8000) m |= mod::Shift;
    if (GetKeyState(VK_CONTROL) & 0x8000) m |= mod::Ctrl;
    if (GetKeyState(VK_MENU) & 0x8000) m |= mod::Alt;
    return m;
}

// Translate one key-down. `unicodeChar` is the character the OS produced for this key (0 if
// none; already combined from surrogates by the caller). `altGr` = the combination is AltGr
// (Right Alt + Left Ctrl) rather than a real Ctrl+Alt chord. Returns false if no event results
// (e.g. bare modifier keys).
inline bool translateKey(unsigned vk, char32_t unicodeChar, uint8_t mods, bool altGr, KeyEvent& out) {
    out = KeyEvent{};
    Key special = keyFromVirtualKey(vk);
    if (special != Key::None) {
        out.key = special;
        out.mods = mods;
        return true;
    }
    if (isModifierVirtualKey(vk)) return false;
    const bool printable = unicodeChar >= 0x20 && unicodeChar != 0x7F;
    if (altGr && printable) {
        out.key = Key::Char;
        out.ch = unicodeChar;
        out.mods = uint8_t(mods & mod::Shift);
        return true;
    }
    if (mods & (mod::Ctrl | mod::Alt)) {
        char32_t c = charFromVirtualKey(vk);
        if (c == 0 && printable) c = unicodeChar;
        if (c == 0) return false;
        out.key = Key::Char;
        out.ch = c;
        out.mods = mods;
        return true;
    }
    if (printable) {
        out.key = Key::Char;
        out.ch = unicodeChar;
        out.mods = uint8_t(mods & mod::Shift);
        return true;
    }
    return false;
}

}  // namespace ct::detail
