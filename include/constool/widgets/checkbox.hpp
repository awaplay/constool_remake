// constool - check boxes and radio buttons.
#pragma once

#include <functional>
#include <memory>
#include <string>
#include <vector>

#include "constool/core/widget.hpp"

namespace ct {

class CheckBox : public Widget {
public:
    enum class State : uint8_t { Unchecked, Checked, Mixed };

    explicit CheckBox(std::string text = {}, bool checked = false);

    void setText(std::string t);                  // "&Enable": hotkey toggles
    const std::string& text() const { return text_; }
    bool isChecked() const { return state_ == State::Checked; }
    void setChecked(bool c);                      // fires onChange if changed
    State state() const { return state_; }
    void setState(State s);
    void setTriState(bool t) { triState_ = t; }  // Space cycles Unchecked -> Checked -> Mixed
    void toggle();
    std::function<void(bool checked)> onChange;

    Size preferredSize() const override;          // glyph + 1 + text
    void paint(Painter& p) override;              // "[X] Text" (theme.glyphs.checkOn/Off/Mixed)
    bool onKey(const KeyEvent& ev) override;      // Space / Enter toggles
    bool onMouse(const MouseEvent& ev) override;
    char32_t hotkey() const override;
    bool activate() override;

private:
    std::string text_;
    State state_ = State::Unchecked;
    bool triState_ = false;
};

// Shared selection model for a set of RadioButtons.
class RadioGroup {
public:
    int value() const { return value_; }
    void setValue(int v);                         // notifies onChange (if changed) and redraws buttons
    std::function<void(int value)> onChange;

private:
    friend class RadioButton;
    int value_ = -1;
    std::vector<class RadioButton*> buttons_;
};

class RadioButton : public Widget {
public:
    RadioButton(std::string text, std::shared_ptr<RadioGroup> group, int value);
    ~RadioButton() override;

    void setText(std::string t);
    const std::string& text() const { return text_; }
    bool isChecked() const { return group_ && group_->value() == value_; }
    void select();                                // group->setValue(value)
    int value() const { return value_; }
    const std::shared_ptr<RadioGroup>& group() const { return group_; }

    Size preferredSize() const override;
    void paint(Painter& p) override;              // "(*) Text"
    bool onKey(const KeyEvent& ev) override;      // Space / Enter selects
    bool onMouse(const MouseEvent& ev) override;
    char32_t hotkey() const override;
    bool activate() override;

private:
    std::string text_;
    std::shared_ptr<RadioGroup> group_;
    int value_;
};

// Convenience: a vertical (or horizontal) list of radio options with its own group.
// Up/Down (Left/Right when horizontal) move the selection while focused inside it.
class RadioBox : public Widget {
public:
    explicit RadioBox(std::vector<std::string> options = {}, int selected = 0,
                      Orientation o = Orientation::Vertical);
    int addOption(std::string text);
    int selected() const { return group_->value(); }
    void setSelected(int i) { group_->setValue(i); }
    int count() const { return int(buttons_.size()); }
    RadioButton* button(int i) const { return (i >= 0 && i < count()) ? buttons_[size_t(i)] : nullptr; }
    std::function<void(int index)> onChange;
    const std::shared_ptr<RadioGroup>& group() const { return group_; }

    Size preferredSize() const override;
    void layout() override;
    bool onKey(const KeyEvent& ev) override;

private:
    std::shared_ptr<RadioGroup> group_;
    std::vector<RadioButton*> buttons_;
    Orientation orientation_;
};

}  // namespace ct
