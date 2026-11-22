// constool - advanced data table.
//
// Features: column sizing (fixed / auto-fit / flex with min), alignment, per-cell and per-row
// colors, conditional formatting callback, striped rows, grid lines (none / vertical / full,
// drawn with junction-merged box chars), sortable columns (click header, or F6/Shift+F6 cycle
// the sort column / Ctrl+R reverse), stable selection across sort/filter/update via row ids,
// single or multi selection (Space marks, Ctrl+A all, Shift+Up/Down extends), row or cell
// cursor mode, frozen leading columns with horizontal scrolling of the rest (Left/Right),
// filtering (text or predicate), type-ahead search on the sort column, inline cell editing
// (Enter/F2 on an editable column; Esc cancels), totals/footer row, hidden columns,
// mouse wheel / click / double-click (activate) and scrollbar.
#pragma once

#include <cmath>
#include <cstdint>
#include <functional>
#include <limits>
#include <optional>
#include <string>
#include <vector>

#include "constool/core/widget.hpp"

namespace ct {

class TextBox;

struct TableCell {
    std::string text;
    double number = std::numeric_limits<double>::quiet_NaN();   // numeric sort key when not NaN
    std::optional<Style> style;

    TableCell() = default;
    TableCell(std::string t) : text(std::move(t)) {}
    TableCell(const char* t) : text(t) {}
    TableCell(std::string t, double n) : text(std::move(t)), number(n) {}
    TableCell(std::string t, Style s) : text(std::move(t)), style(s) {}
    TableCell(std::string t, double n, Style s) : text(std::move(t)), number(n), style(s) {}
    bool hasNumber() const { return !std::isnan(number); }
};

struct TableRow {
    std::vector<TableCell> cells;
    uint64_t id = 0;                     // stable identity (auto-assigned when 0)
    std::optional<Style> style;          // whole-row style override
    bool marked = false;                 // multi-selection mark
};

struct TableColumn {
    std::string title;
    int width = 0;                       // > 0 fixed width; 0 = auto-fit to content (title + cells)
    float flex = 0.0f;                   // > 0: share leftover width (after fixed/auto columns)
    int minWidth = 3;
    int maxWidth = 1000;
    Align align = Align::Left;
    bool sortable = true;
    bool visible = true;
    bool editable = false;
    // Custom ordering: return <0, 0, >0. Default: number if both have one, else case-insensitive text.
    std::function<int(const TableCell& a, const TableCell& b)> compare;

    TableColumn() = default;
    TableColumn(std::string t, int w = 0, Align a = Align::Left) : title(std::move(t)), width(w), align(a) {}
};

class Table : public Widget {
public:
    enum class SelectionMode : uint8_t { None, Single, Multi };
    enum class CursorMode : uint8_t { Row, Cell };
    enum class Grid : uint8_t { None, Vertical, Full };

    Table();
    ~Table() override;

    // ---- columns
    int addColumn(TableColumn c);
    void setColumns(std::vector<TableColumn> cols);
    int columnCount() const { return int(columns_.size()); }
    TableColumn& column(int i) { return columns_[size_t(i)]; }
    const TableColumn& column(int i) const { return columns_[size_t(i)]; }
    void setColumnVisible(int i, bool v);
    void setFrozenColumns(int n) { frozen_ = n; invalidate(); }

    // ---- rows (model indices are insertion order; view order depends on sort/filter)
    int addRow(std::vector<TableCell> cells, uint64_t id = 0);    // returns model index
    int addRow(TableRow row);
    void setRows(std::vector<TableRow> rows);       // keeps selection/scroll by id where possible
    void updateRow(uint64_t id, std::vector<TableCell> cells);    // replace cells of row with id (or add)
    void removeRow(int modelIndex);
    void removeRowById(uint64_t id);
    void clearRows();
    int rowCount() const { return int(rows_.size()); }
    TableRow& row(int modelIndex) { return rows_[size_t(modelIndex)]; }
    const TableRow& row(int modelIndex) const { return rows_[size_t(modelIndex)]; }
    int findRow(uint64_t id) const;                  // model index or -1
    void setCell(int modelIndex, int col, TableCell cell);
    void setFooter(std::vector<TableCell> cells) { footer_ = std::move(cells); hasFooter_ = true; invalidate(); }
    void clearFooter() { hasFooter_ = false; invalidate(); }

