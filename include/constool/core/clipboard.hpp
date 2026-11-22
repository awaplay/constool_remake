// constool - Windows clipboard (UTF-8 in/out).
#pragma once

#include <string>
#include <string_view>

namespace ct::clipboard {
bool setText(std::string_view utf8);
std::string getText();        // empty if unavailable
bool hasText();
}  // namespace ct::clipboard
