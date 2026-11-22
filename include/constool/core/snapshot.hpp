// constool - render a cell frame to an image file using the emulated backend's UEFI font
// renderer (LaffStd 8x19 + procedural + fallback glyphs). Works without any window/console,
// so it is used for headless screenshots, documentation and visual regression tests.
#pragma once

#include <string>

#include "constool/core/buffer.hpp"
#include "constool/core/types.hpp"

namespace ct {
// Writes a 24-bit .bmp. `scale` = integer pixel scale (1 = 8x19 pixels per cell).
// Returns false on I/O failure.
bool saveFrameBitmap(const ScreenBuffer& frame, const Palette& palette, const std::string& pathUtf8, int scale = 1);
}  // namespace ct
