// ============================================================================
// Worick B. UIKit — KiraThorneUI.h
// Immediate-Mode Cross-Platform GUI & Rendering Toolkit (Win32/D2D/GDI)
// ============================================================================
#pragma once

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <dwmapi.h>
#include <shellapi.h>
#include <winreg.h>
#ifdef DrawText
#undef DrawText
#endif
#include <d2d1_1.h>
#include <dwrite.h>
#include <dxgi1_2.h>
#include <wrl/client.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <functional>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>

namespace KiraThorneUI {

struct Color {
    uint8_t r = 255;
    uint8_t g = 255;
    uint8_t b = 255;
    uint8_t a = 255;

    constexpr Color() noexcept = default;
    constexpr Color(uint8_t red, uint8_t green, uint8_t blue, uint8_t alpha = 255) noexcept
        : r(red), g(green), b(blue), a(alpha) {}

    [[nodiscard]] constexpr COLORREF ToWin32() const noexcept { return RGB(r, g, b); }

    [[nodiscard]] constexpr uint32_t Pack() const noexcept {
        return (static_cast<uint32_t>(a) << 24) |
               (static_cast<uint32_t>(r) << 16) |
               (static_cast<uint32_t>(g) << 8)  |
               static_cast<uint32_t>(b);
    }

    [[nodiscard]] D2D1_COLOR_F ToD2D() const noexcept {
        return D2D1::ColorF(r / 255.0f, g / 255.0f, b / 255.0f, a / 255.0f);
    }

    [[nodiscard]] static Color Lerp(Color a, Color b, float t) noexcept {
        t = std::clamp(t, 0.0f, 1.0f);
        return Color(
            static_cast<uint8_t>(std::round(a.r + (b.r - a.r) * t)),
            static_cast<uint8_t>(std::round(a.g + (b.g - a.g) * t)),
            static_cast<uint8_t>(std::round(a.b + (b.b - a.b) * t)),
            static_cast<uint8_t>(std::round(a.a + (b.a - a.a) * t))
        );
    }
};

enum class Theme : uint8_t {
    SilverFang = 0,
    CyberPurple,
    VelvetRose,
    LightGlass,
    Count
};

struct Style {
    Color windowBg          = Color(13, 10, 12, 255);      // Obsidian Void (fundo principal)
    Color panelBg           = Color(24, 18, 22, 175);      // Smoked Corset (vidro fosco escuro)
    Color childBg           = Color(18, 14, 17, 160);
    Color popupBg           = Color(22, 16, 20, 248);
    Color tooltipBg         = Color(16, 12, 15, 248);
    Color modalDimBg        = Color(6, 4, 5, 210);
    Color border            = Color(196, 200, 208, 145);   // Silver Fang (prata metálica do dragão)
    Color borderFocus       = Color(228, 232, 240, 255);   // Prata polida no foco
    Color text              = Color(244, 244, 248, 255);   // Branco frio nítido
    Color textDim           = Color(156, 148, 154, 255);   // Cinza-malva suave
    Color frameBg           = Color(34, 24, 30, 185);
    Color frameHover        = Color(52, 34, 42, 220);
    Color checkMark         = Color(214, 36, 62, 255);     // Rubi luminoso
    Color sliderGrab        = Color(184, 26, 50, 255);     // Carmesim da pedra do pingente
    Color button            = Color(148, 18, 38, 240);     // Ruby Dragon (primária)
    Color buttonGradEnd     = Color(74, 8, 18, 250);       // Vinho profundo no degradê
    Color buttonHover       = Color(184, 26, 50, 255);     // Crimson Slash (hover)
    Color buttonActive      = Color(108, 12, 26, 255);
    Color toggleActive      = Color(156, 20, 42, 245);
    Color toggleHover       = Color(192, 28, 54, 255);
    Color separator         = Color(196, 200, 208, 45);
    Color disabledBg        = Color(26, 22, 25, 150);
    Color disabledText      = Color(102, 94, 100, 255);
    Color scrollbarBg       = Color(20, 15, 18, 175);
    Color scrollbarGrab     = Color(196, 200, 208, 140);
    Color secondaryBtn      = Color(42, 32, 38, 240);
    Color secondaryBtnHover = Color(62, 46, 55, 250);
    Color success           = Color(129, 199, 132, 255);
    Color warning           = Color(235, 185, 110, 255);
    Color danger            = Color(235, 75, 95, 255);
    Color accent            = Color(196, 200, 208, 255);   // Prata metálica destaque

    int windowPadding   = 16;
    int framePaddingX   = 10;
    int framePaddingY   = 6;
    int itemSpacingX    = 10;
    int itemSpacingY    = 8;
    int rounding        = 8;
    int animFps         = 30;
    int backdropFps     = 15;
};

class Context {
public:
    Style style;
    Theme currentTheme = Theme::SilverFang;
    bool preferD2D = true;
    float backdropSeed = 0.0f;
    HWND hwnd = nullptr;
    float dpiScale = 1.0f;
    int minW = 280;
    int minH = 180;
    std::function<void(const std::string&)> onFileDrop;
    std::function<void()> onTimer;

    [[nodiscard]] bool IsUsingD2D() const noexcept { return activeD2D; }

    struct [[nodiscard]] PanelScope {
        Context& ctx;
        bool active = true;
        PanelScope(Context& c, std::string_view title, Color col, int customW) : ctx(c) {
            ctx.BeginPanel(title, col, customW);
        }
        ~PanelScope() { if (active) ctx.EndPanel(); }
        PanelScope(const PanelScope&) = delete;
        PanelScope& operator=(const PanelScope&) = delete;
        explicit operator bool() const noexcept { return active; }
    };

    struct [[nodiscard]] ChildScope {
        Context& ctx;
        bool active = true;
        ChildScope(Context& c, std::string_view id, int w, int h, bool border) : ctx(c) {
            ctx.BeginChild(id, w, h, border);
        }
        ~ChildScope() { if (active) ctx.EndChild(); }
        ChildScope(const ChildScope&) = delete;
        ChildScope& operator=(const ChildScope&) = delete;
        explicit operator bool() const noexcept { return active; }
    };

    struct [[nodiscard]] DisabledScope {
        Context& ctx;
        bool active = true;
        DisabledScope(Context& c, bool disabled) : ctx(c) {
            ctx.BeginDisabled(disabled);
        }
        ~DisabledScope() { if (active) ctx.EndDisabled(); }
        DisabledScope(const DisabledScope&) = delete;
        DisabledScope& operator=(const DisabledScope&) = delete;
        explicit operator bool() const noexcept { return active; }
    };

    struct [[nodiscard]] ModalScope {
        Context& ctx;
        bool open = false;
        ModalScope(Context& c, std::string_view id, int w, int h) : ctx(c) {
            open = ctx.BeginPopupModal(id, w, h);
        }
        ~ModalScope() { if (open) ctx.EndPopupModal(); }
        ModalScope(const ModalScope&) = delete;
        ModalScope& operator=(const ModalScope&) = delete;
        explicit operator bool() const noexcept { return open; }
    };

    struct [[nodiscard]] IdScope {
        Context& ctx;
        IdScope(Context& c, int id) : ctx(c) { ctx.PushID(id); }
        IdScope(Context& c, std::string_view id) : ctx(c) { ctx.PushID(id); }
        ~IdScope() { ctx.PopID(); }
        IdScope(const IdScope&) = delete;
        IdScope& operator=(const IdScope&) = delete;
        explicit operator bool() const noexcept { return true; }
    };

    PanelScope Panel(std::string_view titleUtf8 = "", Color titleColor = Color(0, 0, 0, 0), int customWidth = -1) {
        return PanelScope(*this, titleUtf8, titleColor, customWidth);
    }
    ChildScope Child(std::string_view idStr, int customW = -1, int customH = 200, bool border = true) {
        return ChildScope(*this, idStr, customW, customH, border);
    }
    DisabledScope Disabled(bool disabled = true) {
        return DisabledScope(*this, disabled);
    }
    ModalScope Modal(std::string_view id, int customW = 420, int customH = 125) {
        return ModalScope(*this, id, customW, customH);
    }
    IdScope ID(int id) { return IdScope(*this, id); }
    IdScope ID(std::string_view id) { return IdScope(*this, id); }

    Context() {
        interactiveRects.reserve(64);
        panelStack.reserve(4);
        modalDraws.reserve(16);
        comboOverlayDraws.reserve(8);
        clipStack.reserve(8);
        childStack.reserve(4);
        idStack.reserve(8);
    }

    ~Context() {
        CleanupResources();
        if (hModD2D1) FreeLibrary(hModD2D1);
        if (hModDWrite) FreeLibrary(hModDWrite);
    }

    void ApplyTheme(Theme theme) {
        currentTheme = theme;
        style = Style{};
        if (theme == Theme::CyberPurple) {
            style.windowBg          = Color(13, 15, 22, 255);     // Azul-noite profundo
            style.panelBg           = Color(24, 26, 38, 155);     // Vidro roxo-escuro translúcido
            style.childBg           = Color(19, 21, 31, 140);
            style.popupBg           = Color(26, 28, 42, 245);
            style.tooltipBg         = Color(20, 22, 34, 248);
            style.modalDimBg        = Color(7, 8, 14, 195);
            style.border            = Color(165, 125, 225, 130);  // Borda ametista suave
            style.borderFocus       = Color(208, 148, 245, 255);  // Lilás neon no foco
            style.text              = Color(244, 242, 250, 255);  // Branco frio
            style.textDim           = Color(172, 164, 196, 255);  // Lavanda acinzentado
            style.frameBg           = Color(32, 35, 50, 165);
            style.frameHover        = Color(48, 52, 74, 205);
            style.checkMark         = Color(214, 154, 248, 255);  // Checkmark lilás brilhante
            style.sliderGrab        = Color(186, 104, 228, 255);  // Barra do slider ametista
            style.button            = Color(142, 44, 205, 235);   // Roxo vibrante original
            style.buttonGradEnd     = Color(86, 20, 148, 245);    // Degradê índigo profundo
            style.buttonHover       = Color(164, 62, 224, 250);
            style.buttonActive      = Color(102, 26, 165, 255);
            style.toggleActive      = Color(148, 48, 210, 240);
            style.toggleHover       = Color(172, 68, 232, 255);
            style.separator         = Color(186, 145, 240, 42);
            style.disabledBg        = Color(26, 24, 36, 150);
            style.disabledText      = Color(112, 106, 132, 255);
            style.scrollbarBg       = Color(20, 22, 34, 170);
            style.scrollbarGrab     = Color(176, 130, 235, 155);
            style.secondaryBtn      = Color(38, 42, 62, 240);
            style.secondaryBtnHover = Color(54, 60, 86, 250);
            style.success           = Color(129, 199, 132, 255);
            style.warning           = Color(255, 213, 79, 255);
            style.danger            = Color(239, 110, 130, 255);
            style.accent            = Color(214, 154, 248, 255);  // Destaque ametista claro
        } else if (theme == Theme::VelvetRose) {
            style.windowBg          = Color(28, 12, 22, 255);     // Ameixa rosado profundo
            style.panelBg           = Color(48, 20, 36, 165);     // Vidro rosa escuro translúcido
            style.childBg           = Color(38, 16, 29, 150);
            style.popupBg           = Color(44, 18, 34, 248);
            style.tooltipBg         = Color(36, 14, 28, 248);
            style.modalDimBg        = Color(14, 5, 10, 200);
            style.border            = Color(248, 175, 198, 170);  // Borda rosa quartzo / ouro rosé
            style.borderFocus       = Color(255, 205, 220, 255);  // Rosa claro brilhante no foco
            style.text              = Color(255, 244, 248, 255);  // Branco perolado rosado
            style.textDim           = Color(218, 176, 194, 255);  // Rosa antigo suave
            style.frameBg           = Color(64, 26, 48, 175);
            style.frameHover        = Color(92, 38, 68, 215);
            style.checkMark         = Color(255, 150, 188, 255);  // Rosa vibrante
            style.sliderGrab        = Color(242, 126, 168, 255);  // Barra do slider rosa quartzo
            style.button            = Color(224, 92, 144, 240);   // Rosa framboesa elegante
            style.buttonGradEnd     = Color(148, 44, 92, 250);    // Degradê magenta escuro
            style.buttonHover       = Color(242, 112, 162, 255);
            style.buttonActive      = Color(178, 58, 108, 255);
            style.toggleActive      = Color(228, 98, 148, 245);
            style.toggleHover       = Color(246, 118, 168, 255);
            style.separator         = Color(248, 175, 198, 48);
            style.disabledBg        = Color(44, 22, 34, 150);
            style.disabledText      = Color(146, 106, 124, 255);
            style.scrollbarBg       = Color(40, 16, 30, 175);
            style.scrollbarGrab     = Color(248, 165, 195, 160);
            style.secondaryBtn      = Color(74, 30, 54, 240);
            style.secondaryBtnHover = Color(102, 42, 74, 250);
            style.accent            = Color(255, 182, 206, 255);  // Destaque rosa champagne
        } else if (theme == Theme::LightGlass) {
            style.windowBg          = Color(234, 238, 244, 255);  // Cinza-pérola suave (sem estourar o branco)
            style.panelBg           = Color(246, 248, 252, 215);  // Cartões branco-gelo translúcidos
            style.childBg           = Color(238, 242, 248, 200);
            style.popupBg           = Color(248, 250, 253, 250);
            style.tooltipBg         = Color(32, 38, 50, 245);
            style.modalDimBg        = Color(20, 26, 38, 120);     // Sombra de modal mais leve no tema claro
            style.border            = Color(186, 196, 212, 185);  // Borda cinza-prata delicada
            style.borderFocus       = Color(45, 110, 215, 255);   // Azul safira nítido no foco
            style.text              = Color(28, 34, 46, 255);     // Grafite escuro (muito mais confortável que preto puro)
            style.textDim           = Color(96, 108, 128, 255);   // Cinza ardósia suave
            style.frameBg           = Color(224, 230, 240, 210);
            style.frameHover        = Color(212, 220, 234, 235);
            style.checkMark         = Color(45, 110, 215, 255);
            style.sliderGrab        = Color(45, 110, 215, 255);
            style.button            = Color(56, 122, 226, 245);   // Azul safira harmonioso (luma < 145 -> texto branco nítido!)
            style.buttonGradEnd     = Color(36, 94, 196, 250);    // Degradê azul profundo coerente
            style.buttonHover       = Color(72, 136, 236, 255);
            style.buttonActive      = Color(30, 82, 176, 255);
            style.toggleActive      = Color(48, 118, 224, 245);
            style.toggleHover       = Color(66, 134, 238, 255);
            style.separator         = Color(175, 186, 204, 95);
            style.disabledBg        = Color(222, 228, 236, 180);
            style.disabledText      = Color(145, 155, 172, 255);
            style.scrollbarBg       = Color(222, 228, 238, 180);
            style.scrollbarGrab     = Color(162, 174, 194, 220);
            style.secondaryBtn      = Color(216, 224, 236, 240);
            style.secondaryBtnHover = Color(200, 210, 226, 250);
            style.success           = Color(34, 138, 68, 255);
            style.warning           = Color(190, 118, 12, 255);
            style.danger            = Color(204, 52, 58, 255);
            style.accent            = Color(38, 102, 204, 255);   // Azul safira elegante
        }
        if (!themeRegSubKey.empty()) {
            HKEY hKey = nullptr;
            if (RegCreateKeyExW(HKEY_CURRENT_USER, themeRegSubKey.c_str(), 0, nullptr,
                                REG_OPTION_NON_VOLATILE, KEY_WRITE, nullptr, &hKey, nullptr) == ERROR_SUCCESS) {
                DWORD val = static_cast<DWORD>(theme);
                RegSetValueExW(hKey, L"Theme", 0, REG_DWORD, reinterpret_cast<const BYTE*>(&val), sizeof(val));
                RegCloseKey(hKey);
            }
        }
        if (hwnd) {
            BOOL useDark = (theme != Theme::LightGlass) ? TRUE : FALSE;
            DwmSetWindowAttribute(hwnd, 20, &useDark, sizeof(useDark));
            DwmSetWindowAttribute(hwnd, 19, &useDark, sizeof(useDark));
        }
    }

    void EnableThemePersistence(std::wstring_view appName) {
        themeRegSubKey = L"Software\\KiraThorneUI\\";
        themeRegSubKey.append(appName);
        HKEY hKey = nullptr;
        DWORD val = 0;
        DWORD size = sizeof(val);
        if (RegOpenKeyExW(HKEY_CURRENT_USER, themeRegSubKey.c_str(), 0, KEY_READ, &hKey) == ERROR_SUCCESS) {
            if (RegQueryValueExW(hKey, L"Theme", nullptr, nullptr, reinterpret_cast<BYTE*>(&val), &size) == ERROR_SUCCESS &&
                val < static_cast<DWORD>(Theme::Count)) {
                ApplyTheme(static_cast<Theme>(val));
            }
            RegCloseKey(hKey);
        }
    }

    void CycleTheme() {
        int next = (static_cast<int>(currentTheme) + 1) % static_cast<int>(Theme::Count);
        ApplyTheme(static_cast<Theme>(next));
    }

    [[nodiscard]] std::string_view GetCurrentThemeName() const noexcept {
        switch (currentTheme) {
            case Theme::CyberPurple: return "Cyber Purple";
            case Theme::VelvetRose:  return "Velvet Rose";
            case Theme::LightGlass:  return "Light Glass";
            default:                 return "Silver Fang";
        }
    }

    bool ThemeSwitcherButton(int customW = 135, int customH = 26) {
        std::string label = "Tema: ";
        label.append(GetCurrentThemeName());
        if (Button(label, customW, customH)) {
            CycleTheme();
            RequestRedraw(true);
            return true;
        }
        return false;
    }

    bool Create(std::string_view titleUtf8, int baseW, int baseH, HICON customIcon = nullptr) {
        EnableDPIAwareness();
        dpiScale = GetSystemDpiScale();

        WNDCLASSEXW wc{};
        wc.cbSize = sizeof(wc);
        wc.style = CS_HREDRAW | CS_VREDRAW | CS_DBLCLKS;
        wc.lpfnWndProc = StaticWndProc;
        wc.hInstance = GetModuleHandleW(nullptr);
        wc.hIcon = customIcon;
        wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
        wc.lpszClassName = L"KiraThorneUI_WindowClass";
        wc.hIconSm = customIcon;
        RegisterClassExW(&wc);

        RECT workArea = {};
        SystemParametersInfoW(SPI_GETWORKAREA, 0, &workArea, 0);
        int screenW = workArea.right - workArea.left;
        int screenH = workArea.bottom - workArea.top;

        int winW = std::min(static_cast<int>(baseW * dpiScale), screenW - 40);
        int winH = std::min(static_cast<int>(baseH * dpiScale), screenH - 40);
        int posX = workArea.left + (screenW - winW) / 2;
        int posY = workArea.top + (screenH - winH) / 2;

        std::wstring titleW = Utf8ToWide(titleUtf8);
        hwnd = CreateWindowW(wc.lpszClassName, titleW.c_str(),
                             WS_OVERLAPPEDWINDOW,
                             posX, posY, winW, winH, nullptr, nullptr, wc.hInstance, this);
        if (!hwnd) return false;

        DragAcceptFiles(hwnd, TRUE);
        BOOL useDark = (currentTheme != Theme::LightGlass) ? TRUE : FALSE;
        DwmSetWindowAttribute(hwnd, 20, &useDark, sizeof(useDark));
        DwmSetWindowAttribute(hwnd, 19, &useDark, sizeof(useDark));

        InitGraphicsBackend();

        ShowWindow(hwnd, SW_SHOW);
        UpdateWindow(hwnd);
        return true;
    }

    void SwitchBackend(bool wantD2D) {
        pendingWantD2D = wantD2D;
        pendingBackendSwitch = true;
        RequestRedraw(true);
    }

