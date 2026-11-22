// constool - input events and key chords.
#pragma once

#include <cstdint>
#include <string>
#include <string_view>

#include "constool/core/types.hpp"

namespace ct {

enum class Key : uint16_t {
    None = 0,
    Char,        // printable character (incl. ' '), or Ctrl/Alt + letter/digit (ch = lowercase)
    Enter, Escape, Tab, Backspace,
    Insert, Delete, Home, End, PageUp, PageDown,
    Up, Down, Left, Right,
    F1, F2, F3, F4, F5, F6, F7, F8, F9, F10, F11, F12,
};

namespace mod {
inline constexpr uint8_t None  = 0;
inline constexpr uint8_t Shift = 1 << 0;
inline constexpr uint8_t Ctrl  = 1 << 1;
inline constexpr uint8_t Alt   = 1 << 2;
}  // namespace mod

// Normalization rules (all backends):
//   * Plain typing: key=Char, ch = the produced character (already shifted, e.g. 'S', '!', '中'),
//     mods may contain Shift (ignore it for text input).
//   * Ctrl/Alt combos with letters/digits/punctuation: key=Char, ch = unshifted lowercase key
//     character ('s' for Ctrl+S and Ctrl+Shift+S), mods = Ctrl/Alt (+Shift).
//   * AltGr-produced characters are delivered as plain typing (no Ctrl/Alt in mods).
//   * Special keys use their enum with mods; Shift+Tab is {Tab, Shift}.
//   * Auto-repeat delivers repeated key events.
struct KeyEvent {
    Key key = Key::None;
    char32_t ch = 0;
    uint8_t mods = mod::None;

    constexpr bool shift() const { return (mods & mod::Shift) != 0; }
    constexpr bool ctrl() const { return (mods & mod::Ctrl) != 0; }
    constexpr bool alt() const { return (mods & mod::Alt) != 0; }
    // Exact key + modifier match.
    constexpr bool is(Key k, uint8_t m = mod::None) const { return key == k && mods == m; }
    // Printable text input (no Ctrl/Alt). Shift is ignored.
    constexpr bool isText() const { return key == Key::Char && ch >= 0x20 && !(mods & (mod::Ctrl | mod::Alt)); }
    constexpr bool isChar(char32_t c) const { return isText() && ch == c; }
    constexpr bool isCtrl(char32_t lowerC) const { return key == Key::Char && ch == lowerC && (mods & ~mod::Shift) == mod::Ctrl; }
    constexpr bool isAlt(char32_t lowerC) const { return key == Key::Char && ch == lowerC && (mods & ~mod::Shift) == mod::Alt; }
};

// A key + modifiers pattern used for bindings, e.g. "Ctrl+S", "F10", "Alt+F", "Shift+Tab",
// "PgDn", "Ctrl+PgUp", "Esc", "Enter", "Space", "+", "-", "Ctrl+Shift+Left".
struct KeyChord {
    Key key = Key::None;
    char32_t ch = 0;        // for Key::Char (lowercase for letters)
    uint8_t mods = mod::None;

    constexpr KeyChord() = default;
    constexpr KeyChord(Key k, uint8_t m = mod::None) : key(k), mods(m) {}
    constexpr KeyChord(char32_t c, uint8_t m = mod::None) : key(Key::Char), ch(c), mods(m) {}

    // Parse; returns a chord with key==None on failure. Case-insensitive names:
    // Enter/Return, Esc/Escape, Tab, Backspace/BS, Ins/Insert, Del/Delete, Home, End,
    // PgUp/PageUp, PgDn/PageDown, Up, Down, Left, Right, F1..F12, Space, single characters.
    static KeyChord parse(std::string_view text);
    // Matching: for Key::Char chords without Ctrl/Alt (e.g. "+", "x"), Shift in the event is
    // ignored and the produced character must equal ch (letters compared case-insensitively).
    // Otherwise key, ch (case-insensitive) and mods must match exactly.
    bool matches(const KeyEvent& ev) const;
    std::string toString() const;      // canonical display form, e.g. "Ctrl+S", "F10", "PgDn"
    constexpr bool valid() const { return key != Key::None; }
    constexpr bool operator==(const KeyChord&) const = default;
};

std::string keyName(Key k);   // "Enter", "F10", "PgUp", ...

enum class MouseButton : uint8_t { None, Left, Right, Middle };
enum class MouseAction : uint8_t { Press, Release, Move, DoubleClick, WheelUp, WheelDown, WheelLeft, WheelRight };

struct MouseEvent {
    int x = 0, y = 0;               // cell coordinates (screen space from backends; widget-local in Widget::onMouse)
    MouseButton button = MouseButton::None;   // button that changed (Press/Release/DoubleClick) or is held (Move)
    MouseAction action = MouseAction::Move;
    uint8_t mods = mod::None;
    bool dragging = false;          // Move while a button is held
    Point pos() const { return {x, y}; }
};

enum class EventType : uint8_t {
    Key,
    Mouse,
    Resize,        // screen grid size changed; `size` holds the new size
    CloseRequest,  // user asked to close (window close button, Ctrl+Break, console close)
    FocusIn,       // the console / window gained OS focus
    FocusOut,
    Wake,          // backend woke up because of Backend::wake() (no payload)
};

struct Event {
    EventType type = EventType::Wake;
    KeyEvent key{};
    MouseEvent mouse{};
    Size size{};

    static Event makeKey(const KeyEvent& k) { Event e; e.type = EventType::Key; e.key = k; return e; }
    static Event makeMouse(const MouseEvent& m) { Event e; e.type = EventType::Mouse; e.mouse = m; return e; }
    static Event makeResize(Size s) { Event e; e.type = EventType::Resize; e.size = s; return e; }
    static Event make(EventType t) { Event e; e.type = t; return e; }
};

}  // namespace ct