    // ---- view: sorting & filtering
    void sortBy(int col, bool ascending = true);     // col < 0 = insertion order
    int sortColumn() const { return sortCol_; }
    bool sortAscending() const { return sortAsc_; }
    void setFilterText(std::string text, int col = -1);   // substring, any column when col < 0
    void setFilter(std::function<bool(const TableRow&)> pred);
    void clearFilter();
    int viewCount() const { return int(view_.size()); }   // rows passing the filter
    int viewToModel(int viewIndex) const;
    int modelToView(int modelIndex) const;           // -1 if filtered out
    void refresh();                                  // recompute view (call after editing rows directly)

    // ---- selection & cursor
    void setSelectionMode(SelectionMode m) { selMode_ = m; invalidate(); }
    void setCursorMode(CursorMode m) { cursorMode_ = m; invalidate(); }
    int currentRow() const;                          // model index or -1
    uint64_t currentRowId() const;
    void setCurrentRow(int modelIndex);
    int currentColumn() const { return curCol_; }
    void setCurrentColumn(int col);
    std::vector<int> markedRows() const;             // model indices (Multi mode)
    void setMarked(int modelIndex, bool marked);
    void markAll(bool marked);
    void ensureVisible(int viewIndex);

    // ---- look
    void setGrid(Grid g) { grid_ = g; invalidate(); }
    void setStriped(bool s) { striped_ = s; invalidate(); }
    void setShowHeader(bool s) { showHeader_ = s; invalidate(); }
    void setShowScrollbar(bool s) { showScrollbar_ = s; invalidate(); }
    void setHighlightWhenUnfocused(bool h) { highlightUnfocused_ = h; invalidate(); }
    void setBorder(bool b) { border_ = b; invalidate(); }          // frame around the table
    // Conditional formatting: return a style to override (applied over row/cell styles).
    void setCellStyler(std::function<std::optional<Style>(const TableRow& row, int col, const TableCell& cell)> fn) { styler_ = std::move(fn); invalidate(); }
    void setEmptyText(std::string t) { emptyText_ = std::move(t); invalidate(); }

    // ---- callbacks
    std::function<void(int modelIndex)> onActivate;            // Enter (non-editable) / double click
    std::function<void(int modelIndex)> onCurrentChanged;
    std::function<void()> onMarksChanged;
    std::function<void(int col, bool ascending)> onSorted;
    // Return false to reject the edit.
    std::function<bool(int modelIndex, int col, const std::string& newText)> onCellEdited;

    // ---- editing
    void beginEdit();                                // on current row / column (if editable)
    void endEdit(bool commit);
    bool isEditing() const { return editor_ != nullptr; }

    // ---- computed geometry (for tests / custom drawing)
    std::vector<int> columnWidths(int availableWidth) const;   // per column (0 for hidden)

    Size preferredSize() const override { return {-1, -1}; }
    void paint(Painter& p) override;
    void layout() override;                          // positions the inline editor
    bool onKey(const KeyEvent& ev) override;
    bool onMouse(const MouseEvent& ev) override;

private:
    void rebuildView(uint64_t keepId);
    int bodyRows() const;
    int compareRows(const TableRow& a, const TableRow& b) const;

    std::vector<TableColumn> columns_;
    std::vector<TableRow> rows_;
    std::vector<int> view_;                          // view index -> model index
    std::vector<TableCell> footer_;
    bool hasFooter_ = false;
    uint64_t nextId_ = 1;
    int sortCol_ = -1;
    bool sortAsc_ = true;
    std::string filterText_;
    int filterCol_ = -1;
    std::function<bool(const TableRow&)> filterFn_;
    SelectionMode selMode_ = SelectionMode::Single;
    CursorMode cursorMode_ = CursorMode::Row;
    int cur_ = -1;                                   // view index
    int curCol_ = 0;
    int anchor_ = -1;
    int top_ = 0;
    int hscroll_ = 0;                                // first scrolled (non-frozen) visible column
    int frozen_ = 0;
    Grid grid_ = Grid::Vertical;
    bool striped_ = true;
    bool showHeader_ = true;
    bool showScrollbar_ = true;
    bool highlightUnfocused_ = true;
    bool border_ = false;
    std::function<std::optional<Style>(const TableRow&, int, const TableCell&)> styler_;
    std::string emptyText_ = "(no data)";
    TextBox* editor_ = nullptr;
    int editRow_ = -1, editCol_ = -1;
    std::string typed_;
    uint64_t typedAt_ = 0;
    bool draggingThumb_ = false;
    int resizingCol_ = -1;
};

}  // namespace ct