    void Run(std::function<void(Context&)> onRender) {
        renderCallback = std::move(onRender);
        RequestRedraw(true);
        MSG msg;
        while (GetMessageW(&msg, nullptr, 0, 0)) {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
    }

    void RequestRedraw(bool force = true) {
        if (!hwnd) return;
        DWORD now = GetTickCount();
        DWORD intervalMs = (style.animFps > 0) ? (1000u / static_cast<UINT>(style.animFps)) : 33u;
        if (force || (now - lastRedrawRequestMs >= intervalMs)) {
            lastRedrawRequestMs = now;
            InvalidateRect(hwnd, nullptr, FALSE);
        }
    }

    [[nodiscard]] bool HasActiveAnimations() const noexcept {
        return hasActiveAnimations || hasBackdropAnimation;
    }

    [[nodiscard]] UINT GetNextFrameDelayMs() const noexcept {
        if (hasActiveAnimations) return (style.animFps > 0) ? std::max(10u, 1000u / static_cast<UINT>(style.animFps)) : 33u;
        if (hasBackdropAnimation) return (style.backdropFps > 0) ? std::max(16u, 1000u / static_cast<UINT>(style.backdropFps)) : 66u;
        return 0u;
    }

    // --- HOOKS PARA SWAPCHAIN / D2D EXTERNO ---

    bool AttachDXGISwapChain(HWND targetHwnd, IDXGISwapChain1* swapChain) {
        hwnd = targetHwnd;
        dpiScale = GetSystemDpiScale();
        externalSwapChain = swapChain;
        if (InitD2DFromSwapChain(swapChain)) {
            activeD2D = true;
            return true;
        }
        return false;
    }

    void ReleaseDXGISwapChain() {
        d2dBgBitmap.Reset();
        d2dBgTarget.Reset();
        d2dBgW = 0;
        d2dBgH = 0;
        if (!d2dContext) return;
        d2dContext->SetTarget(nullptr);
        d2dTargetBitmap.Reset();
    }

    void OnResizeDXGISwapChain() {
        if (!d2dContext || !externalSwapChain) return;
        CreateD2DTargetFromSwapChain(externalSwapChain);
    }

    void AttachD2DHwndTarget(HWND targetHwnd, ID2D1HwndRenderTarget* externalRT) {
        hwnd = targetHwnd;
        dpiScale = GetSystemDpiScale();
        d2dHwndTarget = externalRT;
        if (!d2dFactory || !dwriteFactory) {
            TryLoadD2DRuntime();
            RebuildDWriteFormats();
        }
        if (d2dHwndTarget && !d2dBrush) {
            d2dHwndTarget->CreateSolidColorBrush(D2D1::ColorF(1, 1, 1), &d2dBrush);
        }
        activeD2D = (d2dHwndTarget != nullptr);
    }

    void ReleaseD2DHwndTarget() {
        d2dBgBitmap.Reset();
        d2dBgTarget.Reset();
        d2dBgW = 0;
        d2dBgH = 0;
        textLayoutCache.clear();
        d2dBrush.Reset();
        d2dHwndTarget.Reset();
        activeD2D = false;
    }

    void BeginExternalFrame(int width, int height) {
        clientW = width;
        clientH = height;
        if (!d2dContext) return;
        d2dContext->BeginDraw();
        d2dContext->SetTransform(D2D1::Matrix3x2F::Identity());
        BeginFrameState();
        DrawGlassBackdrop(width, height);
    }

    void EndExternalFrame() {
        if (!d2dContext) return;
        EndFrameState();
        d2dContext->EndDraw();
    }

    void BeginHUDFrame(int width, int height) {
        clientW = width;
        clientH = height;
        BeginFrameState();
    }

    void EndHUDFrame() {
        EndFrameState();
    }

    [[nodiscard]] ID2D1RenderTarget* GetActiveD2DRenderTarget() const noexcept { return ActiveD2DTarget(); }

    bool HandleExternalMessage(UINT msg, WPARAM wParam, LPARAM lParam) {
        switch (msg) {
            case WM_MOUSEMOVE:
                mousePos = { static_cast<short>(LOWORD(lParam)), static_cast<short>(HIWORD(lParam)) };
                return IsAnyItemHovered() || activeDragId != 0 || openComboId != 0;
            case WM_MOUSELEAVE:
                mousePos = { -1, -1 };
                return false;
            case WM_MOUSEWHEEL:
                if (hoveredChildId != 0 || openComboId != 0) {
                    pendingWheelDelta += static_cast<float>(GET_WHEEL_DELTA_WPARAM(wParam)) / static_cast<float>(WHEEL_DELTA);
                    return true;
                }
                return false;
            case WM_LBUTTONDOWN:
                mouseDown = true;
                mouseClicked = true;
                return IsAnyItemHovered() || activeDragId != 0 || openComboId != 0;
            case WM_LBUTTONUP: {
                bool wasDragging = (activeDragId != 0);
                mouseDown = false;
                activeDragId = 0;
                return IsAnyItemHovered() || wasDragging || openComboId != 0;
            }
            case WM_LBUTTONDBLCLK:
                mouseDoubleClicked = true;
                mouseClicked = true;
                return IsAnyItemHovered() || activeDragId != 0 || openComboId != 0;
            case WM_RBUTTONDOWN:
                rightMouseClicked = true;
                return IsAnyItemHovered();
            case WM_CHAR:
                if (focusedInputId != 0) {
                    pendingChars.push_back(static_cast<wchar_t>(wParam));
                    return true;
                }
                return false;

            case WM_KEYDOWN:
            case WM_SYSKEYDOWN:
                if (wParam < keyDown.size()) {
                    if (!keyDown.at(wParam)) keyPressed.at(wParam) = true;
                    keyDown.at(wParam) = true;
                }
                if (focusedInputId != 0) {
                    pendingKeys.push_back(static_cast<UINT>(wParam));
                    return true;
                }
                if (openComboId != 0 && wParam == VK_ESCAPE) {
                    openComboId = 0;
                    return true;
                }
                return false;
            case WM_KEYUP:
            case WM_SYSKEYUP:
                if (wParam < keyDown.size()) {
                    keyDown.at(wParam) = false;
                }
                return false;
            case WM_KILLFOCUS:
                mouseDown = false;
                activeDragId = 0;
                focusedInputId = 0;
                openComboId = 0;
                mousePos = { -1, -1 };
                keyDown.fill(false);
                keyPressed.fill(false);
                return false;
        }
        return false;
    }

    [[nodiscard]] bool IsAnyItemHovered() const noexcept {
        return GetHoveredRectIndex(mousePos) != -1 || hoveredChildId != 0;
    }

    void PushID(int intId) {
        uint32_t seed = idStack.empty() ? 2166136261u : idStack.back();
        seed ^= static_cast<uint32_t>(intId);
        seed *= 16777619u;
        idStack.push_back(seed);
    }

    void PushID(std::string_view strId) {
        uint32_t seed = idStack.empty() ? 2166136261u : idStack.back();
        for (unsigned char c : strId) {
            seed ^= c;
            seed *= 16777619u;
        }
        idStack.push_back(seed);
    }

    void PopID() {
        if (!idStack.empty()) idStack.pop_back();
    }

    [[nodiscard]] bool IsItemHovered() const noexcept { return IsLastItemHovered(); }
    [[nodiscard]] bool IsItemActive() const noexcept { return lastItemActive; }
    [[nodiscard]] bool IsItemClicked(int button = 0) const noexcept {
        if (button == 0) return IsLastItemHovered() && mouseClicked;
        if (button == 1) return IsLastItemHovered() && rightMouseClicked;
        return false;
    }
    [[nodiscard]] bool IsItemDoubleClicked() const noexcept {
        return IsLastItemHovered() && mouseDoubleClicked;
    }
    [[nodiscard]] bool IsKeyPressed(int vkCode) const noexcept {
        return (vkCode >= 0 && vkCode < static_cast<int>(keyPressed.size()))
            ? keyPressed.at(static_cast<size_t>(vkCode))
            : false;
    }
    [[nodiscard]] bool IsKeyDown(int vkCode) const noexcept {
        return (vkCode >= 0 && vkCode < static_cast<int>(keyDown.size()))
            ? keyDown.at(static_cast<size_t>(vkCode))
            : false;
    }

    // --- LAYOUT E CONTROLE FLUENTE ---

    [[nodiscard]] int GetAvailWidth() const noexcept { return std::max(0, regionRight - cursorX); }

    [[nodiscard]] int GetTextWidth(std::string_view textUtf8, bool bold = false) {
        int px = CalcTextWidth(StripIdSuffix(textUtf8), bold);
        return (dpiScale > 0.0f) ? static_cast<int>(std::ceil(px / dpiScale)) : px;
    }

    Context& SetCursorPos(int x, int y) noexcept {
        cursorX = x;
        cursorY = y;
        return *this;
    }

    [[nodiscard]] int GetCursorX() const noexcept { return cursorX; }
    [[nodiscard]] int GetCursorY() const noexcept { return cursorY; }
    [[nodiscard]] int GetClientWidth() const noexcept { return clientW; }
    [[nodiscard]] int GetClientHeight() const noexcept { return clientH; }
    [[nodiscard]] int GetLogicalWidth() const noexcept {
        return (dpiScale > 0.0f) ? static_cast<int>(clientW / dpiScale) : clientW;
    }
    [[nodiscard]] int GetLogicalHeight() const noexcept {
        return (dpiScale > 0.0f) ? static_cast<int>(clientH / dpiScale) : clientH;
    }

    Context& SameLineWrap(int nextItemWidth) noexcept {
        int nextX = lastItemRight + S(style.itemSpacingX);
        if (nextX + S(nextItemWidth) <= regionRight) {
            cursorX = nextX;
            cursorY = lastItemTop;
        } else {
            cursorX = regionLeft;
        }
        return *this;
    }

    Context& AlignTextToFramePadding() noexcept {
        alignTextToFrame = true;
        return *this;
    }

    Context& AlignText() noexcept {
        return AlignTextToFramePadding();
    }

    Context& SameLine(int offsetX = 0) noexcept {
        if (offsetX > 0) cursorX = regionLeft + S(offsetX);
        else cursorX = lastItemRight + S(style.itemSpacingX);
        cursorY = lastItemTop;
        return *this;
    }

    Context& SameLineRight(int offsetFromRight) noexcept {
        cursorX = std::max(regionLeft, regionRight - S(offsetFromRight));
        cursorY = lastItemTop;
        return *this;
    }

    Context& Spacing(int pixels = -1) noexcept {
        cursorY += (pixels < 0) ? S(style.itemSpacingY) : S(pixels);
        return *this;
    }

    Context& Separator() {
        int y = cursorY + S(3);
        int l = regionLeft, r = regionRight;
        Color c = style.border;
        QueueOrDraw([=, this]() { DrawLine(l, y, r, y, c); });
        cursorY += S(10);
        return *this;
    }

    Context& SeparatorText(std::string_view labelUtf8, Color labelCol = Color(0, 0, 0, 0)) {
        std::string disp(StripIdSuffix(labelUtf8));
        int h = S(20);
        int y = cursorY;
        int l = regionLeft, r = regionRight;
        int midY = y + h / 2;
        int textW = CalcTextWidth(disp, true);
        int pad = S(8);
        Color col = (labelCol.a > 0) ? labelCol : style.accent;
        Color lineCol = style.border;

        QueueOrDraw([this, y, l, r, midY, h, textW, pad, col, lineCol, disp = std::move(disp)]() {
            int line1End = l + S(12);
            if (line1End > l) DrawLine(l, midY, line1End, midY, lineCol);
            int textX = line1End + pad;
            int drawW = std::min(textW + S(4), std::max(0, r - textX));
            DrawTextInternal(textX, y, drawW, h, disp, col, true, DT_LEFT);
            int line2Start = textX + drawW + pad;
            if (line2Start < r) DrawLine(line2Start, midY, r, midY, lineCol);
        });

        AdvanceCursor(r - l, h);
        return *this;
    }

    Context& Columns(int count) noexcept {
        if (count <= 1) {
            colCount = 1;
            colIndex = 0;
            regionLeft = savedRegionLeft;
            regionRight = savedRegionRight;
            cursorX = regionLeft;
            cursorY = colMaxY;
        } else {
            colCount = count;
            colIndex = 0;
            savedRegionLeft = regionLeft;
            savedRegionRight = regionRight;
            colStartY = cursorY;
            colMaxY = cursorY;
            UpdateColumnBounds();
        }
        return *this;
    }

    Context& NextColumn() noexcept {
        if (colCount <= 1) return *this;
        colMaxY = std::max(colMaxY, cursorY);
        colIndex = (colIndex + 1) % colCount;
        cursorY = colStartY;
        UpdateColumnBounds();
        return *this;
    }

    void BeginDisabled(bool disabled = true) { disabledStack.push_back(disabled); }
    void EndDisabled() { if (!disabledStack.empty()) disabledStack.pop_back(); }

    // --- CONTAINERS ---

    void BeginPanel(std::string_view titleUtf8 = "", Color titleColor = Color(0, 0, 0, 0), int customWidth = -1) {
        PanelState ps{};
        ps.startY = cursorY;
        ps.left = cursorX;
        ps.right = (customWidth > 0) ? (cursorX + S(customWidth)) : regionRight;
        ps.savedRegionLeft = regionLeft;
        ps.savedRegionRight = regionRight;
        ps.title = std::string(StripIdSuffix(titleUtf8));
        ps.titleColor = (titleColor.a > 0) ? titleColor : style.accent;
        panelStack.push_back(std::move(ps));

        int pad = S(12);
        regionLeft = panelStack.back().left + pad;
        regionRight = panelStack.back().right - pad;
        cursorX = regionLeft;
        cursorY += pad;

        if (!panelStack.back().title.empty()) {
            int availTitleW = std::max(S(24), regionRight - regionLeft);
            int logicalTitleW = (dpiScale > 0.0f) ? static_cast<int>(availTitleW / dpiScale) : availTitleW;
            panelStack.back().titleLines = WrapTextCached(panelStack.back().title, logicalTitleW, true);
            int rows = std::max(1, static_cast<int>(panelStack.back().titleLines.size()));
            cursorY += rows * S(20) + (rows - 1) * S(2) + S(4);
        }
    }

    void EndPanel() {
        if (panelStack.empty()) return;
        PanelState ps = std::move(panelStack.back());
        panelStack.pop_back();

        int pad = S(12);
        int panelBottom = cursorY + pad - S(style.itemSpacingY);
        int w = ps.right - ps.left;
        int h = panelBottom - ps.startY;
        int radius = S(style.rounding);
        Color bg = style.panelBg;
        Color bdr = style.border;

        auto drawSelf = [this, ps = std::move(ps), pad, w, h, radius, bg, bdr]() mutable {
            DrawGlassPanelRect(ps.left, ps.startY, w, h, radius, bg, bdr);
            if (!ps.titleLines.empty()) {
                int lineH = S(20);
                int innerGap = S(2);
                int titleY = ps.startY + S(10);
                for (size_t i = 0; i < ps.titleLines.size(); ++i) {
                    int ly = titleY + static_cast<int>(i) * (lineH + innerGap);
                    DrawTextInternal(ps.left + pad, ly, std::max(0, w - pad * 2), lineH,
                                     ps.titleLines.at(i), ps.titleColor, true, DT_LEFT);
                }
                int rows = static_cast<int>(ps.titleLines.size());
                int sepY = titleY + rows * lineH + (rows - 1) * innerGap + S(2);
                DrawLine(ps.left + pad, sepY, ps.right - pad, sepY, bdr);
            }
            for (auto& fn : ps.deferredDraws) fn();
        };

        if (inModalRender) {
            modalDraws.emplace_back(std::move(drawSelf));
        } else if (!panelStack.empty()) {
            panelStack.back().deferredDraws.emplace_back(std::move(drawSelf));
        } else {
            drawSelf();
        }

        regionLeft = ps.savedRegionLeft;
        regionRight = ps.savedRegionRight;
        cursorX = regionLeft;
        cursorY = panelBottom + S(style.itemSpacingY);
    }

    void BeginChild(std::string_view idStr, int customW = -1, int customH = 200, bool border = true) {
        std::string key = "child_";
        key.append(idStr);
        int id = HashString(key);
        int w = (customW < 0) ? GetAvailWidth() : S(customW);
        int h = (customH <= 0) ? std::max(S(60), clientH - cursorY - S(style.windowPadding)) : S(customH);
        int x = cursorX, y = cursorY;

        float& scrollRef = childScrollMap.try_emplace(id, 0.0f).first->second;
        float maxPrev = childMaxScrollMap.try_emplace(id, 0.0f).first->second;

        bool hovered = !modalBlocking && (openComboId == 0) && IsMouseInRect(x, y, w, h);
        if (hovered) {
            hoveredChildId = id;
            if (std::abs(pendingWheelDelta) > 0.001f) {
                scrollRef -= pendingWheelDelta * S(36);
            }
        }

        float scrollY = std::clamp(scrollRef, 0.0f, maxPrev);
        scrollRef = scrollY;

        ChildState cs{};
        cs.id = id;
        cs.x = x;
        cs.y = y;
        cs.w = w;
        cs.h = h;
        cs.border = border;
        cs.savedRegionLeft = regionLeft;
        cs.savedRegionRight = regionRight;
        cs.savedCursorX = cursorX;
        cs.savedCursorY = cursorY;
        cs.startContentY = y + S(8) - static_cast<int>(std::round(scrollY));
        childStack.push_back(cs);

        Color bgCol = style.childBg;
        Color bdrCol = border ? style.border : style.childBg;
        int rad = S(style.rounding);
        QueueOrDraw([=, this]() {
            DrawRoundRect(x, y, w, h, rad, bgCol, bdrCol);
        });

        int pad = S(10);
        int scrollBarSpace = S(10);
        regionLeft = x + pad;
        regionRight = x + w - pad - scrollBarSpace;
        cursorX = regionLeft;
        cursorY = cs.startContentY;

        int cx = x + 1, cy = y + 1;
        int cw = std::max(0, w - 2), ch = std::max(0, h - 2);
        PushClipLogical(cx, cy, cw, ch);
        QueueOrDraw([=, this]() {
            ApplyClipRect({ cx, cy, cx + cw, cy + ch });
        });
    }

    void EndChild() {
        if (childStack.empty()) return;
        ChildState cs = childStack.back();
        childStack.pop_back();

        PopClipLogical();
        QueueOrDraw([=, this]() {
            RemoveClipRect();
        });

        int contentH = (cursorY - cs.startContentY) + S(8);
        int maxScroll = std::max(0, contentH - cs.h);
        childMaxScrollMap.insert_or_assign(cs.id, static_cast<float>(maxScroll));
        float& scrollY = childScrollMap.try_emplace(cs.id, 0.0f).first->second;
        scrollY = std::clamp(scrollY, 0.0f, static_cast<float>(maxScroll));

        if (maxScroll > 0 && cs.h > S(20)) {
            int barW = S(6);
            int barX = cs.x + cs.w - barW - S(3);
            int barY = cs.y + S(4);
            int barH = cs.h - S(8);

            float visibleRatio = std::clamp(static_cast<float>(cs.h) / static_cast<float>(contentH), 0.12f, 1.0f);
            int grabH = std::max(S(18), static_cast<int>(std::round(barH * visibleRatio)));
            float scrollRatio = scrollY / static_cast<float>(maxScroll);
            int grabY = barY + static_cast<int>(std::round((barH - grabH) * scrollRatio));

            int sbId = HashString("sb_" + std::to_string(cs.id));
            bool sbHovered = RegisterInteractive(barX - S(3), barY, barW + S(6), barH, false);
            if (sbHovered && mouseClicked) {
                activeDragId = sbId;
                childDragOffsetY = static_cast<float>(mousePos.y - grabY);
            }
            if (!mouseDown && activeDragId == sbId) {
                activeDragId = 0;
            }
            if (activeDragId == sbId && barH > grabH) {
                int newGrabY = std::clamp(static_cast<int>(mousePos.y) - static_cast<int>(std::round(childDragOffsetY)), barY, barY + barH - grabH);
                float newRatio = static_cast<float>(newGrabY - barY) / static_cast<float>(barH - grabH);
                scrollY = newRatio * static_cast<float>(maxScroll);
                grabY = newGrabY;
            }

            Color grabCol = (activeDragId == sbId || sbHovered) ? style.borderFocus : style.scrollbarGrab;
            Color sbBg = style.scrollbarBg;
            QueueOrDraw([=, this]() {
                DrawRoundRect(barX, barY, barW, barH, barW / 2, sbBg, sbBg);
                DrawRoundRect(barX, grabY, barW, grabH, barW / 2, grabCol, grabCol);
            });
        }

        regionLeft = cs.savedRegionLeft;
        regionRight = cs.savedRegionRight;
        cursorX = cs.savedCursorX;
        cursorY = cs.savedCursorY;
        AdvanceCursor(cs.w, cs.h);
    }

    // --- WIDGETS ---

    Context& Text(std::string_view textUtf8, bool bold = false) {
        return TextColored(style.text, textUtf8, bold);
    }

    Context& TextColored(Color color, std::string_view textUtf8, bool bold = false) {
        std::string disp(StripIdSuffix(textUtf8));
        int offsetY = alignTextToFrame ? S(5) : 0;
        alignTextToFrame = false;
        if (IsDisabled()) color = style.disabledText;
        else color = EnsureContrast(color);
        int h = S(20);
        int w = CalcTextWidth(disp, bold);
        int drawW = std::min(w + S(4), GetAvailWidth());
        int x = cursorX, y = cursorY + offsetY;

        QueueOrDraw([this, x, y, drawW, h, disp = std::move(disp), color, bold]() {
            DrawTextInternal(x, y, drawW, h, disp, color, bold, DT_LEFT);
        });
        lastItemActive = false;
        AdvanceCursor(drawW, h);
        return *this;
    }

    Context& TextWrapped(std::string_view textUtf8, Color color = Color(0, 0, 0, 0), bool bold = false) {
        std::string_view disp = StripIdSuffix(textUtf8);
        Color col = (color.a > 0) ? color : style.text;
        if (IsDisabled()) col = style.disabledText;
        else col = EnsureContrast(col);

        int availW = GetAvailWidth();
        int availLogicalW = (dpiScale > 0.0f) ? static_cast<int>(availW / dpiScale) : availW;
        const auto& lines = WrapTextCached(disp, availLogicalW, bold);

        int lineH = S(20);
        int innerGap = S(2);
        int startX = cursorX;
        int startY = cursorY;

        for (size_t i = 0; i < lines.size(); ++i) {
            int ly = startY + static_cast<int>(i) * (lineH + innerGap);
            std::string lineStr = lines.at(i);
            if (!lineStr.empty()) {
                QueueOrDraw([this, startX, ly, availW, lineH, lineStr = std::move(lineStr), col, bold]() {
                    DrawTextInternal(startX, ly, availW, lineH, lineStr, col, bold, DT_LEFT);
                });
            }
        }

        int totalH = lines.empty()
            ? lineH
            : static_cast<int>(lines.size()) * lineH + static_cast<int>(lines.size() - 1) * innerGap;
        lastItemActive = false;
        AdvanceCursor(availW, totalH);
        return *this;
    }

    Context& Badge(std::string_view textUtf8, Color accentColor = Color(0, 0, 0, 0)) {
        if (accentColor.a == 0) accentColor = style.accent;
        accentColor = EnsureContrast(accentColor);
        std::string disp(StripIdSuffix(textUtf8));
        int padX = S(10);
        int h = S(24);
        int textW = CalcTextWidth(disp, true);
        int w = std::min(textW + padX * 2, GetAvailWidth());
        int x = cursorX, y = cursorY;

        Color bgCol = Color::Lerp(style.panelBg, accentColor, 0.20f);
        Color borderCol = Color::Lerp(style.panelBg, accentColor, 0.68f);

        QueueOrDraw([this, x, y, w, h, padX, bgCol, borderCol, disp = std::move(disp), accentColor]() {
            DrawRoundRect(x, y, w, h, h / 2, bgCol, borderCol);
            DrawTextInternal(x + padX, y, std::max(0, w - padX * 2), h, disp, accentColor, true, DT_CENTER);
        });
        lastItemActive = false;
        AdvanceCursor(w, h);
        return *this;
    }

    Context& KeyValue(std::string_view keyUtf8, std::string_view valUtf8, Color valColor = Color(0, 0, 0, 0)) {
        std::string dispKey(StripIdSuffix(keyUtf8));
        dispKey.append(": ");
        std::string_view dispVal = StripIdSuffix(valUtf8);
        int lineH = S(20);
        int innerGap = S(2);
        int x = cursorX, y = cursorY;
        int availW = GetAvailWidth();
        int keyW = std::min(CalcTextWidth(dispKey, false), availW);
        int valW = std::max(0, availW - keyW);

        Color kCol = IsDisabled() ? style.disabledText : style.textDim;
        Color vCol = IsDisabled() ? style.disabledText : ((valColor.a > 0) ? valColor : style.text);
        if (!IsDisabled()) vCol = EnsureContrast(vCol);

        int valLogicalW = (dpiScale > 0.0f) ? static_cast<int>(valW / dpiScale) : valW;
        if (valLogicalW < 40) valLogicalW = (dpiScale > 0.0f) ? static_cast<int>(availW / dpiScale) : availW;

        std::vector<std::string> valLines = WrapTextCached(dispVal, valLogicalW, true);
        bool putOnNextLine = (valW < S(40)) && !dispVal.empty();
        int totalRows = std::max(1, static_cast<int>(valLines.size()) + (putOnNextLine ? 1 : 0));

        QueueOrDraw([this, x, y, keyW, valW, availW, lineH, innerGap, dispKey = std::move(dispKey), kCol, vCol, putOnNextLine, valLines = std::move(valLines)]() {
            DrawTextInternal(x, y, keyW, lineH, dispKey, kCol, false, DT_LEFT);
            for (size_t i = 0; i < valLines.size(); ++i) {
                int vx = (i == 0 && !putOnNextLine) ? (x + keyW) : x;
                int vw = (i == 0 && !putOnNextLine) ? valW : availW;
                int vy = y + static_cast<int>(i + (putOnNextLine ? 1 : 0)) * (lineH + innerGap);
                if (!valLines.at(i).empty() && vw > 0) {
                    DrawTextInternal(vx, vy, vw, lineH, valLines.at(i), vCol, true, DT_LEFT);
                }
            }
        });

        int totalH = totalRows * lineH + (totalRows - 1) * innerGap;
        lastItemActive = false;
        AdvanceCursor(availW, totalH);
        return *this;
    }

    Context& InputTextReadOnly(std::string_view textUtf8, int customWidth = -1) {
        int availW = GetAvailWidth();
        int w = (customWidth < 0) ? availW : std::min(S(customWidth), availW);
        int h = S(30);
        int x = cursorX, y = cursorY;
        std::string textCopy(textUtf8);

        QueueOrDraw([this, x, y, w, h, textCopy = std::move(textCopy)]() {
            DrawRoundRect(x, y, w, h, S(style.rounding), style.frameBg, style.border);
            DrawTextInternal(x + S(10), y, std::max(0, w - S(20)), h, textCopy,
                             textCopy.empty() ? style.textDim : style.text, false, DT_LEFT | DT_PATH_ELLIPSIS);
        });
        lastItemActive = false;
        AdvanceCursor(w, h);
        return *this;
    }

    bool InputText(std::string_view idStr, std::string& bufferUtf8, std::string_view placeholderUtf8 = "",
                   int customWidth = -1, bool isPassword = false) {
        std::string key = "inp_";
        key.append(idStr);
        int id = HashString(key);
        int availW = GetAvailWidth();
        int w = (customWidth < 0) ? availW : std::min(S(customWidth), availW);
        int h = S(30);
        int x = cursorX, y = cursorY;
        bool disabled = IsDisabled();

        bool hovered = RegisterInteractive(x, y, w, h, disabled);

        if (mouseClicked && !disabled && !modalBlocking && openComboId == 0) {
            if (hovered) {
                focusedInputId = id;
                std::wstring wStr = Utf8ToWide(bufferUtf8);
                textCursorPos = wStr.size();
                cursorBlinkStart = GetTickCount();
            } else if (focusedInputId == id) {
                focusedInputId = 0;
            }
        }

        bool focused = (focusedInputId == id) && !disabled;
        bool changed = false;

        if (focused) {
            inputRenderedThisFrame = true;
            hasActiveAnimations = true;
            std::wstring wStr = Utf8ToWide(bufferUtf8);
            textCursorPos = std::min(textCursorPos, wStr.size());

            bool ctrlDown = (GetKeyState(VK_CONTROL) & 0x8000) != 0;

            for (UINT vk : pendingKeys) {
                cursorBlinkStart = GetTickCount();
                if (vk == VK_LEFT && textCursorPos > 0) {
                    textCursorPos--;
                } else if (vk == VK_RIGHT && textCursorPos < wStr.size()) {
                    textCursorPos++;
                } else if (vk == VK_HOME) {
                    textCursorPos = 0;
                } else if (vk == VK_END) {
                    textCursorPos = wStr.size();
                } else if (vk == VK_DELETE && textCursorPos < wStr.size()) {
                    wStr.erase(textCursorPos, 1);
                    changed = true;
                } else if (vk == VK_ESCAPE || vk == VK_RETURN) {
                    focusedInputId = 0;
                    focused = false;
                } else if (ctrlDown && vk == 'V') {
                    std::wstring clip = GetClipboardTextW();
                    if (!clip.empty()) {
                        clip.erase(std::remove(clip.begin(), clip.end(), L'\r'), clip.end());
                        clip.erase(std::remove(clip.begin(), clip.end(), L'\n'), clip.end());
                        wStr.insert(textCursorPos, clip);
                        textCursorPos += clip.size();
                        changed = true;
                    }
                } else if (ctrlDown && vk == 'C' && !isPassword) {
                    SetClipboardTextW(wStr);
                }
            }
            pendingKeys.clear();

            for (wchar_t ch : pendingChars) {
                cursorBlinkStart = GetTickCount();
                if (ch == L'\b') {
                    if (textCursorPos > 0 && !wStr.empty()) {
                        wStr.erase(textCursorPos - 1, 1);
                        textCursorPos--;
                        changed = true;
                    }
                } else if (ch >= 32) {
                    wStr.insert(textCursorPos, 1, ch);
                    textCursorPos++;
                    changed = true;
                }
            }
            pendingChars.clear();

            if (changed) {
                bufferUtf8 = WideToUtf8(wStr);
            }
        }

        std::string displayStr = bufferUtf8;
        if (isPassword && !bufferUtf8.empty()) {
            std::wstring wStr = Utf8ToWide(bufferUtf8);
            displayStr = std::string(wStr.size(), '*');
        }

        int cursorPixelOffset = 0;
        if (focused) {
            std::wstring wDisp = Utf8ToWide(displayStr);
            size_t safePos = std::min(textCursorPos, wDisp.size());
            std::string beforeCursor = WideToUtf8(wDisp.substr(0, safePos));
            cursorPixelOffset = CalcTextWidth(beforeCursor, false);
        }

        float hoverT = Animate(id * 2, (hovered || focused) ? 1.0f : 0.0f, 16.0f);
        Color bgCol = disabled ? style.disabledBg : Color::Lerp(style.frameBg, style.frameHover, hoverT);
        Color borderCol = focused ? style.borderFocus : style.border;
        std::string placeholderCopy(placeholderUtf8);

        QueueOrDraw([this, x, y, w, h, bgCol, borderCol, focused, disabled, cursorPixelOffset,
                     displayStr = std::move(displayStr), placeholderCopy = std::move(placeholderCopy)]() {
            DrawRoundRect(x, y, w, h, S(style.rounding), bgCol, borderCol);
            int padX = S(10);
            int innerW = std::max(0, w - padX * 2);

            PushClip(x + padX, y + 2, innerW, h - 4);
            int scrollTextX = 0;
            if (focused && cursorPixelOffset > innerW - S(4)) {
                scrollTextX = cursorPixelOffset - (innerW - S(4));
            }

            if (displayStr.empty() && !placeholderCopy.empty()) {
                DrawTextInternal(x + padX, y, innerW, h, placeholderCopy, style.textDim, false, DT_LEFT);
            } else if (!displayStr.empty()) {
                DrawTextInternal(x + padX - scrollTextX, y, innerW + scrollTextX + S(20), h, displayStr,
                                 disabled ? style.disabledText : style.text, false, DT_LEFT);
            }

            if (focused) {
                DWORD elapsed = GetTickCount() - cursorBlinkStart;
                if ((elapsed / 500) % 2 == 0) {
                    int cx = x + padX + cursorPixelOffset - scrollTextX;
                    DrawLine(cx, y + S(6), cx, y + h - S(6), style.text);
                }
            }
            PopClip();
        });

        lastItemActive = focused;
        AdvanceCursor(w, h);
        return changed;
    }

    bool InputTextMultiline(std::string_view idStr, std::string& bufferUtf8, int customWidth = -1,
                            int customHeight = 140, bool readOnly = false) {
        std::string key = "ml_";
        key.append(idStr);
        int id = HashString(key);
        int availW = GetAvailWidth();
        int w = (customWidth < 0) ? availW : std::min(S(customWidth), availW);
        int h = (customHeight <= 0) ? std::max(S(80), clientH - cursorY - S(style.windowPadding)) : S(customHeight);
        int x = cursorX, y = cursorY;
        bool disabled = IsDisabled();

        float& scrollY = childScrollMap.try_emplace(id, 0.0f).first->second;
        bool hovered = RegisterInteractive(x, y, w, h, disabled);
        if (hovered) {
            hoveredChildId = id;
            if (std::abs(pendingWheelDelta) > 0.001f) {
                scrollY -= pendingWheelDelta * S(32);
            }
        }

        if (mouseClicked && !disabled && !readOnly && !modalBlocking && openComboId == 0) {
            if (hovered) {
                focusedInputId = id;
                cursorBlinkStart = GetTickCount();
            } else if (focusedInputId == id) {
                focusedInputId = 0;
            }
        }

        bool focused = (focusedInputId == id) && !disabled && !readOnly;
        bool changed = false;

        if (focused) {
            inputRenderedThisFrame = true;
            hasActiveAnimations = true;
            std::wstring wStr = Utf8ToWide(bufferUtf8);
            bool ctrlDown = (GetKeyState(VK_CONTROL) & 0x8000) != 0;

            for (UINT vk : pendingKeys) {
                cursorBlinkStart = GetTickCount();
                if (vk == VK_ESCAPE) {
                    focusedInputId = 0;
                    focused = false;
                } else if (vk == VK_RETURN) {
                    wStr.push_back(L'\n');
                    changed = true;
                } else if (ctrlDown && vk == 'V') {
                    std::wstring clip = GetClipboardTextW();
                    if (!clip.empty()) {
                        clip.erase(std::remove(clip.begin(), clip.end(), L'\r'), clip.end());
                        wStr += clip;
                        changed = true;
                    }
                } else if (ctrlDown && vk == 'C') {
                    SetClipboardTextW(wStr);
                }
            }
            pendingKeys.clear();

            for (wchar_t ch : pendingChars) {
                cursorBlinkStart = GetTickCount();
                if (ch == L'\b') {
                    if (!wStr.empty()) {
                        wStr.pop_back();
                        changed = true;
                    }
                } else if (ch >= 32) {
                    wStr.push_back(ch);
                    changed = true;
                }
            }
            pendingChars.clear();

            if (changed) {
                bufferUtf8 = WideToUtf8(wStr);
            }
        }

        int pad = S(10);
        int scrollBarSpace = S(10);
        int innerW = std::max(S(24), w - pad * 2 - scrollBarSpace);
        int innerLogicalW = (dpiScale > 0.0f) ? static_cast<int>(innerW / dpiScale) : innerW;
        std::vector<std::string> lines = WrapTextCached(bufferUtf8, innerLogicalW, false);

        int lineH = S(20);
        int totalContentH = static_cast<int>(lines.size()) * lineH + pad * 2;
        int maxScroll = std::max(0, totalContentH - h);
        if (changed) scrollY = static_cast<float>(maxScroll);
        scrollY = std::clamp(scrollY, 0.0f, static_cast<float>(maxScroll));
        float finalScrollY = scrollY;

        float hoverT = Animate(id * 2, (hovered || focused) ? 1.0f : 0.0f, 16.0f);
        Color bgCol = disabled ? style.disabledBg : Color::Lerp(style.frameBg, style.frameHover, hoverT);
        Color borderCol = focused ? style.borderFocus : style.border;

        QueueOrDraw([this, x, y, w, h, bgCol, borderCol, pad, innerW, lineH, finalScrollY,
                     disabled, focused, maxScroll, totalContentH, lines = std::move(lines)]() {
            DrawRoundRect(x, y, w, h, S(style.rounding), bgCol, borderCol);
            PushClip(x + 2, y + 2, std::max(0, w - 4), std::max(0, h - 4));

            int drawY = y + pad - static_cast<int>(std::round(finalScrollY));
            Color txtCol = disabled ? style.disabledText : style.text;

            for (size_t i = 0; i < lines.size(); ++i) {
                int ly = drawY + static_cast<int>(i) * lineH;
                if (ly + lineH >= y && ly <= y + h && !lines.at(i).empty()) {
                    DrawTextInternal(x + pad, ly, innerW, lineH, lines.at(i), txtCol, false, DT_LEFT);
                }
            }

            if (focused) {
                DWORD elapsed = GetTickCount() - cursorBlinkStart;
                if ((elapsed / 500) % 2 == 0) {
                    const std::string& lastLine = lines.empty() ? std::string() : lines.back();
                    int lastLineY = drawY + std::max(0, static_cast<int>(lines.size()) - 1) * lineH;
                    int cx = x + pad + CalcTextWidth(lastLine, false);
                    DrawLine(cx, lastLineY + S(2), cx, lastLineY + lineH - S(2), style.text);
                }
            }

            if (maxScroll > 0 && h > S(20)) {
                int barW = S(5);
                int barX = x + w - barW - S(3);
                int barY = y + S(4);
                int barH = h - S(8);
                float visibleRatio = std::clamp(static_cast<float>(h) / static_cast<float>(totalContentH), 0.12f, 1.0f);
                int grabH = std::max(S(16), static_cast<int>(std::round(barH * visibleRatio)));
                float scrollRatio = finalScrollY / static_cast<float>(maxScroll);
                int grabY = barY + static_cast<int>(std::round((barH - grabH) * scrollRatio));
                DrawRoundRect(barX, barY, barW, barH, barW / 2, style.scrollbarBg, style.scrollbarBg);
                DrawRoundRect(barX, grabY, barW, grabH, barW / 2, style.scrollbarGrab, style.scrollbarGrab);
            }

            PopClip();
        });

        lastItemActive = focused;
        AdvanceCursor(w, h);
        return changed;
    }

    bool Checkbox(std::string_view labelUtf8, bool& value) {
        std::string tag = "chk_";
        tag.append(labelUtf8);
        int id = MakeWidgetId(tag);
        std::string disp(StripIdSuffix(labelUtf8));
        int boxSz = S(18);
        int h = S(24);
        int textW = CalcTextWidth(disp, false);
        int totalW = std::min(boxSz + S(8) + textW + S(4), GetAvailWidth());
        int x = cursorX, y = cursorY;
        bool disabled = IsDisabled();

        bool hovered = RegisterInteractive(x, y, totalW, h, disabled);
        bool clicked = hovered && mouseClicked;
        if (clicked) value = !value;

        float hoverT = Animate(id * 2, hovered ? 1.0f : 0.0f, 15.0f);
        float checkT = Animate(id * 2 + 1, value ? 1.0f : 0.0f, 18.0f);

        Color bgCol = disabled ? style.disabledBg : Color::Lerp(style.frameBg, style.frameHover, hoverT);
        Color txtCol = disabled ? style.disabledText : style.text;
        Color baseChk = disabled ? style.disabledText : style.checkMark;
        Color chkCol = Color::Lerp(bgCol, baseChk, checkT);

        QueueOrDraw([this, x, y, h, boxSz, totalW, bgCol, checkT, chkCol, txtCol, disp = std::move(disp)]() {
            int boxY = y + (h - boxSz) / 2;
            DrawRoundRect(x, boxY, boxSz, boxSz, S(4), bgCol, style.border);
            if (checkT > 0.02f) {
                DrawCheckmarkCached(x, boxY, boxSz, bgCol, chkCol);
            }
            DrawTextInternal(x + boxSz + S(8), y, std::max(0, totalW - boxSz - S(8)), h, disp, txtCol, false, DT_LEFT);
        });

        lastItemActive = hovered && mouseDown;
        AdvanceCursor(totalW, h);
        return clicked;
    }

    bool ToggleSwitch(std::string_view labelUtf8, bool& value) {
        std::string tag = "tgl_";
        tag.append(labelUtf8);
        int id = MakeWidgetId(tag);
        std::string disp(StripIdSuffix(labelUtf8));
        int swW = S(38);
        int swH = S(20);
        int h = S(24);
        int textW = disp.empty() ? 0 : (CalcTextWidth(disp, false) + S(8));
        int totalW = std::min(swW + textW + S(4), GetAvailWidth());
        int x = cursorX, y = cursorY;
        bool disabled = IsDisabled();

        bool hovered = RegisterInteractive(x, y, totalW, h, disabled);
        bool clicked = hovered && mouseClicked;
        if (clicked) value = !value;

        float hoverT = Animate(id * 2, hovered ? 1.0f : 0.0f, 15.0f);
        float switchT = Animate(id * 2 + 1, value ? 1.0f : 0.0f, 18.0f);

        Color offBg = Color::Lerp(style.frameBg, style.frameHover, hoverT);
        Color onBg  = Color::Lerp(style.toggleActive, style.toggleHover, hoverT);
        Color trackCol = disabled ? style.disabledBg : Color::Lerp(offBg, onBg, switchT);
        Color knobOnCol = (currentTheme == Theme::LightGlass) ? Color(255, 255, 255, 255) : style.text;
        Color knobCol   = disabled ? style.disabledText : Color::Lerp(style.textDim, knobOnCol, switchT);
        Color txtCol   = disabled ? style.disabledText : style.text;

        QueueOrDraw([this, x, y, h, swW, swH, totalW, disabled, switchT, trackCol, knobCol, txtCol, disp = std::move(disp)]() {
            int swY = y + (h - swH) / 2;
            DrawRoundRect(x, swY, swW, swH, swH / 2, trackCol, disabled ? style.border : trackCol);

            int pad = S(3);
            int knobSz = swH - pad * 2;
            int maxTravel = swW - knobSz - pad * 2;
            int knobX = x + pad + static_cast<int>(std::round(maxTravel * switchT));
            int knobY = swY + pad;
            DrawRoundRect(knobX, knobY, knobSz, knobSz, knobSz / 2, knobCol, knobCol);

            if (!disp.empty() && totalW > swW + S(8)) {
                DrawTextInternal(x + swW + S(8), y, totalW - swW - S(8), h, disp, txtCol, false, DT_LEFT);
            }
        });

        lastItemActive = hovered && mouseDown;
        AdvanceCursor(totalW, h);
        return clicked;
    }

    bool Button(std::string_view labelUtf8, int customW = 0, int customH = 0,
                Color customBg = Color(0, 0, 0, 0), Color customHover = Color(0, 0, 0, 0)) {
        std::string tag = "btn_";
        tag.append(labelUtf8);
        int id = MakeWidgetId(tag);
        std::string disp(StripIdSuffix(labelUtf8));
        int availW = GetAvailWidth();
        int w = (customW > 0) ? std::min(S(customW), availW)
                              : std::min(CalcTextWidth(disp, true) + S(style.framePaddingX * 2), availW);
        if (customW == -1) w = availW;
        int h = (customH > 0) ? S(customH) : S(30);
        int x = cursorX, y = cursorY;
        bool disabled = IsDisabled();

        bool hovered = RegisterInteractive(x, y, w, h, disabled);
        bool pressed = hovered && mouseDown;
        bool clicked = hovered && mouseClicked;

        float hoverT = Animate(id * 2, (hovered || pressed) ? 1.0f : 0.0f, 15.0f);
        float pressT = Animate(id * 2 + 1, pressed ? 1.0f : 0.0f, 22.0f);

        Color cNormal = (customBg.a > 0) ? customBg : style.button;
        Color cHover  = (customHover.a > 0) ? customHover : style.buttonHover;
        Color activeCol = Color::Lerp(Color::Lerp(cNormal, cHover, hoverT), style.buttonActive, pressT);
        Color bgCol   = disabled ? style.disabledBg : activeCol;

        float luma = 0.299f * bgCol.r + 0.587f * bgCol.g + 0.114f * bgCol.b;
        Color autoTxt = (luma < 145.0f) ? Color(246, 243, 244, 255) : Color(26, 32, 44, 255);
        Color txtCol  = disabled ? style.disabledText : autoTxt;

        QueueOrDraw([this, x, y, w, h, disabled, customBg, hoverT, bgCol, txtCol, disp = std::move(disp)]() {
            if (!disabled && customBg.a == 0) {
                Color endCol = Color::Lerp(style.buttonGradEnd, style.buttonHover, hoverT);
                DrawMeshRect(x, y, w, h, S(style.rounding), bgCol, endCol, bgCol);
            } else {
                DrawRoundRect(x, y, w, h, S(style.rounding), bgCol, disabled ? style.border : bgCol);
            }
            int pad = S(4);
            PushClip(x + pad, y, std::max(0, w - pad * 2), h);
            DrawTextInternal(x + pad, y, std::max(0, w - pad * 2), h, disp, txtCol, true, DT_CENTER);
            PopClip();
        });

        lastItemActive = pressed;
        AdvanceCursor(w, h);
        return clicked;
    }

    bool ToggleButton(std::string_view labelUtf8, bool active, int customW = 0, int customH = 0) {
        if (active) {
            return Button(labelUtf8, customW, customH, style.toggleActive, style.toggleHover);
        }
        return Button(labelUtf8, customW, customH);
    }

    bool IconButton(int customW, int customH, std::function<void(int x, int y, int w, int h)> onDrawIcon,
                    Color customBg = Color(0, 0, 0, 0), Color customHover = Color(0, 0, 0, 0)) {
        int id = MakeWidgetId("iconbtn");
        int w = S(customW);
        int h = S(customH);
        int x = cursorX, y = cursorY;
        bool disabled = IsDisabled();

        bool hovered = RegisterInteractive(x, y, w, h, disabled);
        bool pressed = hovered && mouseDown;
        bool clicked = hovered && mouseClicked;

        float hoverT = Animate(id * 2, (hovered || pressed) ? 1.0f : 0.0f, 15.0f);
        float pressT = Animate(id * 2 + 1, pressed ? 1.0f : 0.0f, 22.0f);

        Color cNormal = (customBg.a > 0) ? customBg : style.button;
        Color cHover  = (customHover.a > 0) ? customHover : style.buttonHover;
        Color activeCol = Color::Lerp(Color::Lerp(cNormal, cHover, hoverT), style.buttonActive, pressT);
        Color bgCol   = disabled ? style.disabledBg : activeCol;

        QueueOrDraw([this, x, y, w, h, disabled, customBg, hoverT, bgCol, onDrawIcon = std::move(onDrawIcon)]() {
            if (!disabled) {
                Color endCol = (customBg.a == 0)
                    ? Color::Lerp(style.buttonGradEnd, style.buttonHover, hoverT)
                    : Color::Lerp(bgCol, Color(0, 0, 0, bgCol.a), 0.25f);
                DrawMeshRect(x, y, w, h, S(style.rounding), bgCol, endCol, bgCol);
            } else {
                DrawRoundRect(x, y, w, h, S(style.rounding), bgCol, style.border);
            }
            if (onDrawIcon) onDrawIcon(x, y, w, h);
        });

        lastItemActive = pressed;
        AdvanceCursor(w, h);
        return clicked;
    }

    int ButtonRow(const std::vector<std::string>& labels, int customHeight = 30) {
        if (labels.empty()) return -1;
        int count = static_cast<int>(labels.size());
        int totalW = GetAvailWidth();
        int spacing = S(style.itemSpacingX);
        int btnW = std::max(S(28), (totalW - spacing * (count - 1)) / count);
        int startX = cursorX;
        int startY = cursorY;
        int clickedIndex = -1;

        for (int i = 0; i < count; ++i) {
            cursorX = startX + i * (btnW + spacing);
            cursorY = startY;
            int curW = (i == count - 1) ? std::max(btnW, (startX + totalW) - cursorX) : btnW;
            int logicalW = (dpiScale > 0.0f) ? static_cast<int>(std::round(curW / dpiScale)) : curW;
            if (Button(labels.at(static_cast<size_t>(i)), logicalW, customHeight)) {
                clickedIndex = i;
            }
        }
        return clickedIndex;
    }

    bool TabBar(int& currentTab, const std::vector<std::string>& labels, int customHeight = 32) {
        if (labels.empty()) return false;
        int count = static_cast<int>(labels.size());
        int totalW = GetAvailWidth();
        int h = S(customHeight);
        int x = cursorX, y = cursorY;
        int spacing = S(4);
        int tabW = std::max(S(30), (totalW - spacing * (count - 1)) / count);
        bool disabled = IsDisabled();
        bool changed = false;

        for (int i = 0; i < count; ++i) {
            int id = MakeWidgetId("tab_" + std::to_string(i));
            std::string disp(StripIdSuffix(labels.at(static_cast<size_t>(i))));
            int tx = x + i * (tabW + spacing);
            int curW = (i == count - 1) ? std::max(tabW, (x + totalW) - tx) : tabW;
            bool isSelected = (currentTab == i);

            bool hovered = RegisterInteractive(tx, y, curW, h, disabled);
            if (hovered && mouseClicked && currentTab != i) {
                currentTab = i;
                changed = true;
            }

            float hoverT = Animate(id * 2, hovered ? 1.0f : 0.0f, 16.0f);
            float activeT = Animate(id * 2 + 1, isSelected ? 1.0f : 0.0f, 18.0f);

            Color baseBg = Color::Lerp(style.frameBg, style.frameHover, hoverT);
            Color activeBg = Color::Lerp(style.toggleActive, style.toggleHover, hoverT);
            Color bgCol = disabled ? style.disabledBg : Color::Lerp(baseBg, activeBg, activeT);
            Color selectedTxt = (currentTheme == Theme::LightGlass) ? Color(255, 255, 255, 255) : style.text;
            Color txtCol = disabled ? style.disabledText : (isSelected ? selectedTxt : Color::Lerp(style.textDim, style.text, hoverT));

            QueueOrDraw([this, tx, y, curW, h, disabled, isSelected, bgCol, txtCol, disp = std::move(disp)]() {
                if (!disabled && isSelected) {
                    DrawMeshRect(tx, y, curW, h, S(style.rounding), bgCol, style.buttonGradEnd, style.borderFocus);
                } else {
                    DrawRoundRect(tx, y, curW, h, S(style.rounding), bgCol, style.border);
                }
                int pad = S(4);
                PushClip(tx + pad, y, std::max(0, curW - pad * 2), h);
                DrawTextInternal(tx + pad, y, std::max(0, curW - pad * 2), h, disp, txtCol, isSelected, DT_CENTER);
                PopClip();
            });
        }

        lastItemActive = false;
        AdvanceCursor(totalW, h);
        return changed;
    }

    bool SegmentedControl(int& currentIndex, const std::vector<std::string>& options, int customWidth = -1, int customHeight = 30) {
        if (options.empty()) return false;
        int count = static_cast<int>(options.size());
        int availW = GetAvailWidth();
        int totalW = (customWidth < 0) ? availW : std::min(S(customWidth), availW);
        int h = S(customHeight);
        int x = cursorX, y = cursorY;
        int segW = std::max(S(24), totalW / count);
        bool disabled = IsDisabled();
        bool changed = false;

        QueueOrDraw([=, this]() {
            DrawRoundRect(x, y, totalW, h, S(style.rounding), style.frameBg, style.border);
        });

        for (int i = 0; i < count; ++i) {
            int id = MakeWidgetId("seg_" + std::to_string(i));
            std::string disp(StripIdSuffix(options.at(static_cast<size_t>(i))));
            int sx = x + i * segW;
            int curW = (i == count - 1) ? std::max(segW, (x + totalW) - sx) : segW;
            bool isSelected = (currentIndex == i);

            bool hovered = RegisterInteractive(sx, y, curW, h, disabled);
            if (hovered && mouseClicked && currentIndex != i) {
                currentIndex = i;
                changed = true;
            }

            float hoverT = Animate(id * 2, hovered ? 1.0f : 0.0f, 16.0f);
            float activeT = Animate(id * 2 + 1, isSelected ? 1.0f : 0.0f, 18.0f);

            Color activeBg = Color::Lerp(style.toggleActive, style.toggleHover, hoverT);
            Color hoverBg  = Color(style.frameHover.r, style.frameHover.g, style.frameHover.b, static_cast<uint8_t>(hoverT * 180));
            Color segCol   = disabled ? style.disabledBg : Color::Lerp(hoverBg, activeBg, activeT);
            Color selectedTxt = (currentTheme == Theme::LightGlass) ? Color(255, 255, 255, 255) : style.text;
            Color txtCol = disabled ? style.disabledText : (isSelected ? selectedTxt : Color::Lerp(style.textDim, style.text, hoverT));

            QueueOrDraw([this, sx, y, curW, h, disabled, isSelected, activeT, hoverT, segCol, txtCol, disp = std::move(disp)]() {
                if (activeT > 0.02f || hoverT > 0.02f) {
                    int pad = S(3);
                    int rx = sx + pad, ry = y + pad;
                    int rw = std::max(0, curW - pad * 2), rh = std::max(0, h - pad * 2);
                    int rr = std::max(2, S(style.rounding) - 2);
                    if (!disabled && isSelected) {
                        DrawMeshRect(rx, ry, rw, rh, rr, segCol, style.buttonGradEnd, Color(0, 0, 0, 0));
                    } else {
                        DrawRoundRect(rx, ry, rw, rh, rr, segCol, segCol);
                    }
                }
                int pad = S(4);
                PushClip(sx + pad, y, std::max(0, curW - pad * 2), h);
                DrawTextInternal(sx + pad, y, std::max(0, curW - pad * 2), h, disp, txtCol, isSelected, DT_CENTER);
                PopClip();
            });
        }

        lastItemActive = false;
        AdvanceCursor(totalW, h);
        return changed;
    }

    bool SelectableRow(std::string_view titleUtf8, std::string_view subtitleUtf8 = "", bool selected = false, int customHeight = 38) {
        std::string tag = "row_";
        tag.append(titleUtf8);
        int id = MakeWidgetId(tag);
        std::string dispTitle(StripIdSuffix(titleUtf8));
        std::string dispSub(StripIdSuffix(subtitleUtf8));
        int w = GetAvailWidth();
        int h = S(customHeight);
        int x = cursorX, y = cursorY;
        bool disabled = IsDisabled();

        bool hovered = RegisterInteractive(x, y, w, h, disabled);
        bool clicked = hovered && mouseClicked;

        float hoverT = Animate(id * 2, hovered ? 1.0f : 0.0f, 16.0f);
        float selT   = Animate(id * 2 + 1, selected ? 1.0f : 0.0f, 18.0f);

        Color baseCol = Color::Lerp(style.panelBg, style.frameHover, hoverT);
        Color selCol  = Color::Lerp(style.toggleActive, style.toggleHover, hoverT);
        Color bgCol   = disabled ? style.disabledBg : Color::Lerp(baseCol, selCol, selT * 0.45f);
        Color bdrCol  = selected ? style.borderFocus : style.border;

        QueueOrDraw([this, x, y, w, h, bgCol, bdrCol, disabled, dispTitle = std::move(dispTitle), dispSub = std::move(dispSub)]() {
            DrawRoundRect(x, y, w, h, S(style.rounding), bgCol, bdrCol);
            int padX = S(12);
            int subW = dispSub.empty() ? 0 : (CalcTextWidth(dispSub, false) + S(12));
            int titleW = std::max(0, w - padX * 2 - subW);
            DrawTextInternal(x + padX, y, titleW, h, dispTitle, disabled ? style.disabledText : style.text, true, DT_LEFT);
            if (subW > 0) {
                DrawTextInternal(x + w - padX - subW, y, subW, h, dispSub, style.textDim, false, DT_RIGHT);
            }
        });

        lastItemActive = hovered && mouseDown;
        AdvanceCursor(w, h);
        return clicked;
    }

    bool Combo(std::string_view idStr, int& currentIndex, const std::vector<std::string>& items, int customWidth = -1) {
        std::string key = "cmb_";
        key.append(idStr);
        int id = HashString(key);
        int availW = GetAvailWidth();
        int w = (customWidth < 0) ? availW : std::min(S(customWidth), availW);
        int h = S(30);
        int x = cursorX, y = cursorY;
        bool disabled = IsDisabled();

        bool isOpen = (openComboId == id);
        bool canInteract = !disabled && !modalBlocking && (openComboId == 0 || isOpen);

        if (canInteract && IsInsideActiveClip(x, y, w, h)) {
            interactiveRects.push_back({ x, y, x + w, y + h });
        }

        bool hovered = canInteract && IsMouseInRect(x, y, w, h) && IsInsideActiveClip(x, y, w, h);
        if (hovered && mouseClicked) {
            openComboId = isOpen ? 0 : id;
            isOpen = (openComboId == id);
            mouseClicked = false;
        }

        float hoverT = Animate(id * 2, (hovered || isOpen) ? 1.0f : 0.0f, 16.0f);
        Color bgCol = disabled ? style.disabledBg : Color::Lerp(style.frameBg, style.frameHover, hoverT);
        Color borderCol = isOpen ? style.borderFocus : style.border;

        std::string preview = (!items.empty() && currentIndex >= 0 && currentIndex < static_cast<int>(items.size()))
                              ? std::string(StripIdSuffix(items.at(static_cast<size_t>(currentIndex))))
                              : "Select";

        QueueOrDraw([this, x, y, w, h, bgCol, borderCol, isOpen, disabled, preview = std::move(preview)]() {
            DrawRoundRect(x, y, w, h, S(style.rounding), bgCol, borderCol);
            int arrowW = S(24);
            int textW = std::max(0, w - arrowW - S(10));
            PushClip(x + S(10), y, textW, h);
            DrawTextInternal(x + S(10), y, textW, h, preview,
                             disabled ? style.disabledText : style.text, false, DT_LEFT);
            PopClip();
            DrawComboArrow(x + w - arrowW, y, arrowW, h, isOpen,
                           disabled ? style.disabledText : style.textDim);
        });

        bool selectionChanged = false;
        if (isOpen && !items.empty()) {
            int itemH = S(28);
            int dropH = static_cast<int>(items.size()) * itemH + S(6);
            int dropY = y + h + S(3);
            if (dropY + dropH > clientH - S(4) && y - dropH - S(3) >= S(4)) {
                dropY = y - dropH - S(3);
            }

            interactiveRects.push_back({ x, dropY, x + w, dropY + dropH });

            int hoveredOption = -1;
            for (int i = 0; i < static_cast<int>(items.size()); ++i) {
                int optY = dropY + S(3) + i * itemH;
                if (IsMouseInRect(x + S(3), optY, w - S(6), itemH)) {
                    hoveredOption = i;
                    if (mouseClicked) {
                        if (currentIndex != i) {
                            currentIndex = i;
                            selectionChanged = true;
                        }
                        openComboId = 0;
                        mouseClicked = false;
                    }
                }
            }

            if (mouseClicked && !IsMouseInRect(x, dropY, w, dropH) && !hovered) {
                openComboId = 0;
            }

            std::vector<std::string> itemsCopy = items;
            int selectedIdx = currentIndex;
            comboOverlayDraws.push_back([this, x, dropY, w, dropH, itemH, hoveredOption, selectedIdx, itemsCopy = std::move(itemsCopy)]() {
                DrawRoundRect(x + S(2), dropY + S(3), w, dropH, S(style.rounding), Color(10, 10, 14, 210), Color(10, 10, 14, 210));
                DrawRoundRect(x, dropY, w, dropH, S(style.rounding), style.popupBg, style.borderFocus);
                for (int i = 0; i < static_cast<int>(itemsCopy.size()); ++i) {
                    int optY = dropY + S(3) + i * itemH;
                    if (i == hoveredOption) {
                        DrawRoundRect(x + S(3), optY, w - S(6), itemH, S(4), style.buttonHover, style.buttonHover);
                    } else if (i == selectedIdx) {
                        DrawRoundRect(x + S(3), optY, w - S(6), itemH, S(4), style.frameHover, style.frameHover);
                    }
                    std::string optLabel(StripIdSuffix(itemsCopy.at(static_cast<size_t>(i))));
                    DrawTextInternal(x + S(10), optY, std::max(0, w - S(20)), itemH, optLabel, style.text, i == selectedIdx, DT_LEFT);
                }
            });
        }

        lastItemActive = isOpen;
        AdvanceCursor(w, h);
        return selectionChanged;
    }

    bool SliderFloat(float& value, float minVal, float maxVal, int customWidth = -1, int customHeight = 24,
                     std::string_view overlayUtf8 = "", bool* outIsDragging = nullptr) {
        int id = MakeWidgetId("sldf");
        int availW = GetAvailWidth();
        int w = (customWidth < 0) ? availW : std::min(S(customWidth), availW);
        int h = S(customHeight);
        int x = cursorX, y = cursorY;
        bool disabled = IsDisabled();

        bool hovered = RegisterInteractive(x, y, w, h, disabled);
        if (hovered && mouseClicked) {
            activeDragId = id;
        }
        if (!mouseDown && activeDragId == id) {
            activeDragId = 0;
        }

        bool dragging = (activeDragId == id);
        if (outIsDragging) *outIsDragging = dragging;

        bool changed = false;
        if (dragging && w > 0 && maxVal > minVal) {
            float t = std::clamp(static_cast<float>(mousePos.x - x) / static_cast<float>(w), 0.0f, 1.0f);
            float newVal = minVal + t * (maxVal - minVal);
            if (std::abs(newVal - value) > 0.0001f) {
                value = newVal;
                changed = true;
            }
        }

        float norm = (maxVal > minVal) ? std::clamp((value - minVal) / (maxVal - minVal), 0.0f, 1.0f) : 0.0f;
        float hoverT = Animate(id * 2, (hovered || dragging) ? 1.0f : 0.0f, 16.0f);

        Color trackCol = disabled ? style.disabledBg : Color::Lerp(style.frameBg, style.frameHover, hoverT);
        Color fillCol  = disabled ? style.disabledText : style.sliderGrab;
        Color knobCol  = disabled ? style.disabledText : Color::Lerp(fillCol, style.text, 0.55f);
        Color overlayCol = (currentTheme == Theme::LightGlass && norm > 0.45f)
                         ? Color(248, 250, 253, 255)
                         : style.text;
        std::string overlayCopy(overlayUtf8);

        QueueOrDraw([this, x, y, w, h, norm, trackCol, fillCol, knobCol, overlayCol, overlayCopy = std::move(overlayCopy)]() {
            int trackH = std::max(S(14), h);
            int trackY = y + (h - trackH) / 2;
            int radius = trackH / 2;
            DrawRoundRect(x, trackY, w, trackH, radius, trackCol, style.border);

            int pad = S(3);
            int grabSz = std::max(S(8), trackH - pad * 2);
            int rawFillW = static_cast<int>(std::round(w * norm));
            int grabX = std::clamp(x + rawFillW - grabSz / 2, x + pad, x + std::max(pad, w - grabSz - pad));
            int grabY = trackY + (trackH - grabSz) / 2;

            int fillW = (norm <= 0.001f) ? 0 : std::min(w, (grabX - x) + grabSz + pad);
            if (fillW > 0) {
                DrawRoundRect(x, trackY, fillW, trackH, radius, fillCol, fillCol);
            }

            DrawRoundRect(grabX, grabY, grabSz, grabSz, grabSz / 2, knobCol, fillCol);

            if (!overlayCopy.empty()) {
                DrawTextInternal(x, y, w, h, overlayCopy, overlayCol, true, DT_CENTER);
            }
        });

        lastItemActive = dragging;
        AdvanceCursor(w, h);
        return changed;
    }

    bool SliderInt(int& value, int minVal, int maxVal, int customWidth = -1, int customHeight = 24,
                   std::string_view suffixUtf8 = "") {
        float fVal = static_cast<float>(value);
        std::string overlay = std::to_string(value);
        overlay.append(suffixUtf8);
        bool changed = SliderFloat(fVal, static_cast<float>(minVal), static_cast<float>(maxVal),
                                   customWidth, customHeight, overlay, nullptr);
        int rounded = static_cast<int>(std::round(fVal));
        if (rounded != value) {
            value = std::clamp(rounded, minVal, maxVal);
            return true;
        }
        return changed;
    }

    Context& ProgressBar(float fraction, int customWidth = -1, int customHeight = 16,
                         Color fillCol = Color(0, 0, 0, 0), std::string_view overlayUtf8 = "") {
        fraction = std::clamp(fraction, 0.0f, 1.0f);
        int availW = GetAvailWidth();
        int w = (customWidth < 0) ? availW : std::min(S(customWidth), availW);
        int h = S(customHeight);
        int x = cursorX, y = cursorY;
        Color barCol = (fillCol.a > 0) ? fillCol : style.button;
        Color overlayCol = (currentTheme == Theme::LightGlass && fraction > 0.45f)
                         ? Color(248, 250, 253, 255)
                         : style.text;
        std::string overlayCopy(overlayUtf8);

        QueueOrDraw([this, x, y, w, h, fraction, barCol, overlayCol, overlayCopy = std::move(overlayCopy)]() {
            DrawRoundRect(x, y, w, h, S(4), style.frameBg, style.border);
            int fillW = static_cast<int>(std::round((w - 2) * fraction));
            if (fillW > 0) {
                DrawRoundRect(x + 1, y + 1, fillW, h - 2, S(4), barCol, barCol);
            }
            if (!overlayCopy.empty()) {
                DrawTextInternal(x, y, w, h, overlayCopy, overlayCol, true, DT_CENTER);
            }
        });

        lastItemActive = false;
        AdvanceCursor(w, h);
        return *this;
    }

    Context& Spinner(int diameter = 20, Color color = Color(0, 0, 0, 0)) {
        hasActiveAnimations = true;
        int sz = S(diameter);
        int x = cursorX, y = cursorY;
        Color col = (color.a > 0) ? color : style.accent;
        float angle = (GetTickCount() % 1000) * 0.0062831853f;

        QueueOrDraw([=, this]() {
            float cx = x + sz * 0.5f;
            float cy = y + sz * 0.5f;
            float r = sz * 0.38f;
            const int dots = 8;
            for (int i = 0; i < dots; ++i) {
                float a = angle - i * 0.65f;
                float alphaRatio = 1.0f - (static_cast<float>(i) / static_cast<float>(dots));
                Color dotCol(col.r, col.g, col.b, static_cast<uint8_t>(col.a * alphaRatio));
                int dotR = std::max(2, sz / 9);
                int dx = static_cast<int>(std::round(cx + std::cos(a) * r)) - dotR;
                int dy = static_cast<int>(std::round(cy + std::sin(a) * r)) - dotR;
                DrawRoundRect(dx, dy, dotR * 2, dotR * 2, dotR, dotCol, dotCol);
            }
        });

        lastItemActive = false;
        AdvanceCursor(sz, sz);
        return *this;
    }

    void Toast(std::string_view textUtf8, Color accentColor = Color(0, 0, 0, 0), DWORD durationMs = 2500) {
        if (textUtf8.empty()) return;
        toastText = std::string(textUtf8);
        toastColor = (accentColor.a > 0) ? accentColor : style.accent;
        toastStartTime = GetTickCount();
        toastDurationMs = durationMs;
        hasActiveAnimations = true;
        RequestRedraw(true);
    }

    [[nodiscard]] bool IsLastItemHovered() const noexcept {
        return !modalBlocking && openComboId == 0 &&
               IsMouseInRect(lastItemLeft, lastItemTop, lastItemRight - lastItemLeft, lastItemBottom - lastItemTop);
    }

    [[nodiscard]] float GetLastItemHoverRatioX() const noexcept {
        int w = lastItemRight - lastItemLeft;
        if (w <= 0) return 0.0f;
        return std::clamp(static_cast<float>(mousePos.x - lastItemLeft) / static_cast<float>(w), 0.0f, 1.0f);
    }

    Context& SetTooltip(std::string_view textUtf8) {
        if (textUtf8.empty() || !IsLastItemHovered()) return *this;
        pendingTooltipText = std::string(textUtf8);
        pendingTooltipPos = { mousePos.x + S(12), mousePos.y - S(26) };
        return *this;
    }

    Context& Tooltip(std::string_view textUtf8) {
        return SetTooltip(textUtf8);
    }

    void OpenPopup(std::string_view id) {
        activePopupId = std::string(id);
        lastHoveredIndex = -1;
        openComboId = 0;
        focusedInputId = 0;
        RequestRedraw(true);
    }

    void CloseCurrentPopup() {
        activePopupId.clear();
        lastHoveredIndex = -1;
        focusedInputId = 0;
        RequestRedraw(true);
    }

    bool BeginPopupModal(std::string_view id, int customW = 420, int customH = 125) {
        if (activePopupId != id) return false;

        savedModalState = { regionLeft, regionRight, cursorX, cursorY, modalBlocking };

        int modalW = std::min(clientW - S(30), S(customW));
        int modalH = std::min(clientH - S(30), S(customH));
        int mx = (clientW - modalW) / 2;
        int my = (clientH - modalH) / 2;

        interactiveRects.clear();
        modalBlocking = false;
        inModalRender = true;

        modalDraws.clear();
        modalDraws.push_back([=, this]() {
            DrawDimOverlay(style.modalDimBg);
            DrawRoundRect(mx + S(3), my + S(4), modalW, modalH, S(style.rounding), Color(10, 10, 14, 220), Color(10, 10, 14, 220));
            DrawRoundRect(mx, my, modalW, modalH, S(style.rounding), style.popupBg, style.checkMark);
        });

        regionLeft = mx + S(16);
        regionRight = mx + modalW - S(16);
        cursorX = regionLeft;
        cursorY = my + S(16);
        return true;
    }

    void EndPopupModal() {
        if (!inModalRender) return;
        inModalRender = false;
        regionLeft = savedModalState.regionLeft;
        regionRight = savedModalState.regionRight;
        cursorX = savedModalState.cursorX;
        cursorY = savedModalState.cursorY;
        modalBlocking = savedModalState.modalBlocking;
    }

    int pendingAutoResizeH = 0;

    void AutoResizeWindowHeight(int minHeightLogical = 150) {
        if (!hwnd) return;
        int desiredClientH = cursorY + S(style.windowPadding);
        int minClientH = S(minHeightLogical);
        if (desiredClientH < minClientH) desiredClientH = minClientH;

        RECT rcClient{}, rcWin{};
        GetClientRect(hwnd, &rcClient);
        GetWindowRect(hwnd, &rcWin);
        int curClientH = rcClient.bottom - rcClient.top;

        if (std::abs(curClientH - desiredClientH) > 2) {
            int nonClientH = (rcWin.bottom - rcWin.top) - curClientH;
            pendingAutoResizeH = desiredClientH + nonClientH;
        }
    }

    [[nodiscard]] static std::wstring Utf8ToWide(std::string_view utf8) {
        if (utf8.empty()) return L"";
        int len = MultiByteToWideChar(CP_UTF8, 0, utf8.data(), static_cast<int>(utf8.size()), nullptr, 0);
        if (len <= 0) return L"";
        std::wstring wide(static_cast<size_t>(len), L'\0');
        MultiByteToWideChar(CP_UTF8, 0, utf8.data(), static_cast<int>(utf8.size()), wide.data(), len);
        return wide;
    }

    [[nodiscard]] static std::string WideToUtf8(std::wstring_view wide) {
        if (wide.empty()) return "";
        int len = WideCharToMultiByte(CP_UTF8, 0, wide.data(), static_cast<int>(wide.size()), nullptr, 0, nullptr, nullptr);
        if (len <= 0) return "";
        std::string utf8(static_cast<size_t>(len), '\0');
        WideCharToMultiByte(CP_UTF8, 0, wide.data(), static_cast<int>(wide.size()), utf8.data(), len, nullptr, nullptr);
        return utf8;
    }

private:
    std::wstring themeRegSubKey;

    // --- ESTADO DOS BACKENDS (D2D DINÂMICO + FALLBACK GDI) ---
    HMODULE hModD2D1 = nullptr;
    HMODULE hModDWrite = nullptr;
    bool activeD2D = false;
    bool pendingBackendSwitch = false;
    bool pendingWantD2D = true;

    // Recursos Direct2D / DirectWrite
    Microsoft::WRL::ComPtr<ID2D1Factory1> d2dFactory;
    Microsoft::WRL::ComPtr<ID2D1Device> d2dDevice;
    Microsoft::WRL::ComPtr<ID2D1DeviceContext> d2dContext;
    Microsoft::WRL::ComPtr<ID2D1Bitmap1> d2dTargetBitmap;
    Microsoft::WRL::ComPtr<ID2D1HwndRenderTarget> d2dHwndTarget;
    Microsoft::WRL::ComPtr<ID2D1SolidColorBrush> d2dBrush;
    Microsoft::WRL::ComPtr<ID2D1BitmapRenderTarget> d2dBgTarget;
    Microsoft::WRL::ComPtr<ID2D1Bitmap> d2dBgBitmap;
    int d2dBgW = 0, d2dBgH = 0;
    DWORD lastD2dBgTime = 0;
    DWORD d2dBackdropStartMs = 0;
    Theme lastD2dBgTheme = Theme::SilverFang;
    Microsoft::WRL::ComPtr<IDWriteFactory> dwriteFactory;
    Microsoft::WRL::ComPtr<IDWriteTextFormat> dwriteRegular;
    Microsoft::WRL::ComPtr<IDWriteTextFormat> dwriteBold;
    IDXGISwapChain1* externalSwapChain = nullptr;

    struct TextLayoutKey {
        std::string text;
        int w;
        int h;
        bool bold;
        UINT align;
        bool operator==(const TextLayoutKey& o) const noexcept {
            return w == o.w && h == o.h && bold == o.bold && align == o.align && text == o.text;
        }
    };
    struct TextLayoutKeyHash {
        size_t operator()(const TextLayoutKey& k) const noexcept {
            size_t h = std::hash<std::string>{}(k.text);
            h ^= (static_cast<size_t>(k.w) << 16) ^ static_cast<size_t>(k.h) ^
                 (static_cast<size_t>(k.bold) << 1) ^ (static_cast<size_t>(k.align) << 2);
            return h;
        }
    };
    std::unordered_map<TextLayoutKey, Microsoft::WRL::ComPtr<IDWriteTextLayout>, TextLayoutKeyHash> textLayoutCache;

    // Recursos GDI
    HDC hdc = nullptr;
    HDC backDC = nullptr;
    HBITMAP backBM = nullptr;
    HGDIOBJ oldBackBM = nullptr;
    int backW = 0, backH = 0;

    HDC bgDC = nullptr;
    HBITMAP bgBM = nullptr;
    HGDIOBJ oldBgBM = nullptr;
    int bgW = 0, bgH = 0;
    DWORD lastBgDrawTime = 0;
    DWORD gdiBackdropStartMs = 0;
    Theme lastBgTheme = Theme::SilverFang;

    HDC checkDC = nullptr;
    HBITMAP checkBM = nullptr;
    HGDIOBJ oldCheckBM = nullptr;
    int cachedCheckBigSz = 0;
    HDC pixelDC = nullptr;
    HBITMAP pixelBM = nullptr;
    HGDIOBJ oldPixelBM = nullptr;

    HFONT fontRegular = nullptr, fontBold = nullptr;
    std::unordered_map<uint32_t, HBRUSH> brushCache;
    std::unordered_map<uint64_t, HPEN> penCache;

    // Estado Compartilhado da UI
    std::unordered_map<std::string, int> textWidthCacheRegular;
    std::unordered_map<std::string, int> textWidthCacheBold;

    struct WrapCacheKey {
        std::string text;
        int maxLogicalW;
        bool bold;
        bool operator==(const WrapCacheKey& o) const noexcept {
            return maxLogicalW == o.maxLogicalW && bold == o.bold && text == o.text;
        }
    };
    struct WrapCacheKeyHash {
        size_t operator()(const WrapCacheKey& k) const noexcept {
            size_t h = std::hash<std::string>{}(k.text);
            h ^= (static_cast<size_t>(k.maxLogicalW) << 8) ^ static_cast<size_t>(k.bold);
            return h;
        }
    };
    std::unordered_map<WrapCacheKey, std::vector<std::string>, WrapCacheKeyHash> wrapTextCache;

    std::function<void(Context&)> renderCallback;

    int clientW = 0, clientH = 0;
    POINT mousePos = { -1, -1 };
    bool mouseDown = false;
    bool mouseClicked = false;
    bool mouseDoubleClicked = false;
    bool rightMouseClicked = false;
    bool trackingMouse = false;
    bool lastItemActive = false;

    std::array<bool, 256> keyDown{};
    std::array<bool, 256> keyPressed{};

    std::vector<RECT> interactiveRects;
    int lastHoveredIndex = -1;

    int widgetCounter = 0;
    int activeDragId = 0;
    std::unordered_map<int, float> animValues;
    bool hasActiveAnimations = false;
    bool hasBackdropAnimation = false;
    bool animTimerRunning = false;
    UINT currentTimerIntervalMs = 0;
    DWORD lastRedrawRequestMs = 0;
    DWORD lastFrameTime = 0;
    float deltaTime = 0.033f;

    int cursorX = 0, cursorY = 0;
    int regionLeft = 0, regionRight = 0;
    int lastItemTop = 0, lastItemBottom = 0, lastItemLeft = 0, lastItemRight = 0;
    bool alignTextToFrame = false;

    int colCount = 1, colIndex = 0;
    int savedRegionLeft = 0, savedRegionRight = 0;
    int colStartY = 0, colMaxY = 0;

    std::vector<bool> disabledStack;
    std::vector<uint32_t> idStack;

    struct PanelState {
        int startY = 0, left = 0, right = 0;
        int savedRegionLeft = 0, savedRegionRight = 0;
        std::string title;
        Color titleColor;
        std::vector<std::function<void()>> deferredDraws;
        std::vector<std::string> titleLines;
    };
    std::vector<PanelState> panelStack;

    struct ChildState {
        int id;
        int x, y, w, h;
        bool border;
        int savedRegionLeft, savedRegionRight;
        int savedCursorX, savedCursorY;
        int startContentY;
    };
    std::vector<ChildState> childStack;
    std::unordered_map<int, float> childScrollMap;
    std::unordered_map<int, float> childMaxScrollMap;
    int hoveredChildId = 0;
    float pendingWheelDelta = 0.0f;
    float childDragOffsetY = 0.0f;

    std::vector<RECT> clipStack;

    int focusedInputId = 0;
    bool inputRenderedThisFrame = false;
    size_t textCursorPos = 0;
    DWORD cursorBlinkStart = 0;
    std::vector<wchar_t> pendingChars;
    std::vector<UINT> pendingKeys;

    int openComboId = 0;
    std::vector<std::function<void()>> comboOverlayDraws;

    struct ModalSavedState {
        int regionLeft, regionRight, cursorX, cursorY;
        bool modalBlocking;
    } savedModalState{};

    std::string activePopupId;
    bool modalBlocking = false;
    bool inModalRender = false;
    std::vector<std::function<void()>> modalDraws;

    std::string pendingTooltipText;
    POINT pendingTooltipPos = { 0, 0 };

    std::string toastText;
    Color toastColor;
    DWORD toastStartTime = 0;
    DWORD toastDurationMs = 2500;

    [[nodiscard]] int S(int v) const noexcept { return static_cast<int>(std::round(v * dpiScale)); }
    [[nodiscard]] bool IsDisabled() const noexcept { return !disabledStack.empty() && disabledStack.back(); }

    [[nodiscard]] Color EnsureContrast(Color col) const noexcept {
        if (currentTheme != Theme::LightGlass) return col;
        float luma = 0.299f * col.r + 0.587f * col.g + 0.114f * col.b;
        if (luma > 135.0f) {
            return Color::Lerp(col, Color(15, 20, 30, col.a), 0.48f);
        }
        return col;
    }

    [[nodiscard]] static constexpr std::string_view StripIdSuffix(std::string_view label) noexcept {
        size_t pos = label.find("##");
        return (pos == std::string_view::npos) ? label : label.substr(0, pos);
    }

    const std::vector<std::string>& WrapTextCached(std::string_view disp, int availLogicalW, bool bold) {
        availLogicalW = std::max(24, availLogicalW);
        WrapCacheKey key{ std::string(disp), availLogicalW, bold };
        auto it = wrapTextCache.find(key);
        if (it != wrapTextCache.end()) return it->second;
        if (wrapTextCache.size() > 256) wrapTextCache.clear();

        std::vector<std::string> outLines;
        if (disp.empty()) {
            outLines.emplace_back("");
            return wrapTextCache.emplace(std::move(key), std::move(outLines)).first->second;
        }

        size_t pos = 0;
        while (pos <= disp.size()) {
            size_t nextNl = disp.find('\n', pos);
            std::string_view paragraph = (nextNl == std::string_view::npos) ? disp.substr(pos) : disp.substr(pos, nextNl - pos);
            if (!paragraph.empty() && paragraph.back() == '\r') paragraph.remove_suffix(1);

            if (paragraph.empty()) {
                outLines.emplace_back("");
            } else {
                std::string currentLine;
                size_t wStart = 0;
                while (wStart < paragraph.size()) {
                    size_t wEnd = paragraph.find_first_of(" /\\", wStart);
                    std::string_view token = (wEnd == std::string_view::npos)
                        ? paragraph.substr(wStart)
                        : paragraph.substr(wStart, wEnd - wStart + 1);

                    std::string candidate = currentLine;
                    candidate.append(token);
                    if (!currentLine.empty() && GetTextWidth(candidate, bold) > availLogicalW) {
                        while (!currentLine.empty() && currentLine.back() == ' ') currentLine.pop_back();
                        outLines.push_back(std::move(currentLine));
                        currentLine = std::string(token);
                        while (!currentLine.empty() && currentLine.front() == ' ') currentLine.erase(0, 1);
                    } else {
                        currentLine = std::move(candidate);
                    }

                    while (GetTextWidth(currentLine, bold) > availLogicalW && currentLine.size() > 1) {
                        size_t cut = currentLine.size() - 1;
                        while (cut > 1 && (static_cast<unsigned char>(currentLine.at(cut)) & 0xC0) == 0x80) {
                            --cut;
                        }
                        while (cut > 1 && GetTextWidth(std::string_view(currentLine).substr(0, cut), bold) > availLogicalW) {
                            --cut;
                            while (cut > 1 && (static_cast<unsigned char>(currentLine.at(cut)) & 0xC0) == 0x80) {
                                --cut;
                            }
                        }
                        if (cut == 0) cut = 1;
                        outLines.push_back(currentLine.substr(0, cut));
                        currentLine.erase(0, cut);
                    }

                    if (wEnd == std::string_view::npos) break;
                    wStart = wEnd + 1;
                }
                if (!currentLine.empty()) {
                    while (!currentLine.empty() && currentLine.back() == ' ') currentLine.pop_back();
                    outLines.push_back(std::move(currentLine));
                }
            }

            if (nextNl == std::string_view::npos) break;
            pos = nextNl + 1;
        }

        return wrapTextCache.emplace(std::move(key), std::move(outLines)).first->second;
    }

    [[nodiscard]] int HashString(std::string_view str) const noexcept {
        uint32_t h = idStack.empty() ? 2166136261u : idStack.back();
        for (unsigned char c : str) {
            h ^= c;
            h *= 16777619u;
        }
        int res = static_cast<int>(h & 0x7FFFFFFF);
        return (res == 0) ? 1 : res;
    }

    int MakeWidgetId(std::string_view tag) {
        int idx = ++widgetCounter;
        if (!idStack.empty()) {
            std::string combined(tag);
            combined.append("_");
            combined.append(std::to_string(idx));
            return HashString(combined);
        }
        return idx;
    }

    float Animate(int id, float target, float speed = 15.0f) {
        auto it = animValues.find(id);
        float current = (it != animValues.end()) ? it->second : 0.0f;
        float diff = target - current;
        if (std::abs(diff) < 0.005f) {
            current = target;
            if (target == 0.0f && it != animValues.end()) {
                animValues.erase(it);
                return 0.0f;
            }
        } else {
            current += diff * std::min(1.0f, deltaTime * speed);
            hasActiveAnimations = true;
        }
        animValues.insert_or_assign(id, current);
        return current;
    }

    [[nodiscard]] bool IsMouseInRect(int x, int y, int w, int h) const noexcept {
        return (mousePos.x >= x && mousePos.x <= x + w && mousePos.y >= y && mousePos.y <= y + h);
    }

    [[nodiscard]] bool IsInsideActiveClip(int x, int y, int w, int h) const noexcept {
        if (clipStack.empty()) return true;
        const RECT& c = clipStack.back();
        return (x + w > c.left && x < c.right && y + h > c.top && y < c.bottom);
    }

    bool RegisterInteractive(int x, int y, int w, int h, bool disabled) {
        if (disabled || modalBlocking || openComboId != 0 || !IsInsideActiveClip(x, y, w, h)) {
            return false;
        }
        interactiveRects.push_back({ x, y, x + w, y + h });
        return IsMouseInRect(x, y, w, h);
    }

    [[nodiscard]] int GetHoveredRectIndex(POINT pt) const noexcept {
        for (int i = 0; i < static_cast<int>(interactiveRects.size()); ++i) {
            const RECT& r = interactiveRects.at(static_cast<size_t>(i));
            if (pt.x >= r.left && pt.x <= r.right && pt.y >= r.top && pt.y <= r.bottom) {
                return i;
            }
        }
        return -1;
    }

    void AdvanceCursor(int itemW, int itemH) noexcept {
        lastItemLeft = cursorX;
        lastItemTop = cursorY;
        lastItemRight = cursorX + itemW;
        lastItemBottom = cursorY + itemH;
        cursorX = regionLeft;
        cursorY += itemH + S(style.itemSpacingY);
        if (colCount > 1) colMaxY = std::max(colMaxY, cursorY);
    }

    void UpdateColumnBounds() noexcept {
        int totalW = savedRegionRight - savedRegionLeft;
        int colW = totalW / colCount;
        regionLeft = savedRegionLeft + colIndex * colW;
        regionRight = regionLeft + colW - S(6);
        cursorX = regionLeft;
    }

    template<typename Fn>
    void QueueOrDraw(Fn&& fn) {
        if (inModalRender) modalDraws.emplace_back(std::forward<Fn>(fn));
        else if (!panelStack.empty()) panelStack.back().deferredDraws.emplace_back(std::forward<Fn>(fn));
        else fn();
    }

    void BeginFrameState() {
        interactiveRects.clear();
        modalDraws.clear();
        comboOverlayDraws.clear();
        pendingTooltipText.clear();
        clipStack.clear();
        childStack.clear();
        panelStack.clear();
        idStack.clear();
        hoveredChildId = 0;
        lastItemActive = false;
        inputRenderedThisFrame = false;

        DWORD now = GetTickCount();
        deltaTime = (lastFrameTime == 0) ? 0.033f : std::min(0.06f, (now - lastFrameTime) / 1000.0f);
        lastFrameTime = now;
        widgetCounter = 0;
        hasActiveAnimations = false;
        hasBackdropAnimation = false;

        int pad = S(style.windowPadding);
        regionLeft = pad;
        regionRight = clientW - pad;
        cursorX = regionLeft;
        cursorY = pad;
        colCount = 1;
        disabledStack.clear();

        modalBlocking = !activePopupId.empty();
        inModalRender = false;
    }

    void EndFrameState() {
        while (!childStack.empty()) EndChild();
        while (!panelStack.empty()) EndPanel();
        while (!clipStack.empty()) PopClip();

        if (focusedInputId != 0 && !inputRenderedThisFrame) {
            focusedInputId = 0;
        }

        if (!comboOverlayDraws.empty()) {
            for (auto& fn : comboOverlayDraws) fn();
            comboOverlayDraws.clear();
        }
        if (!modalDraws.empty()) {
            for (auto& fn : modalDraws) fn();
            modalDraws.clear();
        }
        if (!toastText.empty()) {
            DWORD elapsed = GetTickCount() - toastStartTime;
            if (elapsed < toastDurationMs) {
                hasActiveAnimations = true;
                float alpha = 1.0f;
                if (elapsed > toastDurationMs - 400) {
                    alpha = std::clamp(static_cast<float>(toastDurationMs - elapsed) / 400.0f, 0.0f, 1.0f);
                }
                DrawToastInternal(toastText, toastColor, alpha);
            } else {
                toastText.clear();
            }
        }
        if (!pendingTooltipText.empty()) {
            DrawTooltipInternal(pendingTooltipPos.x, pendingTooltipPos.y, pendingTooltipText);
            pendingTooltipText.clear();
        }
        lastHoveredIndex = GetHoveredRectIndex(mousePos);
        mouseClicked = false;
        mouseDoubleClicked = false;
        rightMouseClicked = false;
        pendingWheelDelta = 0.0f;
        pendingChars.clear();
        pendingKeys.clear();
        keyPressed.fill(false);
    }

    void DrawToastInternal(std::string_view textUtf8, Color accent, float alpha) {
        int padX = S(14);
        int textW = CalcTextWidth(textUtf8, true);
        int boxW = std::min(clientW - S(24), textW + padX * 2);
        int boxH = S(30);
        int bx = clientW - boxW - S(14);
        int by = clientH - boxH - S(14);

        Color bg(style.popupBg.r, style.popupBg.g, style.popupBg.b, static_cast<uint8_t>(245 * alpha));
        Color bdr(accent.r, accent.g, accent.b, static_cast<uint8_t>(230 * alpha));
        Color txt(style.text.r, style.text.g, style.text.b, static_cast<uint8_t>(255 * alpha));

        DrawRoundRect(bx, by, boxW, boxH, S(style.rounding), bg, bdr);
        DrawTextInternal(bx + padX, by, std::max(0, boxW - padX * 2), boxH, textUtf8, txt, true, DT_CENTER);
    }

    void DrawTooltipInternal(int x, int y, std::string_view textUtf8) {
        int padX = S(8);
        int textW = CalcTextWidth(textUtf8, false);
        int boxW = textW + padX * 2;
        int boxH = S(22);

        if (x + boxW > clientW - S(4)) x = clientW - boxW - S(4);
        if (x < S(4)) x = S(4);
        if (y < S(4)) y = mousePos.y + S(18);

        Color tipTextCol = (currentTheme == Theme::LightGlass) ? Color(246, 243, 244, 255) : style.text;
        DrawRoundRect(x, y, boxW, boxH, S(4), style.tooltipBg, style.border);
        DrawTextInternal(x + padX, y, textW, boxH, textUtf8, tipTextCol, false, DT_LEFT);
    }

    [[nodiscard]] std::wstring GetClipboardTextW() const {
        std::wstring result;
        if (OpenClipboard(hwnd)) {
            HANDLE hData = GetClipboardData(CF_UNICODETEXT);
            if (hData) {
                wchar_t* psz = static_cast<wchar_t*>(GlobalLock(hData));
                if (psz) {
                    result = psz;
                    GlobalUnlock(hData);
                }
            }
            CloseClipboard();
        }
        return result;
    }

    void SetClipboardTextW(std::wstring_view text) const {
        if (!OpenClipboard(hwnd)) return;
        EmptyClipboard();
        size_t bytes = (text.size() + 1) * sizeof(wchar_t);
        HGLOBAL hMem = GlobalAlloc(GMEM_MOVEABLE, bytes);
        if (hMem) {
            void* dst = GlobalLock(hMem);
            if (dst) {
                std::memcpy(dst, text.data(), text.size() * sizeof(wchar_t));
                *(static_cast<wchar_t*>(dst) + text.size()) = L'\0';
                GlobalUnlock(hMem);
                SetClipboardData(CF_UNICODETEXT, hMem);
            } else {
                GlobalFree(hMem);
            }
        }
        CloseClipboard();
    }

    // --- INICIALIZAÇÃO HÍBRIDA (D2D DINÂMICO + FALLBACK GDI) ---

    [[nodiscard]] ID2D1RenderTarget* ActiveD2DTarget() const noexcept {
        if (d2dContext) return d2dContext.Get();
        return d2dHwndTarget.Get();
    }

    bool TryLoadD2DRuntime() {
        if (!hModD2D1) hModD2D1 = LoadLibraryW(L"d2d1.dll");
        if (!hModDWrite) hModDWrite = LoadLibraryW(L"dwrite.dll");
        if (!hModD2D1 || !hModDWrite) return false;

        using D2D1CreateFactoryFn = HRESULT(WINAPI*)(D2D1_FACTORY_TYPE, REFIID, const D2D1_FACTORY_OPTIONS*, void**);
        using DWriteCreateFactoryFn = HRESULT(WINAPI*)(DWRITE_FACTORY_TYPE, REFIID, IUnknown**);

        auto pD2D1Create = reinterpret_cast<D2D1CreateFactoryFn>(
            reinterpret_cast<void*>(GetProcAddress(hModD2D1, "D2D1CreateFactory")));
        auto pDWriteCreate = reinterpret_cast<DWriteCreateFactoryFn>(
            reinterpret_cast<void*>(GetProcAddress(hModDWrite, "DWriteCreateFactory")));

        if (!pD2D1Create || !pDWriteCreate) return false;

        if (!d2dFactory && FAILED(pD2D1Create(D2D1_FACTORY_TYPE_SINGLE_THREADED, __uuidof(ID2D1Factory1), nullptr,
                                              reinterpret_cast<void**>(d2dFactory.GetAddressOf())))) {
            return false;
        }
        if (!dwriteFactory && FAILED(pDWriteCreate(DWRITE_FACTORY_TYPE_SHARED, __uuidof(IDWriteFactory),
                                                  reinterpret_cast<IUnknown**>(dwriteFactory.GetAddressOf())))) {
            return false;
        }
        return true;
    }

    void InitGraphicsBackend() {
        activeD2D = false;
        textWidthCacheRegular.clear();
        textWidthCacheBold.clear();

        if (preferD2D && TryLoadD2DRuntime()) {
            RebuildDWriteFormats();
            if (hwnd && d2dFactory && !externalSwapChain && !d2dHwndTarget) {
                RECT rc{};
                GetClientRect(hwnd, &rc);
                D2D1_SIZE_U sz = D2D1::SizeU(std::max<LONG>(1, rc.right - rc.left), std::max<LONG>(1, rc.bottom - rc.top));
                if (SUCCEEDED(d2dFactory->CreateHwndRenderTarget(
                        D2D1::RenderTargetProperties(),
                        D2D1::HwndRenderTargetProperties(hwnd, sz),
                        &d2dHwndTarget)) && d2dHwndTarget) {
                    d2dHwndTarget->SetDpi(96.0f, 96.0f);
                    d2dHwndTarget->SetTextAntialiasMode(D2D1_TEXT_ANTIALIAS_MODE_CLEARTYPE);
                    d2dHwndTarget->SetAntialiasMode(D2D1_ANTIALIAS_MODE_PER_PRIMITIVE);
                    if (SUCCEEDED(d2dHwndTarget->CreateSolidColorBrush(D2D1::ColorF(1, 1, 1), &d2dBrush))) {
                        activeD2D = true;
                    }
                }
            } else if (ActiveD2DTarget() != nullptr) {
                activeD2D = true;
            }
        }

        if (!activeD2D) {
            CleanupD2DResources();
            RebuildGdiFonts();
        }
    }

    void RebuildDWriteFormats() {
        dwriteRegular.Reset();
        dwriteBold.Reset();
        textLayoutCache.clear();
        textWidthCacheRegular.clear();
        textWidthCacheBold.clear();
        wrapTextCache.clear();

        float fontSize = 14.0f * dpiScale;
        if (dwriteFactory) {
            dwriteFactory->CreateTextFormat(L"Segoe UI", nullptr, DWRITE_FONT_WEIGHT_NORMAL,
                                            DWRITE_FONT_STYLE_NORMAL, DWRITE_FONT_STRETCH_NORMAL,
                                            fontSize, L"", &dwriteRegular);
            dwriteFactory->CreateTextFormat(L"Segoe UI", nullptr, DWRITE_FONT_WEIGHT_BOLD,
                                            DWRITE_FONT_STYLE_NORMAL, DWRITE_FONT_STRETCH_NORMAL,
                                            fontSize, L"", &dwriteBold);
            if (dwriteRegular) {
                dwriteRegular->SetParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
                dwriteRegular->SetWordWrapping(DWRITE_WORD_WRAPPING_NO_WRAP);
                Microsoft::WRL::ComPtr<IDWriteInlineObject> ellipsis;
                if (SUCCEEDED(dwriteFactory->CreateEllipsisTrimmingSign(dwriteRegular.Get(), &ellipsis))) {
                    DWRITE_TRIMMING trim{ DWRITE_TRIMMING_GRANULARITY_CHARACTER, 0, 0 };
                    dwriteRegular->SetTrimming(&trim, ellipsis.Get());
                }
            }
            if (dwriteBold) {
                dwriteBold->SetParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
                dwriteBold->SetWordWrapping(DWRITE_WORD_WRAPPING_NO_WRAP);
                Microsoft::WRL::ComPtr<IDWriteInlineObject> ellipsis;
                if (SUCCEEDED(dwriteFactory->CreateEllipsisTrimmingSign(dwriteBold.Get(), &ellipsis))) {
                    DWRITE_TRIMMING trim{ DWRITE_TRIMMING_GRANULARITY_CHARACTER, 0, 0 };
                    dwriteBold->SetTrimming(&trim, ellipsis.Get());
                }
            }
        }
    }

    bool InitD2DFromSwapChain(IDXGISwapChain1* swapChain) {
        if (!TryLoadD2DRuntime()) return false;
        RebuildDWriteFormats();
        Microsoft::WRL::ComPtr<IDXGIDevice> dxgiDevice;
        if (FAILED(swapChain->GetDevice(IID_PPV_ARGS(&dxgiDevice)))) return false;
        if (FAILED(d2dFactory->CreateDevice(dxgiDevice.Get(), &d2dDevice))) return false;
        if (FAILED(d2dDevice->CreateDeviceContext(D2D1_DEVICE_CONTEXT_OPTIONS_NONE, &d2dContext))) return false;
        d2dContext->CreateSolidColorBrush(D2D1::ColorF(1, 1, 1), &d2dBrush);
        return CreateD2DTargetFromSwapChain(swapChain);
    }

    bool CreateD2DTargetFromSwapChain(IDXGISwapChain1* swapChain) {
        Microsoft::WRL::ComPtr<IDXGISurface> dxgiBackBuffer;
        if (FAILED(swapChain->GetBuffer(0, IID_PPV_ARGS(&dxgiBackBuffer)))) return false;

        D2D1_BITMAP_PROPERTIES1 bp = D2D1::BitmapProperties1(
            D2D1_BITMAP_OPTIONS_TARGET | D2D1_BITMAP_OPTIONS_CANNOT_DRAW,
            D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_PREMULTIPLIED)
        );
        if (FAILED(d2dContext->CreateBitmapFromDxgiSurface(dxgiBackBuffer.Get(), &bp, &d2dTargetBitmap))) return false;
        d2dContext->SetTarget(d2dTargetBitmap.Get());
        d2dContext->SetDpi(96.0f, 96.0f);
        return true;
    }

