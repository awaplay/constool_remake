// constool - Application: backend ownership, window stack, event loop, timers.
//
// One Application per process (Application::instance()).
//
// Event dispatch:
//   1. eventFilter (if set) may swallow any event.
//   2. Resize: every window is re-placed (Window::place) and re-laid out; popups with
//      closeOnResize are closed; the next frame is a full redraw. Screens smaller than
//      minimumScreenSize() show a "please enlarge the window" notice instead of the UI.
//   3. Key: app bindings registered with always=true are checked first. Then the event
//      bubbles from the active window's focused widget up to the window (bindings first, then
//      onKey at each level; Window::onKey implements Tab/arrow navigation, default/cancel
//      widgets, Escape and hotkeys). If still unhandled and the active window is not modal,
//      regular app bindings are checked.
//   4. Mouse: a capturing widget (captureMouse) receives everything. Otherwise the top-most
//      window under the pointer is targeted; windows below a modal window get nothing (a press
//      outside a closeOnOutsideClick window closes it and is then dispatched normally if no
//      modal window remains above the target). Presses raise non-modal windows and focus the
//      deepest focusable widget under the pointer; the event bubbles from the deepest widget.
//      Press on a widget captures the mouse until release automatically (drag support).
//   5. CloseRequest: onCloseRequest() (default: quit()).
// After dispatch: posted tasks run, due timers fire, closed windows are destroyed, pending
// layouts run, and if anything was invalidated the frame is repainted and presented.
#pragma once

#include <chrono>
#include <cstdint>
#include <functional>
#include <memory>
#include <mutex>
#include <string>
#include <string_view>
#include <vector>

#include "constool/core/backend.hpp"
#include "constool/core/buffer.hpp"
#include "constool/core/theme.hpp"
#include "constool/core/widget.hpp"
#include "constool/core/window.hpp"

namespace ct {

class Application {
public:
    Application();
    ~Application();
    Application(const Application&) = delete;
    Application& operator=(const Application&) = delete;
    static Application* instance();

    // ------------------------------------------------------------------ backend
    // Creates the backend and the root window. On failure returns false; if the backend
    // relaunched the program in another host (see BackendOptions), relaunched() is true and the
    // caller should simply exit with code 0.
    bool init(const BackendOptions& opts = {}, std::string* error = nullptr);
    bool relaunched() const { return relaunched_; }
    void shutdown();                                  // restore the console / close the window
    // Replace the backend at runtime keeping the whole UI. If the new backend relaunches the
    // program elsewhere, this returns false, relaunched() becomes true and the app quits.
    bool switchBackend(BackendKind kind, std::string* error = nullptr);
    Backend* backend() const { return backend_.get(); }
    BackendKind backendKind() const;
    BackendOptions& backendOptions() { return options_; }

    // ------------------------------------------------------------------ loop
    int run();                                        // until quit(); returns the exit code
    void quit(int exitCode = 0);                      // all (nested) loops return
    bool isRunning() const { return running_; }
    bool isQuitting() const { return quitting_; }
    int exec(Window* w);                              // nested loop until w closes; returns w's result (-1 on quit)
    void processEvents(int timeoutMs = 0);            // one loop iteration (for long synchronous work)

    // ------------------------------------------------------------------ windows (last = top)
    Window* root() const { return root_; }
    template <class W, class... Args>
    W* open(Args&&... args) {
        auto p = std::make_unique<W>(std::forward<Args>(args)...);
        W* raw = p.get();
        addWindow(std::move(p));
        return raw;
    }
    Window* addWindow(std::unique_ptr<Window> w);     // opens on top, places, focuses initial/first widget
    void closeWindow(Window* w, int result = 0);      // deferred (same as w->close(result))
    void raise(Window* w);
    Window* activeWindow() const;                     // top-most open window
    std::vector<Window*> windows() const;
    bool hasModalAbove(const Window* w) const;
    Widget* focusedWidget() const;                    // focused widget of the active window

