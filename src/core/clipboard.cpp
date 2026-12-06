// constool - Windows clipboard.
#include "constool/core/clipboard.hpp"

#include <windows.h>

#include <cstring>

#include "constool/core/unicode.hpp"

namespace ct::clipboard {

namespace {

bool openClipboard() {
    for (int attempt = 0; attempt < 10; ++attempt) {
        if (OpenClipboard(nullptr)) return true;
        Sleep(5);
    }
    return false;
}

}  // namespace

bool setText(std::string_view utf8) {
    std::wstring w;
    // Windows expects CRLF line endings in CF_UNICODETEXT.
    for (wchar_t c : unicode::toWide(utf8)) {
        if (c == L'\n') w.push_back(L'\r');
        w.push_back(c);
    }
    if (!openClipboard()) return false;
    EmptyClipboard();
    const size_t bytes = (w.size() + 1) * sizeof(wchar_t);
    HGLOBAL mem = GlobalAlloc(GMEM_MOVEABLE, bytes);
    bool ok = false;
    if (mem) {
        if (void* p = GlobalLock(mem)) {
            std::memcpy(p, w.c_str(), bytes);
            GlobalUnlock(mem);
            ok = SetClipboardData(CF_UNICODETEXT, mem) != nullptr;
        }
        if (!ok) GlobalFree(mem);
    }
    CloseClipboard();
    return ok;
}

std::string getText() {
    if (!IsClipboardFormatAvailable(CF_UNICODETEXT) || !openClipboard()) return {};
    std::string out;
    if (HANDLE h = GetClipboardData(CF_UNICODETEXT)) {
        if (const wchar_t* p = static_cast<const wchar_t*>(GlobalLock(h))) {
            std::wstring w(p);
            GlobalUnlock(h);
            std::wstring n;
            n.reserve(w.size());
            for (size_t i = 0; i < w.size(); ++i) {
                if (w[i] == L'\r' && i + 1 < w.size() && w[i + 1] == L'\n') continue;
                n.push_back(w[i]);
            }
            out = unicode::fromWide(n);
        }
    }
    CloseClipboard();
    return out;
}

bool hasText() {
    return IsClipboardFormatAvailable(CF_UNICODETEXT) != FALSE;
}

}  // namespace ct::clipboard