    void CleanupD2DResources() {
        d2dBgBitmap.Reset();
        d2dBgTarget.Reset();
        d2dBgW = 0;
        d2dBgH = 0;
        textLayoutCache.clear();
        d2dBrush.Reset();
        d2dTargetBitmap.Reset();
        d2dContext.Reset();
        d2dDevice.Reset();
        d2dHwndTarget.Reset();
        dwriteRegular.Reset();
        dwriteBold.Reset();
        dwriteFactory.Reset();
        d2dFactory.Reset();
    }

    void CleanupGdiResources() {
        for (auto& kv : brushCache) DeleteObject(kv.second);
        for (auto& kv : penCache) DeleteObject(kv.second);
        brushCache.clear();
        penCache.clear();
        if (fontRegular) { DeleteObject(fontRegular); fontRegular = nullptr; }
        if (fontBold) { DeleteObject(fontBold); fontBold = nullptr; }
        if (checkDC) {
            SelectObject(checkDC, oldCheckBM);
            DeleteObject(checkBM);
            DeleteDC(checkDC);
            checkDC = nullptr;
        }
        if (backDC) {
            SelectObject(backDC, oldBackBM);
            DeleteObject(backBM);
            DeleteDC(backDC);
            backDC = nullptr;
            backW = backH = 0;
        }
        if (bgDC) {
            SelectObject(bgDC, oldBgBM);
            DeleteObject(bgBM);
            DeleteDC(bgDC);
            bgDC = nullptr;
            bgW = bgH = 0;
        }
        if (pixelDC) {
            SelectObject(pixelDC, oldPixelBM);
            DeleteObject(pixelBM);
            DeleteDC(pixelDC);
            pixelDC = nullptr;
        }
    }

