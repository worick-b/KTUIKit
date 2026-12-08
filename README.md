### *`~Sweet Dreams (Are Made of This)`*

| 🗡️ Who is KiraThorneUI? (`KTUI`) — A UI Sexy Model. |
| :--- |
| Kira Thorne is the spirit behind the architecture: striking on the surface, ruthless under the hood. |
| Just like its namesake, she strips away heavy runtimes, XML bloat, and external dependencies—leaving only pure, sharp Modern C++17. Whether the rendering is Windows, Android, Vulkan, it strikes fast, leaves zero footprint, and makes your native apps look dangerously good. |

## ✨ Features

| Feature | Description |
| :--- | :--- |
| **Single-Header & Zero Dependencies** | *`~I've got to break free, I've fallen in love`* — just drop the header into your project and compile. |
| **Hybrid Runtime Backend (Windows)** | Dynamically loads **Direct2D + DirectWrite** at runtime via `LoadLibraryW` with zero static DLL imports — automatically falling back to pure **Win32 GDI** in Windows PE, Safe Mode, or legacy drivers (plus live switching via `SwitchBackend()`). |
| **Unified Frosted Glass & Living Backdrop** | Smoked-glass panels with specular rim-light borders over an organically drifting ambient orb backdrop — cached at **15 FPS** while keeping UI interactions crisp at **30+ FPS** (Windows & Android). |
| **Cached Word-Wrap & Responsive Layouts** | Automatic text wrapping (`WrapTextCached`) across `TextWrapped`, `InputTextMultiline`, `KeyValue`, and `Panel` headers, paired with `ButtonRow` and `SameLineWrap` for adaptive portrait/landscape layouts. |
| **3D Vertical Gradients** | Subtle top-to-bottom lighting gradients and specular edge highlights on active buttons, tabs, and segmented controls. |
| **Fluent API & RAII Scopes** | Chain layout modifiers (`ui.SameLineWrap(w)`, `ui.SameLine().AlignText().Text(...)`), nest panels, and isolate dynamic list items with `ctx.ID(...)` or `"Label##id"` suffixes. |
| **Zero-Copy HUD Overlays** | Embed directly into existing `IDXGISwapChain1` (DirectX 11 / ReShade compatible), `ID2D1HwndRenderTarget` (Direct2D), Vulkan instanced pipelines (`UIInstance`), or Android OpenGL ES video pipelines (`BeginHUDFrame`). |
| **Built-in Themes & Auto-Persistence** | Switch entire color schemes in one line (`SilverFang` *[Default]*, `CyberPurple`, `VelvetRose`, `LightGlass`) with optional automatic Windows Registry persistence (`EnableThemePersistence`) and DWM title-bar sync. |
| **Disclaimer** | `A personal project — don't expect a dev master blaster (12" Version)`. |

## 🖥️ Supported Backends

| Platform | Header | Rendering | Details |
| :--- | :--- | :--- | :--- |
| **Windows (Hybrid)** | `KiraThorneUI.h` | Direct2D + DirectWrite *(Auto GDI Fallback)* | Runtime `LoadLibraryW` loading with cached `IDWriteTextLayout` & offscreen `ID2D1BitmapRenderTarget` backdrop — falls back seamlessly to pure Win32 GDI on WinPE / Safe Mode with zero extra linker flags. |
| **Android** | `KiraThorneUI_Android.h` | OpenGL ES 3.0 + NanoVG | Zero Material Design, zero XML bloat, ~30 FPS throttled redraws & `LoadIconFontFromMemory` (`KiraThorneIcons.h`). |
| **Vulkan (HUD)** | `KiraThorneUI_VK.h` | Vulkan 64-byte Instanced Quads | Zero-overhead overlay draw-list (`UIInstance`) with GDI bitmap font atlas builder (`KiraThorneUI_FontGDI.h`). |

## 🧩 Included Widgets

| Category | Available Widgets |
| :--- | :--- |
| **Layout & Containers** | `Panel` *(RAII, nestable, auto-wrapping title)*, `Child` *(scrollable)*, `Modal` *(RAII)*, `ID` / `PushID` *(RAII)*, `Columns`, `SameLine`, `SameLineRight`, `SameLineWrap` *(auto-wrap)*, `Separator`, `SeparatorText` |
| **Inputs & Controls** | `Button`, `ButtonRow` *(responsive)*, `ToggleButton`, `IconButton`, `ThemeSwitcherButton`, `Checkbox`, `ToggleSwitch`, `SliderFloat`, `SliderInt`, `InputText`, `InputTextMultiline` *(auto-wrap + scroll)*, `InputTextReadOnly`, `Combo` |
| **Navigation & Lists** | `TabBar`, `SegmentedControl`, `SelectableRow` |
| **Feedback & Display** | `Text`, `TextColored`, `TextWrapped` *(cached)*, `Badge`, `KeyValue` *(auto-wrap)*, `ProgressBar`, `Spinner`, `Toast`, `Tooltip` |

## 🚀 Quick Start & Compilation
<details open>
<summary><b>Windows — Single-Command MinGW Compilation (D2D + GDI Fallback)</b></summary>

```cpp
#include "KiraThorneUI.h"

int main() {
    KTUI::Context ui;
    ui.ApplyTheme(KTUI::Theme::SilverFang);
    if (!ui.Create("KiraThorneUI App", 640, 560)) return 1;

    ui.Run([](KTUI::Context& ctx) {
        if (auto p = ctx.Panel("Hello KiraThorneUI")) {
            ctx.TextWrapped("Runs on Direct2D + DirectWrite automatically, with seamless GDI fallback!");
            if (ctx.Button("Switch Theme")) ctx.CycleTheme();
        }
    });
    return 0;
}
```

**Single Build Command (No `-ld2d1` or `-ldwrite` needed):**
```bash
g++ -Os -std=c++17 -Iinclude KiraThorneUI_Demo.cpp -o KiraThorneUI_Demo.exe -lgdi32 -lmsimg32 -ldwmapi -lshell32 -ladvapi32 -lcomctl32 -mwindows -static -s
```
</details>

<details>
<summary><b>Android — OpenGL ES 3.0 + NanoVG Header Example</b></summary>

```cpp
#include "KiraThorneUI_Android.h"
#include "KiraThorneIcons.h" // Optional vector icon font (KTIcons::*)
```
</details>

<details>
<summary><b>Vulkan — Instanced HUD Overlay Example</b></summary>

```cpp
#include "KiraThorneUI_VK.h"
#include "KiraThorneUI_FontGDI.h" // Optional GDI R8 glyph atlas generator
```
</details>

## 🗺️ Roadmap
- [x] Windows Hybrid Direct2D + DirectWrite backend with automatic Win32 GDI runtime fallback & 15 FPS cached backdrop
- [x] Fluent API, cached word-wrap (`WrapTextCached`), responsive `ButtonRow` / `SameLineWrap`, RAII scopes, and 25+ core widgets (100% C-array free)
- [x] Zero-copy DXGI SwapChain & D2D HUD overlay mode
- [x] Android Backend powered by OpenGL ES 3.0 + NanoVG (`stb_truetype` & `stb_image`)
- [x] Vulkan Instanced HUD overlay backend (`KiraThorneUI_VK.h`)
- [x] Unified themes (`SilverFang`, `CyberPurple`, `VelvetRose`, `LightGlass`) with Windows Registry persistence & DWM title-bar sync
- [ ] Screenshot gallery & theme showcase
