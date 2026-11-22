// constool - status bar with key hints, text sections and temporary messages.
#pragma once

#include <functional>
#include <optional>
#include <string>
#include <vector>

#include "constool/core/widget.hpp"

namespace ct {

class StatusBar : public Widget {
public:
    enum class Look : uint8_t {
        Compact,    // "F1 Help  F10 Save  Esc Exit"     key in theme.statusKey, label in statusText
        Uefi,       // "F1:General Help  F10:Save & Exit"
        Bracketed,  // "<F1> Help  <F10> Save"
    };

    StatusBar();

    // Key hint. If `action` is set: clicking runs it, and when bindKey is true the key is bound
    // on the status bar's window (so the hint is always truthful).
    int addKey(std::string key, std::string label, std::function<void()> action = {}, bool bindKey = true);
    // Text section; width constraint relative to the bar (sections after key hints, separated by │).
    int addText(std::string text, Constraint width = Constraint::flex(), Align align = Align::Left);
    void setText(int sectionIndex, std::string text);
    void setSectionStyle(int sectionIndex, std::optional<Style> s);
    void clear();
    // Temporary message replacing the bar content until timeout (0 = until next message/clear).
    void showMessage(std::string text, int timeoutMs = 3000, std::optional<Style> style = std::nullopt);
    void clearMessage();
    // Show the focused widget's toolTip() in the first flex text section when non-empty.
    void setShowFocusTips(bool on) { focusTips_ = on; invalidate(); }
    void setLook(Look l) { look_ = l; invalidate(); }
    void setStyle(std::optional<Style> s) { style_ = s; invalidate(); }

    Size preferredSize() const override { return {-1, 1}; }
    void paint(Painter& p) override;
    bool onMouse(const MouseEvent& ev) override;
    void onAttached() override;

private:
    struct Item {
        bool isKey = false;
        std::string key, text;
        std::function<void()> action;
        bool bindKey = true;
        Constraint width;
        Align align = Align::Left;
        std::optional<Style> style;
        int x = 0, w = 0;      // last painted geometry (for clicks)
    };
    std::vector<Item> items_;
    std::string message_;
    std::optional<Style> messageStyle_;
    TimerId messageTimer_ = 0;
    bool focusTips_ = false;
    Look look_ = Look::Compact;
    std::optional<Style> style_;
    bool bound_ = false;
};

}  // namespace ct