    void CleanupResources() {
        CleanupD2DResources();
        CleanupGdiResources();
    }

    // --- PRIMITIVAS DIRECT2D ---

    int CalcTextWidthD2D(std::string_view textUtf8, bool bold) {
        if (textUtf8.empty() || !dwriteFactory) return 0;
        auto& cache = bold ? textWidthCacheBold : textWidthCacheRegular;
        std::string key(textUtf8);
        auto it = cache.find(key);
        if (it != cache.end()) return it->second;
        if (cache.size() > 512) cache.clear();

        std::wstring w = Utf8ToWide(textUtf8);
        IDWriteTextFormat* fmt = bold ? dwriteBold.Get() : dwriteRegular.Get();
        Microsoft::WRL::ComPtr<IDWriteTextLayout> layout;
        if (SUCCEEDED(dwriteFactory->CreateTextLayout(w.c_str(), static_cast<UINT32>(w.size()), fmt, 4096.0f, 100.0f, &layout))) {
            DWRITE_TEXT_METRICS metrics = {};
            layout->GetMetrics(&metrics);
            int width = static_cast<int>(std::ceil(metrics.widthIncludingTrailingWhitespace));
            cache.insert_or_assign(std::move(key), width);
            return width;
        }
        return 0;
    }

    void DrawGlassBackdropD2D(int w, int h) {
        ID2D1RenderTarget* mainRt = ActiveD2DTarget();
        if (!mainRt || w <= 0 || h <= 0) return;

        hasBackdropAnimation = true;
        DWORD now = GetTickCount();
        DWORD backdropIntervalMs = (style.backdropFps > 0) ? (1000u / static_cast<UINT>(style.backdropFps)) : 66u;
        bool sizeChanged = (!d2dBgTarget || d2dBgW != w || d2dBgH != h);
        bool themeChanged = (lastD2dBgTheme != currentTheme);
        bool timeElapsed = (now - lastD2dBgTime >= backdropIntervalMs);

        if (sizeChanged) {
            d2dBgBitmap.Reset();
            d2dBgTarget.Reset();
            D2D1_SIZE_F sz = D2D1::SizeF(static_cast<float>(w), static_cast<float>(h));
            if (SUCCEEDED(mainRt->CreateCompatibleRenderTarget(sz, &d2dBgTarget))) {
                d2dBgTarget->GetBitmap(&d2dBgBitmap);
                d2dBgW = w;
                d2dBgH = h;
            }
        }

        if (d2dBgTarget && (sizeChanged || themeChanged || timeElapsed)) {
            lastD2dBgTime = now;
            lastD2dBgTheme = currentTheme;

            d2dBgTarget->BeginDraw();
            d2dBgTarget->SetTransform(D2D1::Matrix3x2F::Identity());
            ID2D1RenderTarget* rt = d2dBgTarget.Get();

            if (d2dBackdropStartMs == 0) {
                d2dBackdropStartMs = now;
                backdropSeed = static_cast<float>(now % 10000) * 0.137f;
            }

            float t = ((now - d2dBackdropStartMs) * 0.0014f) + backdropSeed;

            float ox1 = (std::sin(t * 0.73f) * 0.6f + std::cos(t * 0.31f) * 0.4f) * S(75);
            float oy1 = (std::cos(t * 0.61f) * 0.6f + std::sin(t * 0.27f) * 0.4f) * S(60);

            float ox2 = (std::cos(t * 0.53f + 1.4f) * 0.6f + std::sin(t * 0.23f) * 0.4f) * S(85);
            float oy2 = (std::sin(t * 0.67f + 0.8f) * 0.6f + std::cos(t * 0.29f) * 0.4f) * S(65);

            float ox3 = std::sin(t * 0.41f + 2.1f) * S(65);
            float oy3 = std::cos(t * 0.37f + 1.1f) * S(55);

            Color bgTop(12, 8, 11, 255);       // Obsidiana profunda
            Color bgBot(36, 8, 16, 255);       // Vinho escuro sutil
            Color cOrb1(158, 18, 42, 85);      // Orbe rubi do pingente
            Color cOrb2(96, 10, 26, 75);       // Orbe carmesim fechado
            Color cOrb3(196, 200, 208, 28);    // Reflexo prata metálico flutuando

            if (currentTheme == Theme::VelvetRose) {
                bgTop = Color(32, 11, 24, 255);
                bgBot = Color(68, 22, 48, 255);
                cOrb1 = Color(245, 115, 165, 95);
                cOrb2 = Color(210, 75, 135, 80);
                cOrb3 = Color(255, 195, 215, 45);
            } else if (currentTheme == Theme::CyberPurple) {
                bgTop = Color(13, 14, 22, 255);
                bgBot = Color(28, 14, 52, 255);
                cOrb1 = Color(185, 110, 235, 85);
                cOrb2 = Color(130, 95, 220, 75);
                cOrb3 = Color(110, 140, 230, 50);
            } else if (currentTheme == Theme::LightGlass) {
                bgTop = Color(236, 240, 246, 255);
                bgBot = Color(224, 230, 240, 255);
                cOrb1 = Color(165, 198, 245, 55);
                cOrb2 = Color(185, 210, 248, 45);
                cOrb3 = Color(255, 255, 255, 85);
            }

            D2D1_RECT_F fullRect = D2D1::RectF(0.0f, 0.0f, static_cast<float>(w), static_cast<float>(h));

            {
                std::array<D2D1_GRADIENT_STOP, 2> stops = {{
                    { 0.0f, bgTop.ToD2D() },
                    { 1.0f, bgBot.ToD2D() }
                }};
                Microsoft::WRL::ComPtr<ID2D1GradientStopCollection> stopCol;
                if (SUCCEEDED(rt->CreateGradientStopCollection(stops.data(), static_cast<UINT32>(stops.size()), &stopCol))) {
                    Microsoft::WRL::ComPtr<ID2D1LinearGradientBrush> gradBrush;
                    if (SUCCEEDED(rt->CreateLinearGradientBrush(
                        D2D1::LinearGradientBrushProperties(D2D1::Point2F(0.0f, 0.0f), D2D1::Point2F(static_cast<float>(w), static_cast<float>(h))),
                        stopCol.Get(), &gradBrush))) {
                        rt->FillRectangle(fullRect, gradBrush.Get());
                    }
                }
            }

            float minDim = static_cast<float>(std::min(w, h));
            float maxDim = static_cast<float>(std::max(w, h));

            auto drawRadialOrb = [&](float cx, float cy, float r, Color col) {
                Color edgeCol(col.r, col.g, col.b, 0);
                std::array<D2D1_GRADIENT_STOP, 2> stops = {{
                    { 0.0f, col.ToD2D() },
                    { 1.0f, edgeCol.ToD2D() }
                }};
                Microsoft::WRL::ComPtr<ID2D1GradientStopCollection> stopCol;
                if (SUCCEEDED(rt->CreateGradientStopCollection(stops.data(), static_cast<UINT32>(stops.size()), &stopCol))) {
                    Microsoft::WRL::ComPtr<ID2D1RadialGradientBrush> radBrush;
                    if (SUCCEEDED(rt->CreateRadialGradientBrush(
                        D2D1::RadialGradientBrushProperties(D2D1::Point2F(cx, cy), D2D1::Point2F(0.0f, 0.0f), r, r),
                        stopCol.Get(), &radBrush))) {
                        rt->FillEllipse(D2D1::Ellipse(D2D1::Point2F(cx, cy), r, r), radBrush.Get());
                    }
                }
            };

            drawRadialOrb(w * 0.80f + ox1, h * 0.22f + oy1, minDim * 0.46f, cOrb1);
            drawRadialOrb(w * 0.66f + ox2, h * 0.72f + oy2, minDim * 0.43f, cOrb2);
            drawRadialOrb(w * 0.14f + ox3, h * 0.54f + oy3, maxDim * 0.36f, cOrb3);

            d2dBgTarget->EndDraw();
        }

        if (d2dBgBitmap) {
            D2D1_RECT_F destRect = D2D1::RectF(0.0f, 0.0f, static_cast<float>(w), static_cast<float>(h));
            mainRt->DrawBitmap(d2dBgBitmap.Get(), destRect);
        }
    }

