#ifndef UNICODE
#define UNICODE
#endif
#ifndef _UNICODE
#define _UNICODE
#endif

#include "KiraThorneUI.h"
#include "IconBrowserUI.hpp"

#include <cstring>
#include <string_view>
#include <windows.h>

namespace {

struct AppRunner {
    IconBrowser::App& browser;

    void operator()(KTUI::Context& ctx) const {
        RECT clientRect{};
        int width = 840;
        int height = 640;

        if (HWND activeWnd = GetActiveWindow()) {
            if (GetClientRect(activeWnd, &clientRect)) {
                width = static_cast<int>(clientRect.right - clientRect.left);
                height = static_cast<int>(clientRect.bottom - clientRect.top);
            }
        }
        browser.Render(ctx, width, height);
    }
};

void CopyTextToWindowsClipboard(std::string_view text) {
    if (text.empty() || !OpenClipboard(nullptr)) {
        return;
    }

    EmptyClipboard();

    const int wideLen = MultiByteToWideChar(
        CP_UTF8, 0,
        text.data(), static_cast<int>(text.size()),
        nullptr, 0
    );

    if (wideLen > 0) {
        const SIZE_T bytes = static_cast<SIZE_T>(wideLen + 1) * sizeof(wchar_t);
        if (HGLOBAL hMem = GlobalAlloc(GMEM_MOVEABLE, bytes)) {
            if (void* ptr = GlobalLock(hMem)) {
                std::memset(ptr, 0, bytes);
                MultiByteToWideChar(
                    CP_UTF8, 0,
                    text.data(), static_cast<int>(text.size()),
                    static_cast<wchar_t*>(ptr), wideLen
                );
                GlobalUnlock(hMem);
                if (!SetClipboardData(CF_UNICODETEXT, hMem)) {
                    GlobalFree(hMem);
                }
            } else {
                GlobalFree(hMem);
            }
        }
    }

    CloseClipboard();
}

} // namespace

int main() {
    KTUI::Context ui{};
    ui.ApplyTheme(KTUI::Theme::SilverFang);

    if (!ui.Create("Lucide Icon Browser — KiraThorneUI", 840, 640)) {
        return 1;
    }

    IconBrowser::App browser{};
    browser.SetCallbacks({CopyTextToWindowsClipboard, nullptr});

    ui.Run(AppRunner{browser});
    return 0;
}

