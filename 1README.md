<div align="center">
  <img src="assets/kira-crest.png" alt="Kira Thorne Crest" width="140" />
  <h1>KiraUI</h1>
  <p><em>"Long black hair, blue eyes, tan skin — very few live to tell the tale."</em></p>
  <p><strong>A UI Sexy Model.</strong> Ultra-lightweight &amp; Crisp typography — Immediate-Mode GUI library for Windows and Android with Modern C++17.</p>
</div>

---

### 🗡️ Who is Kira Thorne?
**Kira Thorne** é a inspiração da arquitetura: **impactante na superfície, implacável por dentro.** Uma biblioteca de interface gráfica leve em C++17 sem dependências pesadas, com suporte a Direct2D/OpenGL ES e fallback automático para Win32 GDI.

---

## ✨ Features Principais

* **Single-Header & Zero Dependencies:** Basta incluir o cabeçalho no projeto para compilar.
* **Hybrid Runtime Backend (Windows):** Carrega Direct2D + DirectWrite dinamicamente via `LoadLibraryW` com fallback automático para Win32 GDI.
* **Frosted Glass & Layouts Responsivos:** Painéis em estilo "vidro fumado" com suporte a quebra de linha em cache (`WrapTextCached`) e alinhamentos adaptativos (`ButtonRow`, `SameLineWrap`).
* **Temas e Persistência:** Temas pré-definidos (`KiraThorne`, `CrimsonGold`, `CyberPurple`, `VelvetRose`, `LightClean`) com sincronização e persistência opcional no Registro do Windows.

---

## 🖥️ Plataformas e Backends

* **Windows (Hybrid):** `KiraUI.h` — Direct2D + DirectWrite com fallback transparente para Win32 GDI.
* **Android:** `KiraUI_Android.h` — OpenGL ES 3.0 + NanoVG (sem dependência de Material Design ou XML).

---

## 🧩 Widgets e Exemplo Rápido

A biblioteca inclui diversos widgets divididos entre Layout/Containers, Inputs/Controles, Navegação/Listas e Feedback/Display.

```cpp
#include "KiraUI.h"

int main() {
    KiraUI::Context ui;
    ui.ApplyTheme(KiraUI::Theme::KiraThorne);
    if (!ui.Create("KiraUI App", 640, 560)) return 1;

    ui.Run([](KiraUI::Context& ctx) {
        if (auto p = ctx.Panel("Hello KiraUI")) {
            ctx.TextWrapped("Runs on Direct2D + DirectWrite automatically, with seamless GDI fallback!");
            if (ctx.Button("Switch Theme")) ctx.CycleTheme();
        }
    });
    return 0;
}
```

*Para visualizar a documentação completa, lista de tabelas de widgets e comandos de compilação MinGW detalhados, consulte a estrutura integral nos arquivos do repositório.*



<div align="center">
  <img src="assets/kira-crest.png" alt="Kira Thorne Crest" width="140" />
  <h1>KiraUI</h1>
  <p><em>"Long black hair, blue eyes, tan skin — very few live to tell the tale."</em></p>
  <p><strong>A UI Sexy Model.</strong> Ultra-lightweight, zero-dependency Immediate-Mode GUI library for Windows & Android with Modern C++17.</p>
</div>

---

### 🗡️ Who is Kira Thorne?
**Kira Thorne** is the spirit behind the architecture: **striking on the surface, ruthless under the hood.** 

Just like its namesake, **KiraUI** strips away heavy runtimes, XML bloat, and external dependencies—leaving only pure, sharp Modern C++17. Whether rendering smoked-glass panels via Direct2D/OpenGL ES or silently falling back to pure Win32 GDI in Safe Mode, it strikes fast, leaves zero footprint, and makes your native apps look dangerously good.