    void DrawRoundRectD2D(int x, int y, int w, int h, int radius, Color fill, Color borderCol) {
        ID2D1RenderTarget* rt = ActiveD2DTarget();
        if (!rt || !d2dBrush) return;
        D2D1_ROUNDED_RECT rr = {
            D2D1::RectF(static_cast<float>(x), static_cast<float>(y), static_cast<float>(x + w), static_cast<float>(y + h)),
            static_cast<float>(radius), static_cast<float>(radius)
        };
        if (fill.a > 0) {
            d2dBrush->SetColor(fill.ToD2D());
            rt->FillRoundedRectangle(&rr, d2dBrush.Get());
        }
        if (borderCol.a > 0 && borderCol.Pack() != fill.Pack()) {
            d2dBrush->SetColor(borderCol.ToD2D());
            rt->DrawRoundedRectangle(&rr, d2dBrush.Get(), 1.0f);
        }
    }

    void DrawMeshRectD2D(int x, int y, int w, int h, int radius, Color c1, Color c2) {
        ID2D1RenderTarget* rt = ActiveD2DTarget();
        if (!rt || w <= 0 || h <= 0) return;
        D2D1_ROUNDED_RECT rr = {
            D2D1::RectF(static_cast<float>(x), static_cast<float>(y), static_cast<float>(x + w), static_cast<float>(y + h)),
            static_cast<float>(radius), static_cast<float>(radius)
        };

        if (c1.a > 0) {
            std::array<D2D1_GRADIENT_STOP, 2> stops = {{
                { 0.0f, c1.ToD2D() },
                { 1.0f, c2.ToD2D() }
            }};
            Microsoft::WRL::ComPtr<ID2D1GradientStopCollection> stopCol;
            if (SUCCEEDED(rt->CreateGradientStopCollection(stops.data(), static_cast<UINT32>(stops.size()), &stopCol))) {
                Microsoft::WRL::ComPtr<ID2D1LinearGradientBrush> gradBrush;
                if (SUCCEEDED(rt->CreateLinearGradientBrush(
                    D2D1::LinearGradientBrushProperties(D2D1::Point2F(static_cast<float>(x), static_cast<float>(y)), D2D1::Point2F(static_cast<float>(x), static_cast<float>(y + h))),
                    stopCol.Get(), &gradBrush))) {
                    rt->FillRoundedRectangle(&rr, gradBrush.Get());
                }
            }
        }

        Color rimTop = (currentTheme == Theme::SilverFang) ? Color(246, 208, 120, 145)
                     : (currentTheme == Theme::VelvetRose)  ? Color(255, 195, 218, 155)
                     : (currentTheme == Theme::CyberPurple) ? Color(218, 165, 255, 140)
                                                            : Color(255, 255, 255, 75);
        Color rimBot = (currentTheme == Theme::SilverFang) ? Color(246, 208, 120, 35)
                     : (currentTheme == Theme::VelvetRose)  ? Color(255, 195, 218, 38)
                     : (currentTheme == Theme::CyberPurple) ? Color(218, 165, 255, 32)
                                                            : Color(255, 255, 255, 12);
        std::array<D2D1_GRADIENT_STOP, 2> rimStops = {{
            { 0.0f, rimTop.ToD2D() },
            { 1.0f, rimBot.ToD2D() }
        }};
        Microsoft::WRL::ComPtr<ID2D1GradientStopCollection> rimCol;
        if (SUCCEEDED(rt->CreateGradientStopCollection(rimStops.data(), static_cast<UINT32>(rimStops.size()), &rimCol))) {
            Microsoft::WRL::ComPtr<ID2D1LinearGradientBrush> rimBrush;
            if (SUCCEEDED(rt->CreateLinearGradientBrush(
                D2D1::LinearGradientBrushProperties(D2D1::Point2F(static_cast<float>(x), static_cast<float>(y)), D2D1::Point2F(static_cast<float>(x), static_cast<float>(y + h))),
                rimCol.Get(), &rimBrush))) {
                D2D1_ROUNDED_RECT borderRR = {
                    D2D1::RectF(x + 0.5f, y + 0.5f, std::max(0.0f, static_cast<float>(x + w) - 0.5f), std::max(0.0f, static_cast<float>(y + h) - 0.5f)),
                    static_cast<float>(radius), static_cast<float>(radius)
                };
                rt->DrawRoundedRectangle(&borderRR, rimBrush.Get(), 1.0f);
            }
        }
    }

