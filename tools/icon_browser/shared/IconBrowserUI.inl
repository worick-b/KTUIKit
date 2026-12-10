#pragma once

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstddef>
#include <type_traits>
#include <utility>

namespace IconBrowser::Detail {

struct LayoutMetrics {
    static constexpr int kThemeBtnWidthDp     = 145;
    static constexpr int kThemeBtnHeightDp    = 34;
    static constexpr int kBadgeWidthDp        = 120;
    static constexpr int kSectionSpacingDp    = 6;
    static constexpr float kBottomMarginDp    = 10.0f;
    static constexpr int kMinChildHeightDp    = 120;
    static constexpr int kDesktopBreakpointDp = 560;
    static constexpr int kColsDesktop         = 4;
    static constexpr int kColsMobile          = 2;
    static constexpr int kIconBtnHeightDp     = 44;
    static constexpr int kMinVisibleRows      = 18;
    static constexpr int kRowBuffer           = 6;
};

template <typename T, typename = void>
struct HasSafeArea : std::false_type {};

template <typename T>
struct HasSafeArea<
    T,
    std::void_t<decltype(std::declval<T>().safeAreaTop), decltype(std::declval<T>().safeAreaBottom)>
> : std::true_type {};

template <typename UiContext>
[[nodiscard]] inline int GetSafeAreaTopPx(const UiContext& ui) noexcept {
    if constexpr (HasSafeArea<UiContext>::value) {
        return ui.safeAreaTop;
    } else {
        (void)ui;
        return 0;
    }
}

template <typename UiContext>
[[nodiscard]] inline int GetSafeAreaBottomPx(const UiContext& ui) noexcept {
    if constexpr (HasSafeArea<UiContext>::value) {
        return ui.safeAreaBottom;
    } else {
        (void)ui;
        return 0;
    }
}

struct CaseInsensitiveEqual {
    [[nodiscard]] bool operator()(char a, char b) const noexcept {
        const auto ua = static_cast<unsigned char>(a);
        const auto ub = static_cast<unsigned char>(b);
        return std::tolower(ua) == std::tolower(ub);
    }
};

[[nodiscard]] inline float SafeDpiScale(float dpiScale) noexcept {
    return (dpiScale > 0.01f) ? dpiScale : 1.0f;
}

[[nodiscard]] inline int PxToDp(float px, float dpiScale) noexcept {
    return static_cast<int>(px / SafeDpiScale(dpiScale));
}

template <typename UiContext>
[[nodiscard]] inline std::string FormatIconLabel(std::string_view iconUtf8, std::string_view text) {
    if constexpr (HasSafeArea<UiContext>::value) {
        std::string out;
        out.reserve(iconUtf8.size() + 2 + text.size());
        out.append(iconUtf8);
        out.append("  ");
        out.append(text);
        return out;
    } else {
        (void)iconUtf8;
        return std::string(text);
    }
}

[[nodiscard]] inline bool ContainsIgnoreCase(std::string_view haystack, std::string_view needle) {
    if (needle.empty()) {
        return true;
    }
    const auto it = std::search(
        haystack.begin(), haystack.end(),
        needle.begin(), needle.end(),
        CaseInsensitiveEqual{}
    );
    return it != haystack.end();
}

} // namespace IconBrowser::Detail

