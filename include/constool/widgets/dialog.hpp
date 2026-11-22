// constool - dialogs and message boxes (modal, centered, shadowed, re-centered on resize).
#pragma once

#include <functional>
#include <optional>
#include <string>
#include <vector>

#include "constool/core/window.hpp"
#include "constool/widgets/button.hpp"
#include "constool/widgets/panel.hpp"

namespace ct {

// A Window(Role::Dialog) with a body panel and a button row at the bottom.
// Layout: body fills the content area above the button row; buttons are centered (default),
// spaced by 2 columns. Buttons close the dialog with their result unless onButton returns false.
class Dialog : public Window {
public:
    explicit Dialog(std::string title = {}, Size size = {-1, -1});   // -1 = auto from content

    Panel* body() const { return body_; }        // vbox layout, padding (1,0) by default
    Widget* buttonRow() const { return buttonRow_; }
    Button* addButton(std::string text, int result, bool isDefault = false, bool isCancel = false);
    std::function<bool(int result)> onButton;   // return false to keep the dialog open
    void setButtonAlign(Align a) { buttonAlign_ = a; requestLayout(); }
    void setButtonDecoration(Button::Decoration d);

    Size preferredSize() const override;
    void layout() override;

private:
    Panel* body_ = nullptr;
    Widget* buttonRow_ = nullptr;
    std::vector<Button*> buttons_;
    Align buttonAlign_ = Align::Center;
    std::optional<Button::Decoration> buttonDeco_;
};

enum class MessageKind : uint8_t { Info, Warning, Error, Question };

// Non-blocking helpers (require Application::instance()). `done` receives the index of the
// pressed button (-1 for Escape). Text may contain '\n' and is word-wrapped (CJK aware); the
// dialog is sized to fit the text (max ~70% of the screen width).
Dialog* messageBox(std::string title, std::string text, std::vector<std::string> buttons = {"&OK"},
                   std::function<void(int index)> done = {}, MessageKind kind = MessageKind::Info);
Dialog* confirmBox(std::string title, std::string text, std::function<void(bool yes)> done,
                   std::string yes = "&Yes", std::string no = "&No");
Dialog* inputBox(std::string title, std::string prompt, std::string initial,
                 std::function<void(bool ok, const std::string& value)> done, bool password = false);
// BIOS-setup style option chooser: centered, titled list; done(index) or done(-1) on Esc.
Window* choiceBox(std::string title, std::vector<std::string> options, int current,
                  std::function<void(int index)> done);

// Blocking variants (nested event loop via Application::exec).
int messageBoxModal(std::string title, std::string text, std::vector<std::string> buttons = {"&OK"},
                    MessageKind kind = MessageKind::Info);
bool confirmModal(std::string title, std::string text, std::string yes = "&Yes", std::string no = "&No");
std::optional<std::string> inputModal(std::string title, std::string prompt, std::string initial = {},
                                      bool password = false);
int choiceModal(std::string title, std::vector<std::string> options, int current);

}  // namespace ct
