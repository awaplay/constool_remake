// constool (internal) - per-backend factory functions (implemented in each backend's .cpp).
#pragma once

#include <memory>

#include "constool/core/backend.hpp"

namespace ct::detail {
std::unique_ptr<Backend> createConhostBackend();          // src/backends/conhost_backend.cpp
std::unique_ptr<Backend> createWindowsTerminalBackend();  // src/backends/wt_backend.cpp
std::unique_ptr<Backend> createEmulatedBackend();         // src/backends/gdi_backend.cpp
}  // namespace ct::detail
