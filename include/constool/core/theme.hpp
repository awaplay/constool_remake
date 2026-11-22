// constool - themes: palette, widget styles and glyph sets.
#pragma once

#include <memory>
#include <string>
#include <string_view>
#include <vector>

#include "constool/core/painter.hpp"
#include "constool/core/types.hpp"

namespace ct {

// Glyphs/decorations used by widgets. Everything is UTF-8 so a theme can pick pure ASCII
// (always safe) or Unicode symbols.
struct Glyphs {
    std::string checkOn = "[X]", checkOff = "[ ]", checkMixed = "[-]";
    std::string radioOn = "(*)", radioOff = "( )";
    std::string buttonLeft = "[ ", buttonRight = " ]";         // "[ OK ]"
    std::string buttonFocusLeft = "[ ", buttonFocusRight = " ]";
    std::string comboArrow = "\xE2\x96\xBC";                    // ▼
    std::string submenuArrow = "\xE2\x96\xBA";                  // ►
    std::string menuCheck = "\xE2\x88\x9A";                     // √
    std::string ellipsis = "...";
    std::string bullet = "*";
    std::string sortAsc = "\xE2\x96\xB2", sortDesc = "\xE2\x96\xBC";   // ▲ ▼
    std::string treeCollapsed = "+", treeExpanded = "-";
    std::string tabLeftMore = "\xE2\x97\x84", tabRightMore = "\xE2\x96\xBA";   // ◄ ►
    char32_t scrollTrack = U'░';   // ░
    char32_t scrollThumb = U'█';   // █
    char32_t progressFull = U'█';  // █
    char32_t progressEmpty = U' ';
    bool progressEighths = true;        // use ▏▎▍▌▋▊▉ partial blocks
    char32_t passwordMask = U'*';
};

struct Theme {
    std::string name;
    Palette palette = Palette::vga();

    Style desktop;                 // root / background fill
    Style text;                    // normal text on window background
    Style textDim;                 // secondary text
    Style textDisabled;
    Style accent;                  // highlighted text (e.g. values, headings)
    Style help;                    // help text panels
    Style error, warning, success, info;

    // windows & dialogs
    Style window, windowBorder, windowTitle, windowTitleInactive;
    BorderStyle windowBorderStyle = BorderStyle::Double;
    Style dialog, dialogBorder, dialogTitle;
    BorderStyle dialogBorderStyle = BorderStyle::Double;
    Style panel, panelBorder, panelTitle;
    BorderStyle panelBorderStyle = BorderStyle::Single;
    bool shadows = true;
    Style shadow;                  // applied to cells under the shadow
    bool shadowKeepsChars = true;
    Point shadowOffset{2, 1};

    // buttons
    Style button, buttonFocused, buttonHot, buttonFocusedHot, buttonDisabled;
    // toggles (checkbox / radio)
    Style toggle, toggleFocused, toggleDisabled;
    // text input
    Style input, inputFocused, inputPlaceholder, inputSelection, inputDisabled;
    // list / combo popup
    Style list, listSelected, listFocusedSelected, listDisabledItem, listHeader;
    // table
    Style tableHeader, tableHeaderSorted, tableRow, tableRowAlt, tableSelected, tableFocusedSelected,
          tableCursorCell, tableGrid, tableFooter, tableMarked;
    // progress
    Style progressFill, progressTrack, progressText;
    // tabs
    Style tabBar, tabActive, tabInactive, tabFocusedActive, tabHot, tabBody;
    // menus
    Style menuBar, menuBarSelected, menuBarHot, menuBarSelectedHot;
    Style menu, menuBorder, menuSelected, menuHot, menuSelectedHot, menuDisabled, menuShortcut;
    BorderStyle menuBorderStyle = BorderStyle::Single;
    // status bar
    Style statusBar, statusKey, statusText, statusMessage;
    // scrollbars
    Style scrollTrack, scrollThumb;
    // charts
    Style chartAxis, chartLabel, chartGrid, chartTitle;
    std::vector<Color> chartSeries;      // series colors, cycled
    // log view levels
    Style logTime, logDebug, logInfo, logWarn, logError;

    Glyphs glyphs;

    // ---- built-in themes
    static std::shared_ptr<Theme> classic();      // Turbo-Vision-ish: blue desktop, gray dialogs
    static std::shared_ptr<Theme> uefiBlue();     // AMI Aptio-like setup: gray body, blue headers
    static std::shared_ptr<Theme> installer();    // Debian-installer/newt: blue bg, gray dialogs, black shadow
    static std::shared_ptr<Theme> modernDark();   // server monitor: dark slate + cyan/green accents (RGB)
    static std::shared_ptr<Theme> modernLight();
    static std::vector<std::shared_ptr<Theme>> builtins();
    static std::shared_ptr<Theme> byName(std::string_view name);   // nullptr if unknown

    Color seriesColor(size_t i) const { return chartSeries.empty() ? colors::LightGreen : chartSeries[i % chartSeries.size()]; }
};

}  // namespace ct
