// constool - output/input backends.
//
//  * Conhost         : the classic Windows console host window (conhost.exe), driven through the
//                      Console API (WriteConsoleOutputW + CHAR_INFO; the theme's 16-color palette
//                      is written into the console color table). Can disable the scrollbars,
//                      text selection (QuickEdit) and window resizing/maximizing. If the process
//                      is currently hosted by Windows Terminal, it can relaunch itself in a real
//                      conhost window (`conhost.exe <exe> <args>`), since window-level features
//                      only exist there.
//  * WindowsTerminal : runs inside Windows Terminal (requires WT to be installed: wt.exe /
//                      Microsoft.WindowsTerminal[Preview] package). When started outside WT, the
//                      program relaunches itself in a new WT tab/window (`wt.exe ... -- <exe>
//                      <args>`). Inside WT it renders with WT's native VT protocol: alternate
//                      screen (no scrollback), 24-bit color, synchronized output (DEC 2026),
//                      mouse via conpty, title (OSC 2) and taskbar progress (OSC 9;4).
//  * Emulated        : a Win32 GDI window that renders the cell grid itself with the EDK II
//                      "LaffStd" 8x19 UEFI bitmap font (+ procedural block/braille/box glyphs and a
//                      GDI fallback font for CJK), i.e. a pixel-exact "UEFI screen".
// All backends share one key/mouse model (event.hpp) and the same width rules (unicode.hpp).
#pragma once

#include <functional>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

#include "constool/core/buffer.hpp"
#include "constool/core/event.hpp"
#include "constool/core/types.hpp"

namespace ct {

enum class BackendKind : uint8_t { Auto, Conhost, WindowsTerminal, Emulated };

const char* backendKindName(BackendKind k);                    // "auto", "conhost", "wt", "emulated"
const char* backendKindDisplayName(BackendKind k);             // "Console (conhost)", "Windows Terminal", "Emulated UEFI window"
bool parseBackendKind(std::string_view s, BackendKind& out);   // also accepts "terminal", "windowsterminal", "gdi", "window", "uefi"

enum class TaskbarProgress : uint8_t { None, Normal, Error, Indeterminate, Paused };

struct BackendOptions {
    BackendKind kind = BackendKind::Auto;
    std::string title = "constool";      // console / window / tab title (UTF-8)

    // ---- console (Conhost + WindowsTerminal)
    bool disableScrollbars = true;       // conhost: buffer == window size; WT: alternate screen (no scrollback)
    bool disableSelection = true;        // conhost: QuickEdit off; WT: mouse mode on (WT selection needs Shift+drag)
    bool disableResize = false;          // conhost only: lock the window frame (no drag-resize / maximize)
    bool disableCloseButton = false;     // conhost only: grey out [X] (Ctrl+Break still requests close)
    bool mouse = true;                   // report mouse events
    Size consoleSize{0, 0};              // conhost only: requested window size in cells (0 = keep)
    std::string consoleFont;             // conhost only: face name; empty = auto: keep the current font
                                         //   unless it renders box-drawing chars double-width (raster
                                         //   fonts, SimSun/NSimSun, MS Gothic ...) -> switch to "Consolas"
    int consoleFontHeight = 0;           // conhost only: pixel height, 0 = keep
    bool applyPalette = true;            // conhost: write the theme palette into the console color table

    // ---- process relaunching (Conhost <-> WindowsTerminal)
    bool relaunchInWindowsTerminal = true;   // WT requested but not running inside WT: start in WT, then
                                             //   Application::init() returns false and relaunched() == true
    bool relaunchInConhost = true;           // Conhost requested while hosted by WT: start in conhost.exe
    std::vector<std::string> relaunchArgs;   // extra args for the relaunched instance (UTF-8); argv[1..]
                                             //   of this process are forwarded automatically when empty

    // ---- emulated GDI window
    Size gridSize{100, 31};              // initial grid (UEFI 800x600 text mode is 100x31)
    int scale = 0;                       // integer pixel scale, 0 = auto from monitor DPI
    bool resizableGrid = true;           // true: grid follows window size; false: fixed grid, scaled/letterboxed
    bool startMaximized = false;
    std::string wideFallbackFont = "SimSun";      // CJK / wide glyphs (16x19 cell)
    std::string narrowFallbackFont = "Consolas";  // narrow glyphs missing from LaffStd
    bool blinkCursor = true;
};

// Abstract backend. All calls happen on the UI thread except wake().
class Backend {
public:
    virtual ~Backend() = default;

    virtual BackendKind kind() const = 0;
    virtual const char* name() const = 0;

    // Take over the console / create the window. Undone by shutdown() (also called by the
    // destructor). Returns false with a human readable reason on failure. A backend that
    // relaunched the program elsewhere returns false and reports relaunched() == true.
    virtual bool init(const BackendOptions& opts, std::string* error) = 0;
    virtual void shutdown() = 0;
    virtual bool relaunched() const { return false; }

    virtual Size size() const = 0;                 // current grid size in cells

    // Show `frame` (if its size differs from size(), the backend draws what fits). Backends keep
    // a copy of the last presented frame and only transmit changed cells unless invalidate()
    // was called. cursorVisible=false hides the text cursor.
    virtual void present(const ScreenBuffer& frame, Point cursor, bool cursorVisible) = 0;
    virtual void invalidate() = 0;

    // Wait up to timeoutMs (0 = don't wait, <0 = infinite) for input or wake(), translate pending
    // input into events and append them to `out`. Backends emit EventType::Resize whenever size()
    // changes (console window size changes are additionally polled).
    virtual void poll(std::vector<Event>& out, int timeoutMs) = 0;
    virtual void wake() = 0;                       // thread-safe

    virtual void setTitle(std::string_view utf8) = 0;
    virtual void setPalette(const Palette& pal) = 0;
    virtual void setTaskbarProgress(TaskbarProgress state, int percent) { (void)state; (void)percent; }
    virtual void bell() {}

    // Set by the Application. Backends stuck in a nested OS modal loop (e.g. the Win32 window
    // sizing loop) call this so the app can process events, re-layout and repaint live.
    std::function<void()> modalPump;
};

// Create a backend (does not init it). Auto: inside Windows Terminal -> WindowsTerminal,
// attached to a console -> Conhost, no console -> Emulated.
std::unique_ptr<Backend> createBackend(BackendKind kind);
BackendKind resolveBackendKind(BackendKind kind);

// Host environment helpers.
namespace host {
bool hasConsole();                       // a console is attached to this process
bool insideWindowsTerminal();            // WT_SESSION is set (hosted by Windows Terminal via conpty)
bool windowsTerminalInstalled();         // wt.exe resolvable (App Execution Alias / PATH / package)
std::wstring windowsTerminalPath();      // full path of wt.exe or empty
// Start this executable again inside Windows Terminal / a classic conhost window with the given
// UTF-8 arguments. Returns false (with error) if it could not be started.
bool relaunchInWindowsTerminal(const std::vector<std::string>& args, const std::string& title, std::string* error);
bool relaunchInConhost(const std::vector<std::string>& args, std::string* error);
std::vector<std::string> commandLineArgs();   // this process's argv[1..] (UTF-8)
}  // namespace host

}  // namespace ct