    void DrawGlassPanelRectD2D(int x, int y, int w, int h, int radius, Color fill, Color borderCol) {
        ID2D1RenderTarget* rt = ActiveD2DTarget();
        if (!rt || w <= 0 || h <= 0) return;

        DrawRoundRectD2D(x, y, w, h, radius, fill, Color(0, 0, 0, 0));

        Color topRim = (borderCol.a > 0) ? borderCol : Color(255, 255, 255, 75);
        Color botRim(topRim.r, topRim.g, topRim.b, static_cast<uint8_t>(topRim.a * 0.35f));

        std::array<D2D1_GRADIENT_STOP, 2> glassStops = {{
            { 0.0f, topRim.ToD2D() },
            { 1.0f, botRim.ToD2D() }
        }};
        Microsoft::WRL::ComPtr<ID2D1GradientStopCollection> glassCol;
        if (SUCCEEDED(rt->CreateGradientStopCollection(glassStops.data(), static_cast<UINT32>(glassStops.size()), &glassCol))) {
            Microsoft::WRL::ComPtr<ID2D1LinearGradientBrush> glassBrush;
            if (SUCCEEDED(rt->CreateLinearGradientBrush(
                D2D1::LinearGradientBrushProperties(D2D1::Point2F(static_cast<float>(x), static_cast<float>(y)), D2D1::Point2F(static_cast<float>(x), static_cast<float>(y + h))),
                glassCol.Get(), &glassBrush))) {
                D2D1_ROUNDED_RECT borderRR = {
                    D2D1::RectF(x + 0.5f, y + 0.5f, std::max(0.0f, static_cast<float>(x + w) - 0.5f), std::max(0.0f, static_cast<float>(y + h) - 0.5f)),
                    static_cast<float>(radius), static_cast<float>(radius)
                };
                rt->DrawRoundedRectangle(&borderRR, glassBrush.Get(), 1.0f);
            }
        }
    }

