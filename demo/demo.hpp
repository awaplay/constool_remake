// constool demo - shared interface between the launcher and the individual demos.
//
// Every demo opens its own full-screen window(s) on top of the launcher (Window::Role::Plain,
// Placement::Fill, modal) and returns immediately; when the demo finishes it closes its
// windows, restores the theme it replaced and calls ctx.onExit().
#pragma once

#include <functional>
#include <memory>
#include <string>

#include "constool/constool.hpp"

namespace demo {

struct DemoContext {
    ct::Application* app = nullptr;
    std::function<void()> onExit;          // back to the launcher (always set)
    bool chinese = false;                  // start in Simplified Chinese where supported
};

// bios_demo.cpp: AMI-Aptio-like UEFI setup utility. "Save & Exit" (or a boot override) reboots
// into startInstallerDemo; leaving without booting the installer calls ctx.onExit.
void startBiosDemo(DemoContext ctx);
// installer_demo.cpp: GRUB menu -> kernel boot log -> newt-style Linux installer wizard.
void startInstallerDemo(DemoContext ctx);
// monitor_demo.cpp: modern server monitoring console (charts, tables, logs, serial, settings).
void startMonitorDemo(DemoContext ctx);
// gallery_demo.cpp: every library widget on tabbed pages (also a manual test bench).
void startGalleryDemo(DemoContext ctx);

// Switches the application theme for the lifetime of the returned guard and restores the
// previous theme when the guard is destroyed (demos keep it alive while running).
class ThemeGuard {
public:
    ThemeGuard(ct::Application* app, std::shared_ptr<ct::Theme> theme)
        : app_(app), previous_(app ? app->themePtr() : nullptr) {
        if (app_ && theme) app_->setTheme(std::move(theme));
    }
    ~ThemeGuard() { if (app_ && previous_) app_->setTheme(previous_); }
    ThemeGuard(const ThemeGuard&) = delete;
    ThemeGuard& operator=(const ThemeGuard&) = delete;

private:
    ct::Application* app_;
    std::shared_ptr<ct::Theme> previous_;
};

// Creates a full-screen plain modal window for a demo screen (no frame, desktop background,
// Esc does not close it, arrow navigation off unless the demo enables it).
ct::Window* openScreen(ct::Application* app, std::string title);

}  // namespace demo
