// constool - scrollable list and log view.
#pragma once

#include <deque>
#include <functional>
#include <optional>
#include <string>
#include <vector>

#include "constool/core/text.hpp"
#include "constool/core/widget.hpp"

namespace ct {

// Keys: Up/Down, PgUp/PgDn, Home/End, Enter (onActivate), Space (toggle when checkable),
// type-ahead (letters jump to the next item starting with the typed prefix, 1s timeout).
// Mouse: click selects, double click activates, wheel scrolls, scrollbar drag.
class ListBox : public Widget {
public:
    ListBox();
    explicit ListBox(std::vector<std::string> items);

    void setItems(std::vector<std::string> items);
    void setRichItems(std::vector<RichLine> items);
    int addItem(std::string text);
    int addItem(RichLine line);
    void insertItem(int index, RichLine line);
    void removeItem(int index);
    void setItemText(int index, RichLine line);
    void clear();
    int count() const { return int(items_.size()); }
    std::string itemText(int index) const;
    void setItemEnabled(int index, bool enabled);     // disabled items are skipped by navigation
    void setItemStyle(int index, std::optional<Style> s);

    int currentIndex() const { return current_; }
    void setCurrentIndex(int index);                  // fires onSelectionChanged if changed
    void ensureVisible(int index);
    int topIndex() const { return top_; }

    void setCheckable(bool c) { checkable_ = c; invalidate(); }
    bool isChecked(int index) const;
    void setChecked(int index, bool checked);
    std::vector<int> checkedIndices() const;

    void setShowScrollbar(bool s) { showScrollbar_ = s; invalidate(); }
    void setTypeAhead(bool t) { typeAhead_ = t; }
    void setStyle(std::optional<Style> normal) { style_ = normal; invalidate(); }
    void setSelectedStyle(std::optional<Style> s) { selStyle_ = s; invalidate(); }
    void setHighlightWhenUnfocused(bool h) { highlightUnfocused_ = h; invalidate(); }
    void setPrefixMarker(std::string selected, std::string normal) { markerOn_ = std::move(selected); markerOff_ = std::move(normal); invalidate(); }

    std::function<void(int index)> onSelectionChanged;
    std::function<void(int index)> onActivate;
    std::function<void(int index, bool checked)> onCheckChanged;

    Size preferredSize() const override;              // widest item (+marker/check) x count
    void paint(Painter& p) override;
    bool onKey(const KeyEvent& ev) override;
    bool onMouse(const MouseEvent& ev) override;

private:
    struct Item { RichLine line; bool enabled = true; bool checked = false; std::optional<Style> style; };
    int visibleRows() const;
    std::vector<Item> items_;
    int current_ = -1;
    int top_ = 0;
    bool checkable_ = false;
    bool showScrollbar_ = true;
    bool typeAhead_ = true;
    bool highlightUnfocused_ = true;
    std::string typed_;
    uint64_t typedAt_ = 0;
    std::string markerOn_, markerOff_;
    std::optional<Style> style_, selStyle_;
    bool draggingThumb_ = false;
};

// Append-only colored log with follow mode, filtering and level coloring.
// Keys: Up/Down/PgUp/PgDn/Home/End scroll (scrolling up pauses follow; End resumes).
class LogView : public Widget {
public:
    enum class Level : uint8_t { Plain, Debug, Info, Warn, Error };

    LogView();

    void append(std::string text, Level level = Level::Plain);   // may contain '\n'
    void appendRich(RichLine line, Level level = Level::Plain);
    void appendMarkup(std::string_view markup, Level level = Level::Plain);
    // "[12:00:01] INFO  text" with the time/level colored by theme.logTime / logInfo ...
    void log(Level level, std::string text);
    void clear();
    size_t lineCount() const { return lines_.size(); }

    void setMaxLines(size_t n) { maxLines_ = n; }       // oldest lines are dropped (default 5000)
    void setWrap(bool w) { wrap_ = w; invalidate(); }
    void setShowTimestamps(bool t) { timestamps_ = t; }
    void setFollow(bool f);                             // stick to the bottom
    bool following() const { return follow_; }
    void setFilter(std::string text);                   // case-insensitive substring
    void setMinLevel(Level l);                          // hide lower levels (Plain always shown)
    void setStyle(std::optional<Style> s) { style_ = s; invalidate(); }

    Size preferredSize() const override { return {-1, -1}; }
    void paint(Painter& p) override;
    bool onKey(const KeyEvent& ev) override;
    bool onMouse(const MouseEvent& ev) override;

private:
    struct Line { RichLine text; Level level; };
    std::deque<Line> lines_;
    size_t maxLines_ = 5000;
    bool wrap_ = false;
    bool timestamps_ = true;
    bool follow_ = true;
    int scroll_ = 0;                // first visible display row when not following
    std::string filter_;
    Level minLevel_ = Level::Plain;
    std::optional<Style> style_;
};

}  // namespace ct