    void DrawLineD2D(int x1, int y1, int x2, int y2, Color col) {
        ID2D1RenderTarget* rt = ActiveD2DTarget();
        if (!rt || !d2dBrush) return;
        d2dBrush->SetColor(col.ToD2D());
        rt->DrawLine(D2D1::Point2F(static_cast<float>(x1), static_cast<float>(y1)), D2D1::Point2F(static_cast<float>(x2), static_cast<float>(y2)), d2dBrush.Get(), 1.0f);
    }

    void DrawCheckmarkD2D(int x, int y, int boxSz, Color chkCol) {
        ID2D1RenderTarget* rt = ActiveD2DTarget();
        if (!rt || !d2dBrush) return;
        d2dBrush->SetColor(chkCol.ToD2D());
        float stroke = std::max(1.8f, boxSz * 0.13f);
        D2D1_POINT_2F p1 = D2D1::Point2F(x + boxSz * 0.24f, y + boxSz * 0.52f);
        D2D1_POINT_2F p2 = D2D1::Point2F(x + boxSz * 0.43f, y + boxSz * 0.72f);
        D2D1_POINT_2F p3 = D2D1::Point2F(x + boxSz * 0.76f, y + boxSz * 0.30f);
        rt->DrawLine(p1, p2, d2dBrush.Get(), stroke);
        rt->DrawLine(p2, p3, d2dBrush.Get(), stroke);
    }

    void DrawComboArrowD2D(int x, int y, int w, int h, bool isOpen, Color col) {
        ID2D1RenderTarget* rt = ActiveD2DTarget();
        if (!rt || !d2dBrush) return;
        d2dBrush->SetColor(col.ToD2D());
        float cx = x + w * 0.5f;
        float cy = y + h * 0.5f;
        float sz = static_cast<float>(S(4));
        float stroke = std::max(1.5f, 1.4f * dpiScale);

        D2D1_POINT_2F p1, p2, p3;
        if (isOpen) {
            p1 = D2D1::Point2F(cx - sz, cy + sz * 0.55f);
            p2 = D2D1::Point2F(cx,      cy - sz * 0.55f);
            p3 = D2D1::Point2F(cx + sz, cy + sz * 0.55f);
        } else {
            p1 = D2D1::Point2F(cx - sz, cy - sz * 0.55f);
            p2 = D2D1::Point2F(cx,      cy + sz * 0.55f);
            p3 = D2D1::Point2F(cx + sz, cy - sz * 0.55f);
        }
        rt->DrawLine(p1, p2, d2dBrush.Get(), stroke);
        rt->DrawLine(p2, p3, d2dBrush.Get(), stroke);
    }

    void DrawTextD2D(int x, int y, int w, int h, std::string_view textUtf8, Color col, bool bold, UINT align) {
        ID2D1RenderTarget* rt = ActiveD2DTarget();
        IDWriteTextFormat* fmt = bold ? dwriteBold.Get() : dwriteRegular.Get();
        if (!rt || !d2dBrush || !dwriteFactory || !fmt || textUtf8.empty() || w <= 0) return;

        TextLayoutKey key{ std::string(textUtf8), w, h, bold, align };
        auto it = textLayoutCache.find(key);
        IDWriteTextLayout* layoutPtr = nullptr;

        if (it != textLayoutCache.end()) {
            layoutPtr = it->second.Get();
        } else {
            if (textLayoutCache.size() > 256) textLayoutCache.clear();
            std::wstring textW = Utf8ToWide(textUtf8);
            Microsoft::WRL::ComPtr<IDWriteTextLayout> newLayout;
            if (SUCCEEDED(dwriteFactory->CreateTextLayout(textW.c_str(), static_cast<UINT32>(textW.size()), fmt, static_cast<float>(w), static_cast<float>(h), &newLayout))) {
                if (align & DT_CENTER) newLayout->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);
                else if (align & DT_RIGHT) newLayout->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_TRAILING);
                else newLayout->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING);