namespace IconBrowser {

inline void App::SetCallbacks(PlatformCallbacks callbacks) {
    callbacks_ = std::move(callbacks);
}

inline void App::UpdateFilteredIcons() {
    if (searchQuery_ == lastQuery_) {
        return;
    }
    lastQuery_ = searchQuery_;
    filtered_.clear();
    filtered_.reserve(KTUI_Icons::kAllIcons.size());

    for (const auto& item : KTUI_Icons::kAllIcons) {
        if (Detail::ContainsIgnoreCase(item.name, searchQuery_)) {
            filtered_.push_back(&item);
        }
    }
}

template <typename UiContext>
void App::RenderIconGrid(UiContext& ui, int gridTopPx, int availHeightPx) {
    using Metrics = Detail::LayoutMetrics;

    if (filtered_.empty()) {
        std::string emptyMsg = "Nenhum ícone encontrado para \"";
        emptyMsg.append(searchQuery_);
        emptyMsg.push_back('"');
        ui.TextColored(ui.style.textDim, emptyMsg);
        return;
    }

    const float scale = Detail::SafeDpiScale(ui.dpiScale);
    const int availW_dp = Detail::PxToDp(ui.GetAvailWidth(), scale);
    const int cols = (availW_dp >= Metrics::kDesktopBreakpointDp)
        ? Metrics::kColsDesktop
        : Metrics::kColsMobile;

    const int spacing_dp = ui.style.itemSpacingY;
    const float rowStepFloat = static_cast<float>(Metrics::kIconBtnHeightDp + spacing_dp) * scale;
    const int rowStepPx = std::max(1, static_cast<int>(std::round(rowStepFloat)));

    const int totalItems = static_cast<int>(filtered_.size());
    const int totalRows = (totalItems + cols - 1) / cols;

    const int hiddenTopPx = std::max(0, gridTopPx - ui.GetCursorY());
    const int firstVisibleRow = std::max(0, (hiddenTopPx / rowStepPx) - 1);
    const int visibleRowsCount = std::max(
        Metrics::kMinVisibleRows,
        (availHeightPx / rowStepPx) + Metrics::kRowBuffer
    );
    const int lastVisibleRow = std::min(totalRows, firstVisibleRow + visibleRowsCount);

    if (firstVisibleRow > 0) {
        ui.Spacing(Detail::PxToDp(static_cast<float>(firstVisibleRow * rowStepPx), scale));
    }

    rowLabels_.reserve(static_cast<std::size_t>(cols));

    for (int row = firstVisibleRow; row < lastVisibleRow; ++row) {
        auto rowScope = ui.ID(row);
        rowLabels_.clear();

        const int startIdx = row * cols;
        const int countInRow = std::min(cols, totalItems - startIdx);

        for (int c = 0; c < countInRow; ++c) {
            const auto* icon = *(filtered_.begin() + (startIdx + c));
            rowLabels_.push_back(Detail::FormatIconLabel<UiContext>(icon->utf8, icon->name));
        }

        const int clickedCol = ui.ButtonRow(rowLabels_, Metrics::kIconBtnHeightDp);
        if (clickedCol >= 0 && clickedCol < countInRow) {
            const auto* chosen = *(filtered_.begin() + (startIdx + clickedCol));
            std::string code = "KTUI_Icons::";
            code.append(chosen->name);

            if (callbacks_.onCopyClipboard) {
                callbacks_.onCopyClipboard(code);
            }
            if (callbacks_.onShowKeyboard) {
                callbacks_.onShowKeyboard(false);
            }
            ui.Toast("Copiado: " + code, ui.style.success);
        }
    }

    const int remainingRows = std::max(0, totalRows - lastVisibleRow);
    if (remainingRows > 0) {
        ui.Spacing(Detail::PxToDp(static_cast<float>(remainingRows * rowStepPx), scale));
    }
}

template <typename UiContext>
void App::Render(UiContext& ui, int viewportWidthPx, int viewportHeightPx) {
    (void)viewportWidthPx;
    using Metrics = Detail::LayoutMetrics;

    const float scale = Detail::SafeDpiScale(ui.dpiScale);
    const int safeTopPx = Detail::GetSafeAreaTopPx(ui);
    if (safeTopPx > 0) {
        const int topDp = Detail::PxToDp(static_cast<float>(safeTopPx), scale);
        if (topDp > 0) {
            ui.Spacing(topDp);
        }
    }

    ui.ThemeSwitcherButton(Metrics::kThemeBtnWidthDp, Metrics::kThemeBtnHeightDp);
    ui.SameLineRight(Metrics::kBadgeWidthDp);
    ui.Badge(std::to_string(filtered_.size()) + " icons", ui.style.accent);
    ui.Spacing(Metrics::kSectionSpacingDp);

    ui.InputText("search_box", searchQuery_, "Buscar ícone (ex: Play, Gamepad, Save)...");
    UpdateFilteredIcons();
    ui.Spacing(Metrics::kSectionSpacingDp);

    const int gridTopPx = ui.GetCursorY();
    const int marginPx = static_cast<int>(Metrics::kBottomMarginDp * scale);
    const int safeBottomPx = Detail::GetSafeAreaBottomPx(ui);
    const int availHeightPx = viewportHeightPx - gridTopPx - safeBottomPx - marginPx;
    const int childHeightDp = std::max(
        Metrics::kMinChildHeightDp,
        Detail::PxToDp(static_cast<float>(availHeightPx), scale)
    );
    const std::string childId = "grid_view_" + std::to_string(filtered_.size());

    if (auto child = ui.Child(childId, -1, childHeightDp, true)) {
        RenderIconGrid(ui, gridTopPx, availHeightPx);
    }
}

} // namespace IconBrowser