    // ------------------------------------------------------------------ painting
    void requestRedraw() { dirty_ = true; }
    void requestRelayout() { relayout_ = true; dirty_ = true; }
    void redrawNow();                                 // layout + paint + present immediately
    void setMinimumScreenSize(Size s) { minSize_ = s; requestRedraw(); }
    Size minimumScreenSize() const { return minSize_; }
    Size screenSize() const;
    const ScreenBuffer& frameBuffer() const { return frame_; }   // last painted frame (tests/screenshots)
    uint64_t frameCount() const { return frameCount_; }

    // ------------------------------------------------------------------ theme
    void setTheme(std::shared_ptr<Theme> t);          // applies palette, notifies all widgets, redraws
    const Theme& theme() const { return *theme_; }
    std::shared_ptr<Theme> themePtr() const { return theme_; }

    // ------------------------------------------------------------------ timers (UI thread)
    // owner (optional): the timer is cancelled automatically when that widget is destroyed.
    TimerId setTimeout(int ms, std::function<void()> fn, Widget* owner = nullptr);
    TimerId setInterval(int ms, std::function<void()> fn, Widget* owner = nullptr);
    void cancelTimer(TimerId id);

    // ------------------------------------------------------------------ threads
    void post(std::function<void()> fn);              // thread-safe; runs on the UI thread, wakes the loop

    // ------------------------------------------------------------------ global key bindings
    void bind(const KeyChord& chord, std::function<void()> fn, bool always = false);
    void bind(std::string_view chord, std::function<void()> fn, bool always = false);
    void unbind(const KeyChord& chord);

    // ------------------------------------------------------------------ hooks
    std::function<bool(const Event&)> eventFilter;    // return true to swallow
    std::function<void(Size)> onResize;
    std::function<bool()> onCloseRequest;             // return true to allow quitting (default: quit)

    // ------------------------------------------------------------------ misc
    void captureMouse(Widget* w) { mouseCapture_ = w; }
    void releaseMouse() { mouseCapture_ = nullptr; }
    Widget* mouseCapture() const { return mouseCapture_; }
    void deleteLater(std::unique_ptr<Widget> w);
    void bell();
    void setTitle(std::string_view utf8);
    void setTaskbarProgress(TaskbarProgress state, int percent = 0);
    // Inject an event as if it came from the backend (tests, automation, demos).
    void injectEvent(const Event& ev);
    void dispatch(const Event& ev);                   // dispatch immediately

    // framework (used by Widget/Window)
    void widgetDestroyed(Widget* w);
    void widgetHidden(Widget* w);                     // focus / capture fix-ups

private:
    struct Timer {
        TimerId id;
        std::chrono::steady_clock::time_point due;
        int intervalMs;                               // 0 = one-shot
        std::function<void()> fn;
        Widget* owner;
    };
    struct GlobalBinding { KeyChord chord; std::function<void()> fn; bool always; };

    void iterate(int maxWaitMs);
    int nextTimeoutMs() const;
    void runTimers();
    void runPosted();
    void reapClosedWindows();
    void layoutAll(bool force);
    void paintFrame();
    void dispatchKey(const KeyEvent& ev);
    void dispatchMouse(const MouseEvent& ev);
    void handleResize(Size s);
    bool initBackend(BackendKind kind, std::string* error);

    static Application* instance_;
    std::unique_ptr<Backend> backend_;
    BackendOptions options_;
    std::shared_ptr<Theme> theme_;
    std::vector<std::unique_ptr<Window>> windows_;     // z-order, back = top
    std::vector<std::unique_ptr<Widget>> graveyard_;   // deferred deletes
    Window* root_ = nullptr;
    ScreenBuffer frame_;
    Size lastSize_{};
    Size minSize_{20, 6};
    bool running_ = false;
    bool quitting_ = false;
    bool relaunched_ = false;
    int exitCode_ = 0;
    bool dirty_ = true;
    bool relayout_ = true;
    uint64_t frameCount_ = 0;
    std::vector<Timer> timers_;
    TimerId nextTimerId_ = 1;
    std::mutex postMutex_;
    std::vector<std::function<void()>> posted_;
    std::vector<Event> injected_;
    std::vector<GlobalBinding> bindings_;
    Widget* mouseCapture_ = nullptr;
    int execDepth_ = 0;
};

}  // namespace ct