                layoutPtr = newLayout.Get();
                textLayoutCache.emplace(std::move(key), std::move(newLayout));
            }
        }

        if (layoutPtr) {
            d2dBrush->SetColor(col.ToD2D());
            rt->DrawTextLayout(D2D1::Point2F(static_cast<float>(x), static_cast<float>(y)), layoutPtr, d2dBrush.Get(), D2D1_DRAW_TEXT_OPTIONS_NONE);
        }
    }

    // --- HELPERS E PRIMITIVAS GDI (FALLBACK) ---

    void RebuildGdiFonts() {
        if (fontRegular) { DeleteObject(fontRegular); fontRegular = nullptr; }
        if (fontBold) { DeleteObject(fontBold); fontBold = nullptr; }
        textWidthCacheRegular.clear();
        textWidthCacheBold.clear();
        wrapTextCache.clear();

        fontRegular = CreateFontW(static_cast<int>(16 * dpiScale), 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                                  DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                                  CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Segoe UI");
        fontBold = CreateFontW(static_cast<int>(16 * dpiScale), 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
                               DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                               CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Segoe UI");
    }

    void EnsureBackBuffer(HDC realDC, int w, int h) {
        if (backDC && backW == w && backH == h) return;
        if (backDC) {
            SelectObject(backDC, oldBackBM);
            DeleteObject(backBM);
            DeleteDC(backDC);
        }
        backDC = CreateCompatibleDC(realDC);
        backBM = CreateCompatibleBitmap(realDC, w, h);
        oldBackBM = SelectObject(backDC, backBM);
        backW = w;
        backH = h;
    }

    void EnsureCheckBuffer(int bigSz) {
        if (checkDC && cachedCheckBigSz == bigSz) return;
        if (checkDC) {
            SelectObject(checkDC, oldCheckBM);
            DeleteObject(checkBM);
            DeleteDC(checkDC);
        }
        checkDC = CreateCompatibleDC(hdc);
        checkBM = CreateCompatibleBitmap(hdc, bigSz, bigSz);
        oldCheckBM = SelectObject(checkDC, checkBM);
        cachedCheckBigSz = bigSz;
    }

    HDC GetSolidPixelDC(Color col) {
        if (!pixelDC) {
            pixelDC = CreateCompatibleDC(hdc);
            pixelBM = CreateCompatibleBitmap(hdc, 1, 1);
            oldPixelBM = SelectObject(pixelDC, pixelBM);
        }
        SetPixel(pixelDC, 0, 0, col.ToWin32());
        return pixelDC;
    }

    HBRUSH GetBrush(Color c) {
        uint32_t key = c.Pack();
        auto it = brushCache.find(key);
        if (it != brushCache.end()) return it->second;
        HBRUSH b = CreateSolidBrush(c.ToWin32());
        brushCache.insert_or_assign(key, b);
        return b;
    }

    HPEN GetPen(Color c, int width = 1) {
        uint64_t key = (static_cast<uint64_t>(width) << 32) | c.Pack();
        auto it = penCache.find(key);
        if (it != penCache.end()) return it->second;
        HPEN p = CreatePen(PS_SOLID, width, c.ToWin32());
        penCache.insert_or_assign(key, p);
        return p;
    }

    int CalcTextWidthGDI(std::string_view textUtf8, bool bold) {
        if (!hdc || textUtf8.empty()) return 0;
        auto& cache = bold ? textWidthCacheBold : textWidthCacheRegular;
        std::string key(textUtf8);
        auto it = cache.find(key);
        if (it != cache.end()) return it->second;
        if (cache.size() > 512) cache.clear();

        std::wstring w = Utf8ToWide(textUtf8);
        SelectObject(hdc, bold ? fontBold : fontRegular);
        SIZE sz = {};
        GetTextExtentPoint32W(hdc, w.c_str(), static_cast<int>(w.size()), &sz);
        cache.insert_or_assign(std::move(key), sz.cx);
        return sz.cx;
    }

    void DrawGlassBackdropGDI(int w, int h) {
        if (!hdc || w <= 0 || h <= 0) return;
        hasBackdropAnimation = true;

        DWORD now = GetTickCount();
        DWORD backdropIntervalMs = (style.backdropFps > 0) ? (1000u / static_cast<UINT>(style.backdropFps)) : 66u;
        bool sizeChanged = (!bgDC || bgW != w || bgH != h);
        bool themeChanged = (lastBgTheme != currentTheme);
        bool timeElapsed = (now - lastBgDrawTime >= backdropIntervalMs);

        if (sizeChanged) {
            if (bgDC) {
                SelectObject(bgDC, oldBgBM);
                DeleteObject(bgBM);
                DeleteDC(bgDC);
            }
            bgDC = CreateCompatibleDC(hdc);
            bgBM = CreateCompatibleBitmap(hdc, w, h);
            oldBgBM = SelectObject(bgDC, bgBM);
            bgW = w;
            bgH = h;
        }

        if (sizeChanged || themeChanged || timeElapsed) {
            lastBgDrawTime = now;
            lastBgTheme = currentTheme;
            HDC prevHdc = hdc;
            hdc = bgDC;

            if (gdiBackdropStartMs == 0) {
                gdiBackdropStartMs = now;
                backdropSeed = static_cast<float>(now % 10000) * 0.137f;
            }

            float t = ((now - gdiBackdropStartMs) * 0.0014f) + backdropSeed;

            float ox1 = (std::sin(t * 0.73f) * 0.6f + std::cos(t * 0.31f) * 0.4f) * S(75);
            float oy1 = (std::cos(t * 0.61f) * 0.6f + std::sin(t * 0.27f) * 0.4f) * S(60);

            float ox2 = (std::cos(t * 0.53f + 1.4f) * 0.6f + std::sin(t * 0.23f) * 0.4f) * S(85);
            float oy2 = (std::sin(t * 0.67f + 0.8f) * 0.6f + std::cos(t * 0.29f) * 0.4f) * S(65);

            Color bgTop(12, 8, 11, 255);
            Color bgBot(36, 8, 16, 255);
            Color cOrb1(158, 18, 42, 75);
            Color cOrb2(96, 10, 26, 65);

            if (currentTheme == Theme::VelvetRose) {
                bgTop = Color(32, 11, 24, 255);
                bgBot = Color(68, 22, 48, 255);
                cOrb1 = Color(245, 115, 165, 65);
                cOrb2 = Color(210, 75, 135, 55);
            } else if (currentTheme == Theme::CyberPurple) {
                bgTop = Color(13, 14, 22, 255);
                bgBot = Color(28, 14, 52, 255);
                cOrb1 = Color(185, 110, 235, 65);
                cOrb2 = Color(130, 95, 220, 55);
            } else if (currentTheme == Theme::LightGlass) {
                bgTop = Color(236, 240, 246, 255);
                bgBot = Color(224, 230, 240, 255);
                cOrb1 = Color(165, 198, 245, 45);
                cOrb2 = Color(185, 210, 248, 40);
            }

            std::array<TRIVERTEX, 2> verts = {{
                { 0, 0, static_cast<COLOR16>(bgTop.r << 8), static_cast<COLOR16>(bgTop.g << 8), static_cast<COLOR16>(bgTop.b << 8), 0xFF00 },
                { w, h, static_cast<COLOR16>(bgBot.r << 8), static_cast<COLOR16>(bgBot.g << 8), static_cast<COLOR16>(bgBot.b << 8), 0xFF00 }
            }};
            GRADIENT_RECT gRect = { 0, 1 };
            GradientFill(hdc, verts.data(), static_cast<ULONG>(verts.size()), &gRect, 1, GRADIENT_FILL_RECT_V);

            auto drawSoftOrb = [&](int cx, int cy, int r, Color col) {
                HDC orbDC = GetSolidPixelDC(col);
                for (int step = 4; step >= 1; --step) {
                    int curR = (r * step) / 4;
                    BYTE alpha = static_cast<BYTE>(col.a / 4);
                    BLENDFUNCTION bf = { AC_SRC_OVER, 0, alpha, 0 };
                    AlphaBlend(hdc, cx - curR, cy - curR, curR * 2, curR * 2, orbDC, 0, 0, 1, 1, bf);
                }
            };

            int minDim = std::min(w, h);
            drawSoftOrb(static_cast<int>(w * 0.80f + ox1), static_cast<int>(h * 0.22f + oy1), static_cast<int>(minDim * 0.35f), cOrb1);
            drawSoftOrb(static_cast<int>(w * 0.66f + ox2), static_cast<int>(h * 0.72f + oy2), static_cast<int>(minDim * 0.32f), cOrb2);

            hdc = prevHdc;
        }

        BitBlt(hdc, 0, 0, w, h, bgDC, 0, 0, SRCCOPY);
    }

    // --- DISPATCH HÍBRIDO DAS PRIMITIVAS (D2D -> FALLBACK GDI) ---

    int CalcTextWidth(std::string_view textUtf8, bool bold) {
        if (activeD2D) return CalcTextWidthD2D(textUtf8, bold);
        return CalcTextWidthGDI(textUtf8, bold);
    }

    void DrawGlassBackdrop(int w, int h) {
        if (activeD2D) {
            DrawGlassBackdropD2D(w, h);
            return;
        }
        DrawGlassBackdropGDI(w, h);
    }

    void DrawRoundRect(int x, int y, int w, int h, int radius, Color fill, Color borderCol) {
        if (activeD2D) {
            DrawRoundRectD2D(x, y, w, h, radius, fill, borderCol);
            return;
        }
        if (!hdc || w <= 0 || h <= 0) return;
        HGDIOBJ oldB = SelectObject(hdc, GetBrush(fill));
        HGDIOBJ oldP = SelectObject(hdc, GetPen(borderCol, 1));
        if (radius > 0) RoundRect(hdc, x, y, x + w, y + h, radius, radius);
        else Rectangle(hdc, x, y, x + w, y + h);
        SelectObject(hdc, oldB);
        SelectObject(hdc, oldP);
    }

    void DrawMeshRect(int x, int y, int w, int h, int radius, Color c1, Color c2, Color) {
        if (activeD2D) {
            DrawMeshRectD2D(x, y, w, h, radius, c1, c2);
            return;
        }
        if (!hdc || w <= 0 || h <= 0) return;

        int saved = SaveDC(hdc);
        HRGN rgn = CreateRoundRectRgn(x, y, x + w + 1, y + h + 1, radius, radius);
        SelectClipRgn(hdc, rgn);

        std::array<TRIVERTEX, 2> verts = {{
            { x, y, static_cast<COLOR16>(c1.r << 8), static_cast<COLOR16>(c1.g << 8), static_cast<COLOR16>(c1.b << 8), 0xFF00 },
            { x + w, y + h, static_cast<COLOR16>(c2.r << 8), static_cast<COLOR16>(c2.g << 8), static_cast<COLOR16>(c2.b << 8), 0xFF00 }
        }};
        GRADIENT_RECT gRect = { 0, 1 };
        GradientFill(hdc, verts.data(), static_cast<ULONG>(verts.size()), &gRect, 1, GRADIENT_FILL_RECT_V);

        RestoreDC(hdc, saved);
        DeleteObject(rgn);

        Color rimCol = Color::Lerp(c1, Color(255, 255, 255, 255), 0.25f);
        HGDIOBJ oldB = SelectObject(hdc, GetStockObject(NULL_BRUSH));
        HGDIOBJ oldP = SelectObject(hdc, GetPen(rimCol, 1));
        RoundRect(hdc, x, y, x + w, y + h, radius, radius);
        SelectObject(hdc, oldB);
        SelectObject(hdc, oldP);
    }

    void DrawGlassPanelRect(int x, int y, int w, int h, int radius, Color fill, Color borderCol) {
        if (activeD2D) {
            DrawGlassPanelRectD2D(x, y, w, h, radius, fill, borderCol);
            return;
        }
        if (!hdc || w <= 0 || h <= 0) return;
        Color glassRim = Color::Lerp(borderCol, Color(255, 255, 255, 255), 0.18f);
        DrawRoundRect(x, y, w, h, radius, fill, glassRim);
    }

    void DrawLine(int x1, int y1, int x2, int y2, Color col) {
        if (activeD2D) {
            DrawLineD2D(x1, y1, x2, y2, col);
            return;
        }
        HGDIOBJ oldP = SelectObject(hdc, GetPen(col, 1));
        MoveToEx(hdc, x1, y1, nullptr);
        LineTo(hdc, x2, y2);
        SelectObject(hdc, oldP);
    }

    void DrawCheckmarkCached(int x, int y, int boxSz, Color bgCol, Color chkCol) {
        if (activeD2D) {
            DrawCheckmarkD2D(x, y, boxSz, chkCol);
            return;
        }
        const int scale = 3;
        int bigSz = boxSz * scale;
        EnsureCheckBuffer(bigSz);

        RECT r = { 0, 0, bigSz, bigSz };
        FillRect(checkDC, &r, GetBrush(bgCol));

        LOGBRUSH lb = { BS_SOLID, chkCol.ToWin32(), 0 };
        HPEN pen = ExtCreatePen(PS_GEOMETRIC | PS_SOLID | PS_ENDCAP_ROUND | PS_JOIN_ROUND,
                                std::max(3, static_cast<int>(bigSz * 0.13f)), &lb, 0, nullptr);
        HGDIOBJ oldP = SelectObject(checkDC, pen);

        MoveToEx(checkDC, static_cast<int>(bigSz * 0.24f), static_cast<int>(bigSz * 0.52f), nullptr);
        LineTo(checkDC, static_cast<int>(bigSz * 0.43f), static_cast<int>(bigSz * 0.72f));
        LineTo(checkDC, static_cast<int>(bigSz * 0.76f), static_cast<int>(bigSz * 0.30f));

        SelectObject(checkDC, oldP);
        DeleteObject(pen);

        SetStretchBltMode(hdc, HALFTONE);
        SetBrushOrgEx(hdc, 0, 0, nullptr);
        int pad = 2;
        StretchBlt(hdc, x + pad, y + pad, boxSz - pad * 2, boxSz - pad * 2,
                   checkDC, pad * scale, pad * scale, bigSz - pad * 2 * scale, bigSz - pad * 2 * scale, SRCCOPY);
    }

    void DrawComboArrow(int x, int y, int w, int h, bool isOpen, Color col) {
        if (activeD2D) {
            DrawComboArrowD2D(x, y, w, h, isOpen, col);
            return;
        }
        if (!hdc) return;
        int cx = x + w / 2;
        int cy = y + h / 2;
        int sz = S(4);
        int dy = static_cast<int>(std::round(sz * 0.55f));
        LOGBRUSH lb = { BS_SOLID, col.ToWin32(), 0 };
        HPEN pen = ExtCreatePen(PS_GEOMETRIC | PS_SOLID | PS_ENDCAP_ROUND | PS_JOIN_ROUND,
                                std::max(2, static_cast<int>(1.4f * dpiScale)), &lb, 0, nullptr);
        HGDIOBJ oldP = SelectObject(hdc, pen);
        if (isOpen) {
            MoveToEx(hdc, cx - sz, cy + dy, nullptr);
            LineTo(hdc, cx,      cy - dy);
            LineTo(hdc, cx + sz, cy + dy);
        } else {
            MoveToEx(hdc, cx - sz, cy - dy, nullptr);
            LineTo(hdc, cx,      cy + dy);
            LineTo(hdc, cx + sz, cy - dy);
        }
        SelectObject(hdc, oldP);
        DeleteObject(pen);
    }

    void DrawTextInternal(int x, int y, int w, int h, std::string_view textUtf8, Color col, bool bold, UINT align) {
        if (activeD2D) {
            DrawTextD2D(x, y, w, h, textUtf8, col, bold, align);
            return;
        }
        if (textUtf8.empty() || w <= 0) return;
        std::wstring textW = Utf8ToWide(textUtf8);
        SetBkMode(hdc, TRANSPARENT);
        SetTextColor(hdc, col.ToWin32());
        SelectObject(hdc, bold ? fontBold : fontRegular);
        RECT rc = { x, y, x + w, y + h };
        DrawTextW(hdc, textW.c_str(), -1, &rc, align | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS | DT_NOPREFIX);
    }

    void DrawDimOverlay(Color dimCol) {
        if (activeD2D) {
            DrawRoundRectD2D(0, 0, clientW, clientH, 0, dimCol, dimCol);
            return;
        }
        if (clientW <= 0 || clientH <= 0) return;
        HDC dimDC = GetSolidPixelDC(dimCol);
        BLENDFUNCTION bf = { AC_SRC_OVER, 0, dimCol.a, 0 };
        AlphaBlend(hdc, 0, 0, clientW, clientH, dimDC, 0, 0, 1, 1, bf);
    }

    void ApplyClipRect(const RECT& r) {
        if (activeD2D) {
            ID2D1RenderTarget* rt = ActiveD2DTarget();
            if (rt) {
                rt->PushAxisAlignedClip(
                    D2D1::RectF(static_cast<float>(r.left), static_cast<float>(r.top),
                                static_cast<float>(r.right), static_cast<float>(r.bottom)),
                    D2D1_ANTIALIAS_MODE_ALIASED
                );
            }
            return;
        }
        if (!hdc) return;
        SaveDC(hdc);
        IntersectClipRect(hdc, r.left, r.top, r.right, r.bottom);
    }

    void RemoveClipRect() {
        if (activeD2D) {
            ID2D1RenderTarget* rt = ActiveD2DTarget();
            if (rt) rt->PopAxisAlignedClip();
            return;
        }
        if (hdc) RestoreDC(hdc, -1);
    }

    void PushClipLogical(int x, int y, int w, int h) {
        RECT r = { x, y, x + w, y + h };
        if (!clipStack.empty()) {
            const RECT& prev = clipStack.back();
            r.left   = std::max(r.left, prev.left);
            r.top    = std::max(r.top, prev.top);
            r.right  = std::max(r.left, std::min(r.right, prev.right));
            r.bottom = std::max(r.top, std::min(r.bottom, prev.bottom));
        }
        clipStack.push_back(r);
    }

    void PopClipLogical() {
        if (!clipStack.empty()) clipStack.pop_back();
    }

    void PushClip(int x, int y, int w, int h) {
        PushClipLogical(x, y, w, h);
        ApplyClipRect(clipStack.back());
    }

    void PopClip() {
        if (clipStack.empty()) return;
        clipStack.pop_back();
        RemoveClipRect();
    }

    static void EnableDPIAwareness() {
        HMODULE user32 = GetModuleHandleW(L"user32.dll");
        if (user32) {
            using SetProcessDpiAwarenessContextFn = BOOL(WINAPI*)(HANDLE);
            auto fn = reinterpret_cast<SetProcessDpiAwarenessContextFn>(
                reinterpret_cast<void*>(GetProcAddress(user32, "SetProcessDpiAwarenessContext")));
            if (fn) { fn(reinterpret_cast<HANDLE>(-4)); return; }
        }
        SetProcessDPIAware();
    }

    static float GetSystemDpiScale() {
        HDC hdc = GetDC(nullptr);
        int dpi = GetDeviceCaps(hdc, LOGPIXELSX);
        ReleaseDC(nullptr, hdc);
        return static_cast<float>(dpi) / 96.0f;
    }

    static LRESULT CALLBACK StaticWndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
        Context* ctx = nullptr;
        if (msg == WM_NCCREATE) {
            CREATESTRUCT* cs = reinterpret_cast<CREATESTRUCT*>(lParam);
            ctx = reinterpret_cast<Context*>(cs->lpCreateParams);
            SetWindowLongPtrW(hWnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(ctx));
        } else {
            ctx = reinterpret_cast<Context*>(GetWindowLongPtrW(hWnd, GWLP_USERDATA));
        }
        if (ctx) return ctx->WndProc(hWnd, msg, wParam, lParam);
        return DefWindowProcW(hWnd, msg, wParam, lParam);
    }

    LRESULT WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
        switch (msg) {
            case WM_ERASEBKGND:
                return 1;

            case WM_DPICHANGED: {
                UINT newDpi = HIWORD(wParam);
                dpiScale = (newDpi > 0) ? (newDpi / 96.0f) : 1.0f;
                if (activeD2D) RebuildDWriteFormats();
                else RebuildGdiFonts();

                RECT* suggested = reinterpret_cast<RECT*>(lParam);
                if (suggested) {
                    SetWindowPos(hWnd, nullptr, suggested->left, suggested->top,
                                 suggested->right - suggested->left,
                                 suggested->bottom - suggested->top,
                                 SWP_NOZORDER | SWP_NOACTIVATE);
                }
                RequestRedraw(true);
                return 0;
            }

            case WM_GETMINMAXINFO: {
                MINMAXINFO* mmi = reinterpret_cast<MINMAXINFO*>(lParam);
                mmi->ptMinTrackSize.x = S(minW);
                mmi->ptMinTrackSize.y = S(minH);
                return 0;
            }

            case WM_SIZE:
                clientW = LOWORD(lParam);
                clientH = HIWORD(lParam);
                if (activeD2D && d2dHwndTarget && clientW > 0 && clientH > 0) {
                    d2dHwndTarget->Resize(D2D1::SizeU(clientW, clientH));
                    d2dHwndTarget->SetDpi(96.0f, 96.0f);
                    d2dHwndTarget->SetTextAntialiasMode(D2D1_TEXT_ANTIALIAS_MODE_CLEARTYPE);
                    d2dHwndTarget->SetAntialiasMode(D2D1_ANTIALIAS_MODE_PER_PRIMITIVE);
                }
                RequestRedraw(true);
                return 0;

            case WM_TIMER:
                if (wParam == 1) {
                    RequestRedraw(true);
                } else if (wParam == 2 && onTimer) {
                    onTimer();
                    RequestRedraw(true);
                }
                return 0;

            case WM_DROPFILES: {
                HDROP hDrop = reinterpret_cast<HDROP>(wParam);
                UINT count = DragQueryFileW(hDrop, 0xFFFFFFFF, nullptr, 0);
                for (UINT i = 0; i < count; ++i) {
                    UINT len = DragQueryFileW(hDrop, i, nullptr, 0);
                    if (len > 0 && onFileDrop) {
                        std::wstring path(len + 1, L'\0');
                        if (DragQueryFileW(hDrop, i, path.data(), len + 1) > 0) {
                            onFileDrop(WideToUtf8(path.c_str()));
                        }
                    }
                }
                DragFinish(hDrop);
                RequestRedraw(true);
                return 0;
            }

            case WM_MOUSEMOVE: {
                POINT pt = { static_cast<short>(LOWORD(lParam)), static_cast<short>(HIWORD(lParam)) };
                if (pt.x == mousePos.x && pt.y == mousePos.y) return 0;
                mousePos = pt;

                if (!trackingMouse) {
                    TRACKMOUSEEVENT tme = { sizeof(tme), TME_LEAVE, hWnd, 0 };
                    TrackMouseEvent(&tme);
                    trackingMouse = true;
                }

                int currentHover = GetHoveredRectIndex(mousePos);
                if (currentHover != lastHoveredIndex || activeDragId != 0 || openComboId != 0 || !pendingTooltipText.empty()) {
                    lastHoveredIndex = currentHover;
                    RequestRedraw(false);
                }
                return 0;
            }

            case WM_MOUSELEAVE:
                trackingMouse = false;
                mousePos = { -1, -1 };
                if (lastHoveredIndex != -1) {
                    lastHoveredIndex = -1;
                    RequestRedraw(true);
                }
                return 0;

            case WM_MOUSEWHEEL: {
                pendingWheelDelta += static_cast<float>(GET_WHEEL_DELTA_WPARAM(wParam)) / static_cast<float>(WHEEL_DELTA);
                RequestRedraw(true);
                return 0;
            }

            case WM_LBUTTONDOWN:
                mouseDown = true;
                mouseClicked = true;
                SetCapture(hWnd);
                RequestRedraw(true);
                return 0;

            case WM_LBUTTONUP:
                mouseDown = false;
                activeDragId = 0;
                ReleaseCapture();
                RequestRedraw(true);
                return 0;

            case WM_LBUTTONDBLCLK:
                mouseDoubleClicked = true;
                mouseClicked = true;
                RequestRedraw(true);
                return 0;

            case WM_RBUTTONDOWN:
                rightMouseClicked = true;
                RequestRedraw(true);
                return 0;

            case WM_CHAR:
                if (focusedInputId != 0) {
                    pendingChars.push_back(static_cast<wchar_t>(wParam));
                    RequestRedraw(true);
                    return 0;
                }
                break;

            case WM_KEYDOWN:
            case WM_SYSKEYDOWN:
                if (wParam < keyDown.size()) {
                    if (!keyDown.at(wParam)) keyPressed.at(wParam) = true;
                    keyDown.at(wParam) = true;
                }
                if (focusedInputId != 0) {
                    pendingKeys.push_back(static_cast<UINT>(wParam));
                    RequestRedraw(true);
                    return 0;
                }
                if (openComboId != 0 && wParam == VK_ESCAPE) {
                    openComboId = 0;
                    RequestRedraw(true);
                    return 0;
                }
                break;

            case WM_KEYUP:
            case WM_SYSKEYUP:
                if (wParam < keyDown.size()) {
                    keyDown.at(wParam) = false;
                }
                break;

            case WM_KILLFOCUS:
                mouseDown = false;
                activeDragId = 0;
                focusedInputId = 0;
                openComboId = 0;
                mousePos = { -1, -1 };
                lastHoveredIndex = -1;
                keyDown.fill(false);
                keyPressed.fill(false);
                RequestRedraw(true);
                return 0;

            case WM_PAINT: {
                PAINTSTRUCT ps;
                HDC realDC = BeginPaint(hWnd, &ps);
                RECT rc;
                GetClientRect(hWnd, &rc);
                clientW = rc.right - rc.left;
                clientH = rc.bottom - rc.top;

                if (clientW > 0 && clientH > 0) {
                    if (activeD2D && d2dHwndTarget) {
                        d2dHwndTarget->BeginDraw();
                        d2dHwndTarget->SetTransform(D2D1::Matrix3x2F::Identity());
                        BeginFrameState();
                        DrawGlassBackdrop(clientW, clientH);
                        if (renderCallback) renderCallback(*this);
                        EndFrameState();
                        HRESULT hr = d2dHwndTarget->EndDraw();
                        if (hr == D2DERR_RECREATE_TARGET || FAILED(hr)) {
                            CleanupResources();
                            InitGraphicsBackend();
                            if (!activeD2D) {
                                RequestRedraw(true);
                            }
                        }
                        if (pendingAutoResizeH > 0 && hwnd) {
                            int targetH = pendingAutoResizeH;
                            pendingAutoResizeH = 0;
                            RECT rcWin{};
                            GetWindowRect(hwnd, &rcWin);
                            SetWindowPos(hwnd, nullptr, 0, 0, rcWin.right - rcWin.left, targetH,
                                         SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);
                        }
                    } else {
                        EnsureBackBuffer(realDC, clientW, clientH);
                        hdc = backDC;
                        BeginFrameState();
                        DrawGlassBackdrop(clientW, clientH);
                        if (renderCallback) renderCallback(*this);
                        EndFrameState();
                        BitBlt(realDC, 0, 0, clientW, clientH, backDC, 0, 0, SRCCOPY);
                    }

                    if (pendingBackendSwitch) {
                        pendingBackendSwitch = false;
                        preferD2D = pendingWantD2D;
                        CleanupResources();
                        InitGraphicsBackend();
                        RequestRedraw(true);
                    }

                    UINT nextDelayMs = GetNextFrameDelayMs();
                    if (nextDelayMs > 0) {
                        if (!animTimerRunning || currentTimerIntervalMs != nextDelayMs) {
                            SetTimer(hWnd, 1, nextDelayMs, nullptr);
                            animTimerRunning = true;
                            currentTimerIntervalMs = nextDelayMs;
                        }
                    } else if (animTimerRunning) {
                        KillTimer(hWnd, 1);
                        animTimerRunning = false;
                        currentTimerIntervalMs = 0;
                        lastFrameTime = 0;
                    }
                }

                EndPaint(hWnd, &ps);
                return 0;
            }

            case WM_DESTROY:
                if (animTimerRunning) {
                    KillTimer(hWnd, 1);
                    animTimerRunning = false;
                    currentTimerIntervalMs = 0;
                }
                PostQuitMessage(0);
                return 0;
        }
        return DefWindowProcW(hWnd, msg, wParam, lParam);
    }
};

} // namespace KiraThorneUI
namespace KTUI = KiraThorneUI;