#pragma once

#include "showroom_context.hpp"
#include "guikit/backend/i_canvas.hpp"
#include "guikit/display/canvas_widget.hpp"
#include "guikit/input/viewport_input.hpp"
#include "guikit/style/style_painter.hpp"
#include "guikit/surfaces/header_bar.hpp"
#include "keel/keel.h"
#include "keel/math.h"

namespace guikit::showroom {

namespace detail {

inline void RenderDotGridBackdrop(
    guikit::ICanvas& canvas,
    const guikit::Rect& r,
    const guikit::UiTheme& theme,
    guikit::Rect opaqueOcclusion = {}
) noexcept {
    if (r.w <= 1.0f || r.h <= 1.0f) return;

    const bool isLight = (theme.mode == guikit::ThemeMode::Light);

    // Subtle studio dot-grid pattern (`backdropBox` already fills `r` with the exact backdrop color;
    // skip dots hidden underneath an opaque preview window/device/artboard interior).
    constexpr keel::f32 scale = 1.0f;
    const keel::f32 step = keel::round(18.0f * scale);
    const keel::f32 dotSize = keel::max(1.5f, keel::round(1.5f * scale));
    const guikit::Color dotColor = isLight
        ? guikit::Color(100, 116, 139, 46)
        : guikit::Color(148, 163, 184, 30);

    const bool hasOcc = (opaqueOcclusion.w > 4.0f && opaqueOcclusion.h > 4.0f);
    const keel::f32 occX0 = opaqueOcclusion.x;
    const keel::f32 occY0 = opaqueOcclusion.y;
    const keel::f32 occX1 = opaqueOcclusion.Right();
    const keel::f32 occY1 = opaqueOcclusion.Bottom();

    const keel::f32 startX = keel::floor(r.x + step * 0.5f);
    const keel::f32 startY = keel::floor(r.y + step * 0.5f);
    const keel::f32 endX = r.Right() - 2.0f;
    const keel::f32 endY = r.Bottom() - 2.0f;
    for (keel::f32 y = startY; y < endY; y += step) {
        const bool yInsideOcc = hasOcc && (y >= occY0) && ((y + dotSize) <= occY1);
        for (keel::f32 x = startX; x < endX; x += step) {
            if (yInsideOcc && x >= occX0 && (x + dotSize) <= occX1) {
                continue;
            }
            canvas.DrawRect(guikit::Rect(x, y, dotSize, dotSize), dotColor);
        }
    }

    // Top & left recessed inner shadow
    const guikit::Color shadowCol = isLight
        ? guikit::Color(15, 23, 42, 20)
        : guikit::Color(0, 0, 0, 95);
    canvas.DrawRect(guikit::Rect(r.x, r.y, r.w, 2.0f * scale), shadowCol);
    canvas.DrawRect(guikit::Rect(r.x, r.y, 2.0f * scale, r.h), shadowCol);
}

inline void RenderBackdropHudBadge(
    guikit::ICanvas& canvas,
    const guikit::Rect& r,
    const guikit::UiTheme& theme,
    keel::StringRef hudText,
    guikit::Vec2 scrollContent
) noexcept {
    if (hudText.empty()) return;
    if (r.w <= 160.0f || r.h <= 60.0f) return;

    constexpr keel::f32 s = 1.0f;
    const keel::f32 fontSize = keel::round(11.0f * s);
    const guikit::Vec2 textSz = canvas.MeasureText(hudText, fontSize);
    const keel::f32 padX = 9.0f * s;
    const keel::f32 padY = 4.0f * s;
    const keel::f32 pillW = textSz.x + padX * 2.0f;
    const keel::f32 pillH = keel::max(fontSize + padY * 2.0f, 20.0f * s);
    const keel::f32 extraRight = (scrollContent.y > r.h + 0.5f) ? (10.0f * s) : 0.0f;
    const keel::f32 extraBottom = (scrollContent.x > r.w + 0.5f) ? (10.0f * s) : 0.0f;
    const keel::f32 pillX = r.Right() - pillW - 10.0f * s - extraRight;
    const keel::f32 pillY = r.Bottom() - pillH - 8.0f * s - extraBottom;

    const bool isLight = (theme.mode == guikit::ThemeMode::Light);
    const guikit::Color pillBg = isLight
        ? guikit::Color(248, 250, 252, 220)
        : guikit::Color(15, 23, 42, 215);
    const guikit::Color pillBorder = isLight
        ? guikit::Color(148, 163, 184, 150)
        : guikit::Color(51, 65, 85, 180);
    const guikit::Color pillFg = isLight
        ? guikit::Color(71, 85, 105, 240)
        : guikit::Color(148, 163, 184, 235);

    canvas.DrawRoundRect(guikit::Rect(pillX, pillY, pillW, pillH), pillH * 0.5f, pillBg, pillBorder, 1.0f);
    canvas.DrawText(hudText, {pillX + padX, pillY + (pillH - textSz.y) * 0.5f}, fontSize, pillFg);
}

struct PreviewHeaderHeightState {
    keel::f32 heightLogical{0.0f};
};

struct PreviewBackdropLayoutState {
    keel::f32 lastW{0.0f};
    keel::f32 lastH{0.0f};
};

inline void RenderWindowResizeGrip(
    guikit::ICanvas& canvas,
    const guikit::Rect& r,
    const guikit::UiTheme& theme,
    bool highlighted
) noexcept {
    if (r.w <= 20.0f || r.h <= 20.0f) return;

    // Subtle diagonal resize grip lines in the bottom-right corner of the window frame
    constexpr keel::f32 s = 1.0f;
    const guikit::Color gripCol = highlighted
        ? theme.GetVariant(guikit::UiVariant::Primary).bg
        : theme.palette.textSecondary.WithAlphaF(0.55f);
    const keel::f32 bx = r.Right() - 4.0f * s;
    const keel::f32 by = r.Bottom() - 4.0f * s;
    for (keel::i32 i = 0; i < 3; ++i) {
        const keel::f32 span = (3.5f + keel::as<keel::f32>(i) * 3.5f) * s;
        canvas.DrawLine({bx - span, by}, {bx, by - span}, gripCol, keel::max(1.0f, 1.2f * s));
    }
}

template <bool IsPhone>
inline void RenderDeviceChassisButtons(guikit::ICanvas& canvas, const guikit::Rect& r, const guikit::UiTheme& /*theme*/) noexcept {
    if (r.w <= 40.0f || r.h <= 40.0f) return;

    constexpr keel::f32 s = 1.0f;
    const guikit::Color btnCol(71, 85, 105, 255);
    const keel::f32 btnThickness = keel::max(1.5f, keel::round(2.5f * s));

    if (r.h >= r.w) {
        // Portrait orientation: volume rockers on left edge, power button on right edge
        const keel::f32 yBase = r.y + keel::min(r.h * 0.20f, 84.0f * s);
        canvas.DrawRoundRect(guikit::Rect(r.x - btnThickness, yBase, btnThickness, 22.0f * s), 1.5f * s, btnCol);
        canvas.DrawRoundRect(guikit::Rect(r.x - btnThickness, yBase + 32.0f * s, btnThickness, 36.0f * s), 1.5f * s, btnCol);
        canvas.DrawRoundRect(guikit::Rect(r.x - btnThickness, yBase + 74.0f * s, btnThickness, 36.0f * s), 1.5f * s, btnCol);
        canvas.DrawRoundRect(guikit::Rect(r.Right(), yBase + 42.0f * s, btnThickness, 52.0f * s), 1.5f * s, btnCol);
    } else {
        // Landscape orientation: buttons on top edge
        const keel::f32 xBase = r.x + keel::min(r.w * 0.18f, 90.0f * s);
        canvas.DrawRoundRect(guikit::Rect(xBase, r.y - btnThickness, 34.0f * s, btnThickness), 1.5f * s, btnCol);
        canvas.DrawRoundRect(guikit::Rect(xBase + 42.0f * s, r.y - btnThickness, 34.0f * s, btnThickness), 1.5f * s, btnCol);
    }

    // Tablet front-facing camera is embedded inside the outer hardware bezel (not inside the LCD screen)
    if constexpr (!IsPhone) {
        const keel::f32 bezelT = 10.0f * s;
        const keel::f32 camD = keel::max(3.5f, 5.2f * s);
        const keel::f32 coreD = keel::max(1.8f, 2.4f * s);
        const keel::f32 cx = r.Center().x;
        const keel::f32 cy = r.y + bezelT * 0.5f;
        canvas.DrawRoundRect(
            guikit::Rect(cx - camD * 0.5f, cy - camD * 0.5f, camD, camD),
            camD * 0.5f,
            guikit::Color(6, 10, 18, 255),
            guikit::Color(51, 65, 85, 180),
            0.75f
        );
        canvas.DrawRoundRect(
            guikit::Rect(cx - coreD * 0.5f, cy - coreD * 0.5f, coreD, coreD),
            coreD * 0.5f,
            guikit::Color(30, 58, 138, 170)
        );
    }
}

inline void RenderPhoneDynamicIsland(guikit::ICanvas& canvas, const guikit::Rect& r, const guikit::UiTheme& /*theme*/) noexcept {
    if (r.w <= 40.0f || r.h <= 40.0f) return;

    constexpr keel::f32 s = 1.0f;
    const guikit::Color pillFill(4, 6, 11, 255);
    const guikit::Color pillStroke(30, 41, 59, 135);
    const guikit::Color lensHousing(13, 18, 28, 255);
    const guikit::Color lensGlass(23, 37, 84, 195);
    const guikit::Color lensGlint(147, 197, 253, 135);
    const guikit::Color sensorDot(12, 16, 24, 255);

    if (r.h >= r.w) {
        // Portrait: horizontal Dynamic Island at top-center of the screen
        const keel::f32 pillW = keel::min(r.w * 0.31f, 92.0f * s);
        const keel::f32 pillH = 22.0f * s;
        const keel::f32 pillX = r.Center().x - pillW * 0.5f;
        const keel::f32 pillY = r.y + 7.0f * s;
        const keel::f32 cy = pillY + pillH * 0.5f;

        canvas.DrawRoundRect(guikit::Rect(pillX, pillY, pillW, pillH), pillH * 0.5f, pillFill, pillStroke, 0.75f);

        // Subtle left FaceID infrared sensor housing
        const keel::f32 senD = 6.5f * s;
        canvas.DrawRoundRect(guikit::Rect(pillX + 7.5f * s, cy - senD * 0.5f, senD, senD), senD * 0.5f, sensorDot);

        // Right sapphire camera lens + inner glass + tiny specular reflection
        const keel::f32 lensD = 8.5f * s;
        const keel::f32 coreD = 4.2f * s;
        const keel::f32 glintD = keel::max(1.2f, 1.6f * s);
        const keel::f32 lx = pillX + pillW - 6.5f * s - lensD * 0.5f;
        canvas.DrawRoundRect(guikit::Rect(lx - lensD * 0.5f, cy - lensD * 0.5f, lensD, lensD), lensD * 0.5f, lensHousing);
        canvas.DrawRoundRect(guikit::Rect(lx - coreD * 0.5f, cy - coreD * 0.5f, coreD, coreD), coreD * 0.5f, lensGlass);
        canvas.DrawRoundRect(guikit::Rect(lx - coreD * 0.30f, cy - coreD * 0.30f, glintD, glintD), glintD * 0.5f, lensGlint);
    } else {
        // Landscape (90 deg CCW): vertical Dynamic Island on the physical left edge of the screen
        const keel::f32 pillW = 22.0f * s;
        const keel::f32 pillH = keel::min(r.h * 0.31f, 92.0f * s);
        const keel::f32 pillX = r.x + 7.0f * s;
        const keel::f32 pillY = r.Center().y - pillH * 0.5f;
        const keel::f32 cx = pillX + pillW * 0.5f;

        canvas.DrawRoundRect(guikit::Rect(pillX, pillY, pillW, pillH), pillW * 0.5f, pillFill, pillStroke, 0.75f);

        // Top sapphire camera lens (rotated 90 deg CCW from right side of portrait island)
        const keel::f32 lensD = 8.5f * s;
        const keel::f32 coreD = 4.2f * s;
        const keel::f32 glintD = keel::max(1.2f, 1.6f * s);
        const keel::f32 ly = pillY + 6.5f * s + lensD * 0.5f;
        canvas.DrawRoundRect(guikit::Rect(cx - lensD * 0.5f, ly - lensD * 0.5f, lensD, lensD), lensD * 0.5f, lensHousing);
        canvas.DrawRoundRect(guikit::Rect(cx - coreD * 0.5f, ly - coreD * 0.5f, coreD, coreD), coreD * 0.5f, lensGlass);
        canvas.DrawRoundRect(guikit::Rect(cx - coreD * 0.30f, ly - coreD * 0.30f, glintD, glintD), glintD * 0.5f, lensGlint);

        // Subtle bottom FaceID sensor housing
        const keel::f32 senD = 6.5f * s;
        canvas.DrawRoundRect(guikit::Rect(cx - senD * 0.5f, pillY + pillH - 7.5f * s - senD, senD, senD), senD * 0.5f, sensorDot);
    }
}

template <bool IsPhone>
inline void RenderDeviceStatusSafeArea(guikit::ICanvas& canvas, const guikit::Rect& r, const guikit::UiTheme& theme) noexcept {
    if (r.w <= 40.0f || r.h <= 6.0f) return;

    constexpr keel::f32 s = 1.0f;
    const guikit::Color fg = theme.palette.textPrimary;
    const guikit::Color fgMuted = theme.palette.textSecondary;

    // 1. Left: System Clock ("9:41")
    const keel::f32 fontSize = keel::max(7.0f, keel::round(11.0f * s));
    const keel::f32 textY = r.y + (r.h - fontSize) * 0.5f;
    const keel::f32 edgeInset = IsPhone ? (22.0f * s) : (18.0f * s);
    canvas.DrawText("9:41", {r.x + edgeInset, textY}, fontSize, fg);

    // 2. Right: Cellular Signal Bars + Battery Icon
    const keel::f32 battW = 18.0f * s;
    const keel::f32 battH = 9.0f * s;
    const keel::f32 battX = r.Right() - edgeInset - battW;
    const keel::f32 battY = r.Center().y - battH * 0.5f;
    canvas.DrawRoundRect(guikit::Rect(battX, battY, battW, battH), 2.5f * s, guikit::Color::Transparent(), fgMuted, 1.0f);
    canvas.DrawRect(guikit::Rect(battX + battW + 1.0f * s, r.Center().y - 2.0f * s, 1.5f * s, 4.0f * s), fgMuted);
    canvas.DrawRoundRect(guikit::Rect(battX + 2.0f * s, battY + 2.0f * s, battW - 5.5f * s, battH - 4.0f * s), 1.2f * s, fg);

    // 4-bar cellular signal indicator
    const keel::f32 sigBaseX = battX - 18.0f * s;
    for (keel::i32 i = 0; i < 4; ++i) {
        const keel::f32 bh = (3.0f + keel::as<keel::f32>(i) * 1.8f) * s;
        const keel::f32 bx = sigBaseX + keel::as<keel::f32>(i) * 3.5f * s;
        const keel::f32 by = battY + battH - bh;
        canvas.DrawRect(guikit::Rect(bx, by, 2.2f * s, bh), fg);
    }
}

inline void RenderDeviceHomeIndicatorSafeArea(guikit::ICanvas& canvas, const guikit::Rect& r, const guikit::UiTheme& theme) noexcept {
    if (r.w <= 20.0f || r.h <= 4.0f) return;

    constexpr keel::f32 s = 1.0f;
    const keel::f32 pillW = keel::min(r.w * 0.36f, 114.0f * s);
    const keel::f32 pillH = keel::max(2.0f, keel::round(4.0f * s));
    const keel::f32 pillX = r.Center().x - pillW * 0.5f;
    const keel::f32 pillY = r.Center().y - pillH * 0.5f;
    canvas.DrawRoundRect(
        guikit::Rect(pillX, pillY, pillW, pillH),
        pillH * 0.5f,
        theme.palette.textSecondary.WithAlphaF(0.45f)
    );
}

struct PreviewViewportMetrics {
    PreviewFormFactor formFactor{PreviewFormFactor::Window};
    bool isPhone{false};
    bool isTablet{false};
    bool isDeviceMode{false};
    bool isLandscape{false};
    bool isResizableWindow{false};
    bool useCenteredScrollCanvas{false};
    keel::f32 availPxW{860.0f};
    keel::f32 availPxH{560.0f};
    keel::f32 targetW{860.0f};
    keel::f32 targetH{560.0f};
    keel::f32 effectiveZoom{1.0f};
    keel::f32 relScale{1.0f};
    keel::i32 zoomPct{100};
    guikit::Vec2 scrollContent{0.0f, 0.0f};
    keel::StringRef hudText{};
    keel::u64 backdropHash{0u};
};

inline PreviewViewportMetrics ComputePreviewViewportMetrics(
    guikit::Context& ui,
    ShowroomContext& demoCtx,
    const guikit::ContainerScope& backdropBox,
    PreviewFormFactor formFactor,
    bool useCenteredScrollCanvas
) {
    PreviewViewportMetrics m{};
    m.formFactor = formFactor;
    m.isPhone = (formFactor == PreviewFormFactor::PhonePortrait || formFactor == PreviewFormFactor::PhoneLandscape);
    m.isTablet = (formFactor == PreviewFormFactor::TabletLandscape || formFactor == PreviewFormFactor::TabletPortrait);
    m.isDeviceMode = m.isPhone || m.isTablet;
    m.isLandscape = (formFactor == PreviewFormFactor::TabletLandscape || formFactor == PreviewFormFactor::PhoneLandscape);
    m.isResizableWindow = (formFactor == PreviewFormFactor::Window);
    m.useCenteredScrollCanvas = useCenteredScrollCanvas;

    const guikit::Rect backdropBounds = backdropBox.GetBounds();
    const bool hasBackdropBounds = (backdropBounds.w > 1.0f && backdropBounds.h > 1.0f);
    auto& backdropLayoutState = ui.GetOrCreateState<PreviewBackdropLayoutState>(backdropBox.GetId());
    if (!hasBackdropBounds ||
        keel::abs(backdropBounds.w - backdropLayoutState.lastW) > 0.5f ||
        keel::abs(backdropBounds.h - backdropLayoutState.lastH) > 0.5f) {
        backdropLayoutState.lastW = backdropBounds.w;
        backdropLayoutState.lastH = backdropBounds.h;
        ui.RequestRepaint(1);
    }

    // Sizes here are in the studio chrome's dp. The user's shell zoom is part of the frame factor (the root
    // zoom); the preview below is a container scaled relative to the *display* scale and does not follow it.
    const keel::f32 rootZoom = ui.GetRootZoom();
    const keel::f32 padPx = 36.0f * ui.GetZone()->density;
    m.availPxW = hasBackdropBounds ? keel::max(1.0f, backdropBounds.w - padPx) : 860.0f;
    m.availPxH = hasBackdropBounds ? keel::max(1.0f, backdropBounds.h - padPx) : 560.0f;

    // Hardware device specifications:
    // - Phone (6.3" iPhone 16 Pro class): 375 x 784 dp  |  71.5 x 149.6 mm
    // - Tablet (8.3" iPad mini / Touch Panel class): 540 x 782 dp  |  134.8 x 195.4 mm
    const keel::f32 rawPxPerMm    = (demoCtx.displayPxPerMm > 0.5f) ? demoCtx.displayPxPerMm : (96.0f / 25.4f);
    const keel::f32 pxPerMm       = rawPxPerMm / keel::max(0.1f, ui.GetDisplayScale());
    const keel::f32 basePortraitW = m.isPhone ? 375.0f : 540.0f;
    const keel::f32 basePortraitH = m.isPhone ? 784.0f : 782.0f;
    const keel::f32 baseMmW       = m.isPhone ? 71.5f  : 134.8f;
    const keel::f32 baseMmH       = m.isPhone ? 149.6f : 195.4f;
    m.targetW = m.isDeviceMode ? (m.isLandscape ? basePortraitH : basePortraitW) : demoCtx.previewWindowW;
    m.targetH = m.isDeviceMode ? (m.isLandscape ? basePortraitW : basePortraitH) : demoCtx.previewWindowH;

    const PreviewZoomMode zoomMode = keel::from_underlying<PreviewZoomMode>(
        keel::min<keel::usize>(demoCtx.previewZoomModeIdx, keel::as<keel::usize>(PreviewZoomMode::Custom))
    );

    keel::f32 effectiveZoom = 1.0f;
    switch (zoomMode) {
        case PreviewZoomMode::Fit:
            if (m.isDeviceMode) {
                effectiveZoom = keel::clamp(keel::min(m.availPxW / m.targetW, m.availPxH / m.targetH) * rootZoom, 0.35f, 2.50f);
            } else if (m.isResizableWindow && demoCtx.previewWindowCustomSize) {
                effectiveZoom = keel::clamp(keel::min(1.0f, keel::min(m.availPxW / m.targetW, m.availPxH / m.targetH) * rootZoom), 0.35f, 1.0f);
            } else {
                effectiveZoom = 1.0f;
            }
            break;
        case PreviewZoomMode::Real1To1:
            if (m.isDeviceMode) {
                const keel::f32 devMmW = m.isLandscape ? baseMmH : baseMmW;
                effectiveZoom = keel::clamp((devMmW * pxPerMm) / m.targetW, 0.35f, 2.50f);
            } else {
                effectiveZoom = 1.0f;
            }
            break;
        case PreviewZoomMode::Zoom75:  effectiveZoom = 0.75f; break;
        case PreviewZoomMode::Zoom100: effectiveZoom = 1.00f; break;
        case PreviewZoomMode::Zoom125: effectiveZoom = 1.25f; break;
        case PreviewZoomMode::Zoom150: effectiveZoom = 1.50f; break;
        case PreviewZoomMode::Zoom175: effectiveZoom = 1.75f; break;
        case PreviewZoomMode::Zoom200: effectiveZoom = 2.00f; break;
        case PreviewZoomMode::Custom:
            effectiveZoom = keel::clamp(demoCtx.previewCustomZoom, 0.35f, 2.50f);
            break;
    }

    demoCtx.previewEffectiveZoom = effectiveZoom;
    m.effectiveZoom = effectiveZoom;
    m.relScale = ui.ScaleForZoom(effectiveZoom); // one preview dp, in chrome dp: the preview's `.scale`
    m.zoomPct = keel::round_i32(effectiveZoom * 100.0f);
    m.scrollContent = backdropBox.GetScrollContentSize();

    if (useCenteredScrollCanvas) {
        const keel::f32 realMmW = m.isDeviceMode
            ? (m.isLandscape ? baseMmH : baseMmW)
            : ((m.targetW * effectiveZoom) / pxPerMm);
        const keel::f32 realMmH = m.isDeviceMode
            ? (m.isLandscape ? baseMmW : baseMmH)
            : ((m.targetH * effectiveZoom) / pxPerMm);
        const keel::StringRef modeTag = (zoomMode == PreviewZoomMode::Real1To1)
            ? "1:1 Physical"
            : (zoomMode == PreviewZoomMode::Fit ? "Fit" : "Zoom");
        m.hudText = ui.AllocString(ui.Format(
            "{}x{} dp  |  {:.1f}x{:.1f} mm  |  {} ({}%)",
            keel::round_i32(m.targetW),
            keel::round_i32(m.targetH),
            realMmW,
            realMmH,
            modeTag,
            m.zoomPct
        ));
    }

    const bool showScrollX = useCenteredScrollCanvas && (m.scrollContent.x > backdropBounds.w + 0.5f);
    const bool showScrollY = useCenteredScrollCanvas && (m.scrollContent.y > backdropBounds.h + 0.5f);
    m.backdropHash = keel::hash_args(
        keel::as<keel::u8>(demoCtx.shellTheme.mode),
        keel::as<keel::u8>(formFactor),
        demoCtx.previewZoomModeIdx,
        m.zoomPct,
        demoCtx.previewWindowCustomSize,
        keel::as<keel::i32>(demoCtx.previewWindowW),
        keel::as<keel::i32>(demoCtx.previewWindowH),
        showScrollX,
        showScrollY
    );
    return m;
}

inline void TogglePreviewWindowMaximizeRestore(
    guikit::Context& ui,
    ShowroomContext& demoCtx,
    keel::f32 maxFitW,
    keel::f32 maxFitH
) {
    if (demoCtx.previewWindowCustomSize) {
        demoCtx.previewWindowCustomSize = false;
    } else {
        demoCtx.previewWindowCustomSize = true;
        demoCtx.previewWindowW = keel::clamp(keel::round(maxFitW * 0.78f), 320.0f, maxFitW);
        demoCtx.previewWindowH = keel::clamp(keel::round(maxFitH * 0.78f), 220.0f, maxFitH);
    }
    ui.InvalidateAll();
}

inline void UpdatePreviewWindowResize(
    guikit::Context& ui,
    ShowroomContext& demoCtx,
    guikit::Id winId,
    const guikit::Rect& winBounds,
    keel::f32 titleHLogical,
    keel::f32 frameInset,
    const guikit::HeaderBarChromeMetrics& hdrMetrics,
    const PreviewViewportMetrics& m,
    keel::f32 maxFitW,
    keel::f32 maxFitH
) {
    if (winBounds.w <= 40.0f || winBounds.h <= 40.0f) return;

    constexpr keel::u64 kWindowResizeSeed = keel::hash_args("guikit::showroom::WindowResize");
    const guikit::Id winResizeId(keel::hash_args(winId.value, kWindowResizeSeed));
    const guikit::Vec2 mouse = ui.GetMousePos();
    const guikit::Vec2 pressPos = ui.GetMousePressPos();
    const keel::f32 titleH = (titleHLogical + frameInset) * m.relScale;
    const keel::f32 innerGrip = 6.0f;
    const keel::f32 outerGrip = 10.0f;
    const keel::f32 cornerSpan = 16.0f;

    const guikit::Rect brCorner(winBounds.Right() - cornerSpan, winBounds.Bottom() - cornerSpan, cornerSpan + outerGrip, cornerSpan + outerGrip);
    const guikit::Rect blCorner(winBounds.x - outerGrip, winBounds.Bottom() - cornerSpan, cornerSpan + outerGrip, cornerSpan + outerGrip);
    const guikit::Rect rEdge(winBounds.Right() - innerGrip, winBounds.y + titleH, innerGrip + outerGrip, keel::max(0.0f, winBounds.h - titleH - cornerSpan));
    const guikit::Rect lEdge(winBounds.x - outerGrip, winBounds.y + titleH, innerGrip + outerGrip, keel::max(0.0f, winBounds.h - titleH - cornerSpan));
    const guikit::Rect bEdge(winBounds.x + cornerSpan, winBounds.Bottom() - innerGrip, keel::max(0.0f, winBounds.w - cornerSpan * 2.0f), innerGrip + outerGrip);

    auto hitEdgeAt = [&](const guikit::Vec2& pt) noexcept -> keel::u8 {
        if (brCorner.Contains(pt)) return 2 | 4;
        if (blCorner.Contains(pt)) return 1 | 4;
        if (rEdge.Contains(pt))    return 2;
        if (lEdge.Contains(pt))    return 1;
        if (bEdge.Contains(pt))    return 4;
        return 0;
    };

    // Caption area excluding trailing/leading window controls for double-click Maximize / Restore
    const keel::f32 ctrlSpan = (hdrMetrics.controlBtnWidth * 3.0f + hdrMetrics.controlGap * 2.0f + hdrMetrics.closeExtraGap + hdrMetrics.rightEdgePadding + 8.0f) * m.relScale;
#if defined(__APPLE__)
    const guikit::Rect captionDblClickRect(winBounds.x + ctrlSpan, winBounds.y, keel::max(0.0f, winBounds.w - ctrlSpan), titleH);
#else
    const guikit::Rect captionDblClickRect(winBounds.x, winBounds.y, keel::max(0.0f, winBounds.w - ctrlSpan), titleH);
#endif

    const bool occluded = ui.IsMouseOccluded(winId, mouse);
    const bool otherActive = ui.GetActiveId().IsValid() && ui.GetActiveId() != winResizeId;

    // Never advertise a false hover/grab highlight while the mouse button is already held elsewhere
    const bool canHoverEdge = !occluded && !otherActive && (!ui.IsMouseDown() || ui.IsMouseClicked());
    const keel::u8 hovEdge = canHoverEdge ? hitEdgeAt(mouse) : 0;
    if (hovEdge != demoCtx.previewWindowHoverEdge) {
        demoCtx.previewWindowHoverEdge = hovEdge;
        ui.RequestRepaint(1);
    }

    auto applyEdgeCursor = [&](keel::u8 edge) {
        if (edge == (2 | 4))      ui.SetCursor(guikit::CursorType::ResizeNWSE);
        else if (edge == (1 | 4)) ui.SetCursor(guikit::CursorType::ResizeNESW);
        else if (edge & (1 | 2))  ui.SetCursor(guikit::CursorType::ResizeEW);
        else if (edge & 4)        ui.SetCursor(guikit::CursorType::ResizeNS);
    };

    if (demoCtx.previewWindowResizeEdge == 0 && !occluded && !otherActive) {
        if (hovEdge != 0) {
            applyEdgeCursor(hovEdge);
        }
        if (ui.IsMouseClicked()) {
            // Hit-test exact press coordinate first so fast click+drag in one frame never misses
            const keel::u8 pressEdge = hitEdgeAt(pressPos);
            const keel::u8 grabEdge = (pressEdge != 0) ? pressEdge : hovEdge;
            if (grabEdge != 0) {
                applyEdgeCursor(grabEdge);
                demoCtx.previewWindowResizeEdge = grabEdge;
                demoCtx.previewWindowHoverEdge = grabEdge;
                demoCtx.previewWindowDragStartMouse = (pressEdge != 0) ? pressPos : mouse;
                // Always anchor drag start to actual rendered bounds so shrinking never hits a deadzone
                demoCtx.previewWindowDragStartW = keel::clamp(keel::round(winBounds.w / m.relScale), 320.0f, maxFitW);
                demoCtx.previewWindowDragStartH = keel::clamp(keel::round(winBounds.h / m.relScale), 220.0f, maxFitH);
                ui.SetActiveId(winResizeId);
                ui.ConsumeMouseClick();
                ui.InvalidateAll();
            } else if (captionDblClickRect.Contains(pressPos) && ui.IsMouseDoubleClicked()) {
                TogglePreviewWindowMaximizeRestore(ui, demoCtx, maxFitW, maxFitH);
                ui.ConsumeMouseClick();
            }
        }
    }

    if (demoCtx.previewWindowResizeEdge != 0) {
        if (ui.IsMouseDown()) {
            ui.SetActiveId(winResizeId);
            applyEdgeCursor(demoCtx.previewWindowResizeEdge);
            const keel::u8 edge = demoCtx.previewWindowResizeEdge;
            const keel::f32 rawDx = mouse.x - demoCtx.previewWindowDragStartMouse.x;
            const keel::f32 rawDy = mouse.y - demoCtx.previewWindowDragStartMouse.y;
            if (demoCtx.previewWindowCustomSize || keel::abs(rawDx) > 1.0f || keel::abs(rawDy) > 1.0f) {
                demoCtx.previewWindowCustomSize = true;
                // Symmetric 2x delta keeps the dragged edge locked 1:1 under the cursor while centered
                if (edge & 2) {
                    const keel::f32 dx = rawDx * 2.0f / m.relScale;
                    demoCtx.previewWindowW = keel::clamp(keel::round(demoCtx.previewWindowDragStartW + dx), 320.0f, maxFitW);
                } else if (edge & 1) {
                    const keel::f32 dx = -rawDx * 2.0f / m.relScale;
                    demoCtx.previewWindowW = keel::clamp(keel::round(demoCtx.previewWindowDragStartW + dx), 320.0f, maxFitW);
                } else {
                    demoCtx.previewWindowW = keel::clamp(demoCtx.previewWindowDragStartW, 320.0f, maxFitW);
                }
                if (edge & 4) {
                    const keel::f32 dy = rawDy * 2.0f / m.relScale;
                    demoCtx.previewWindowH = keel::clamp(keel::round(demoCtx.previewWindowDragStartH + dy), 220.0f, maxFitH);
                } else {
                    demoCtx.previewWindowH = keel::clamp(demoCtx.previewWindowDragStartH, 220.0f, maxFitH);
                }
                ui.InvalidateAll();
                ui.RequestRepaint(2);
            }
        } else {
            demoCtx.previewWindowResizeEdge = 0;
            if (demoCtx.previewWindowW >= maxFitW - 1.5f && demoCtx.previewWindowH >= maxFitH - 1.5f) {
                demoCtx.previewWindowCustomSize = false;
            }
            if (ui.GetActiveId() == winResizeId) {
                ui.SetActiveId(guikit::Id::Null());
            }
            ui.InvalidateAll();
        }
    }
}

template <typename StageFn>
inline void RenderPreviewWindowShell(
    guikit::Context& ui,
    ShowroomContext& demoCtx,
    const PreviewViewportMetrics& m,
    const guikit::ZoneOptions& previewZone,
    const guikit::ZoneOptions& inspectOpts,
    keel::f32 clientPad,
    keel::StringRef displayTitle,
    StageFn&& invokeStageInsideClient
) {
    // Theme-authentic Desktop OS Window Frame (real HeaderBar + theme WindowCornerStyle + Interactive Edge/Corner Resize)
    const guikit::UiTheme& pt = demoCtx.previewTheme;
    const guikit::HeaderBarChromeMetrics hdrMetrics = pt.Painter().GetHeaderBarMetrics(pt, true);
    const keel::f32 winRadius = pt.GetWindowCornerRadius();
    const keel::f32 borderW = keel::max(1.0f, pt.shell.panelBorderWidth);
    const keel::f32 frameInset = pt.Painter().GetSurfaceFrameInset(pt, guikit::SurfaceRole::Raised, borderW, winRadius > 0.01f);

    // The slot is the area the window occupies, in studio units: edge / corner resizing is hit-tested here,
    // so the drag stays stable while the centered window moves. Kept unclipped so SurfaceRole::Raised drop
    // shadow extends cleanly into the studio margin.
    if (auto windowSlot = guikit::Box(ui, {
        .width = demoCtx.previewWindowCustomSize
            ? guikit::AxisSize::Fixed(demoCtx.previewWindowW * m.relScale)
            : guikit::AxisSize::Stretch(),
        .height = demoCtx.previewWindowCustomSize
            ? guikit::AxisSize::Fixed(demoCtx.previewWindowH * m.relScale)
            : guikit::AxisSize::Stretch()
    })) {
        const guikit::Id winId = windowSlot.GetId();
        auto& headerHState = ui.GetOrCreateState<PreviewHeaderHeightState>(winId);
        const keel::f32 titleHLogical = (headerHState.heightLogical > 0.5f)
            ? headerHState.heightLogical
            : keel::max(24.0f, 34.0f + hdrMetrics.defaultHeightDelta);
        const guikit::Rect winBounds = ui.GetPrevFrameBounds(winId);
        const keel::f32 maxFitW = keel::max(320.0f, keel::floor(m.availPxW / m.relScale));
        const keel::f32 maxFitH = keel::max(220.0f, keel::floor(m.availPxH / m.relScale));

        UpdatePreviewWindowResize(ui, demoCtx, winId, winBounds, titleHLogical, frameInset, hdrMetrics, m, maxFitW, maxFitH);

        const bool resizeActiveOrHovered = (demoCtx.previewWindowResizeEdge != 0 || demoCtx.previewWindowHoverEdge != 0);
        const guikit::Color winBorderCol = resizeActiveOrHovered
            ? pt.GetSemanticAccent(guikit::UiVariant::Primary)
            : pt.palette.border;

        if (auto previewZoneScope = ui.Zone(previewZone)) {
            if (auto windowFrame = guikit::Box(ui, {
                .gap = 0.0f,
                .padding = guikit::Padding::All(0.0f),
                .width = guikit::SizeMode::Stretch,
                .height = guikit::SizeMode::Stretch,
                .background = {pt.palette.surface},
                .border = {.width = borderW, .radius = winRadius, .color = {winBorderCol}},
                .surface = guikit::SurfaceRole::Raised,
                .clipChildren = true
            })) {
                guikit::CanvasOverlay(ui, [resizeActiveOrHovered](guikit::ICanvas& c, guikit::Rect r, const guikit::UiTheme& th) {
                    RenderWindowResizeGrip(c, r, th, resizeActiveOrHovered);
                }, resizeActiveOrHovered ? 1u : 0u);

                const keel::f32 slotWLogical = demoCtx.previewWindowCustomSize
                    ? demoCtx.previewWindowW
                    : ((winBounds.w > 1.0f) ? (winBounds.w / m.relScale) : (m.availPxW / m.relScale));
                const keel::f32 slotHLogical = demoCtx.previewWindowCustomSize
                    ? demoCtx.previewWindowH
                    : ((winBounds.h > 1.0f) ? (winBounds.h / m.relScale) : (m.availPxH / m.relScale));
                const keel::i32 clientW = keel::max(0, keel::round_i32(slotWLogical - frameInset * 2.0f));
                const keel::i32 clientH = keel::max(0, keel::round_i32(slotHLogical - titleHLogical - frameInset * 2.0f));

                if (auto hb = guikit::HeaderBar(ui, {
                    .title = displayTitle,
                    .subtitle = ui.Format("{} x {}", clientW, clientH),
                    .showWindowControls = true,
                    .bindToWindow = false,
                    .maximizedOverride = !demoCtx.previewWindowCustomSize,
                    .focusedOverride = true,
                    .size = guikit::UiSize::Sm
                })) {
                    const keel::f32 measuredH = (hb.response.rect.h > 0.5f)
                        ? hb.response.rect.h
                        : keel::max(24.0f, 34.0f + hdrMetrics.defaultHeightDelta);
                    if (measuredH > 0.5f && keel::abs(measuredH - headerHState.heightLogical) > 0.5f) {
                        headerHState.heightLogical = measuredH;
                        ui.RequestRepaint(1);
                    }
                    if (hb.maximizeClicked) {
                        TogglePreviewWindowMaximizeRestore(ui, demoCtx, maxFitW, maxFitH);
                    }
                }

                if (auto inspectZoneScope = ui.Zone(inspectOpts)) {
                    if (auto clientBox = guikit::Box(ui, {
                        .padding = guikit::Padding::All(clientPad),
                        .width = guikit::SizeMode::Stretch,
                        .height = guikit::SizeMode::Stretch,
                        .clipChildren = true,
                        .confinePopups = true
                    })) {
                        invokeStageInsideClient();
                    }
                }
            }
        }
    }
}

template <typename StageFn>
inline void RenderPreviewDeviceShell(
    guikit::Context& ui,
    const PreviewViewportMetrics& m,
    const guikit::ZoneOptions& previewZone,
    const guikit::ZoneOptions& inspectOpts,
    bool isFullStage,
    bool isShellScreen,
    StageFn&& invokeStageInsideClient
) {
    // Hardware Device Chassis (Tablet or Smartphone with Safe-Area Top & Bottom Bars)
    const keel::f32 devicePad = isShellScreen ? 0.0f : (isFullStage ? 6.0f : 16.0f);
    const bool isPhone = m.isPhone;

    if (auto previewZoneScope = ui.Zone(previewZone)) {
        if (auto chassisBox = guikit::Box(ui, {
            .gap = 0.0f,
            .padding = guikit::Padding::All(10.0f),
            .width = m.targetW,
            .height = m.targetH,
            .background = {guikit::Color(15, 20, 28, 255)},
            .border = {
                .width = 2.0f,
                .radius = isPhone ? 38.0f : 24.0f,
                .color = {guikit::Color(100, 116, 139, 255)}
            }
        })) {
            guikit::CanvasOverlay(ui, [isPhone](guikit::ICanvas& c, guikit::Rect r, const guikit::UiTheme& th) {
                if (isPhone) {
                    RenderDeviceChassisButtons<true>(c, r, th);
                } else {
                    RenderDeviceChassisButtons<false>(c, r, th);
                }
            }, isPhone ? 1u : 0u);

            if (auto screenBox = guikit::Box(ui, {
                .gap = 0.0f,
                .padding = guikit::Padding::All(0.0f),
                .width = guikit::SizeMode::Stretch,
                .height = guikit::SizeMode::Stretch,
                .background = {ui.GetThemePalette().surface},
                .border = {
                    .width = 1.0f,
                    .radius = isPhone ? 28.0f : 14.0f,
                    .color = {guikit::Color(51, 65, 85, 190)}
                },
                .clipChildren = true
            })) {
                if (isPhone) {
                    guikit::CanvasOverlay(ui, [](guikit::ICanvas& c, guikit::Rect r, const guikit::UiTheme& th) {
                        RenderPhoneDynamicIsland(c, r, th);
                    });
                }

                // 1. Top Safe Area (9:41 Clock + Signal/Battery)
                guikit::CanvasWidget(ui, {
                    .contentHash = isPhone ? 1u : 0u,
                    .width = guikit::SizeMode::Stretch,
                    .height = (isPhone && !m.isLandscape) ? 36.0f : 24.0f
                }, [isPhone](guikit::ICanvas& c, guikit::Rect r, const guikit::Response&, const guikit::UiTheme& th) {
                    if (isPhone) {
                        RenderDeviceStatusSafeArea<true>(c, r, th);
                    } else {
                        RenderDeviceStatusSafeArea<false>(c, r, th);
                    }
                });

                // 2. Isolated Application Client Area (includes left safe-area clearance in Phone Landscape)
                const guikit::Padding clientSafePad = (isPhone && m.isLandscape)
                    ? guikit::Padding{devicePad + 26.0f, devicePad, devicePad, devicePad}
                    : guikit::Padding::All(devicePad);
                if (auto inspectZoneScope = ui.Zone(inspectOpts)) {
                    if (auto clientBox = guikit::Box(ui, {
                        .padding = clientSafePad,
                        .width = guikit::SizeMode::Stretch,
                        .height = guikit::SizeMode::Stretch,
                        .clipChildren = true,
                        .confinePopups = true
                    })) {
                        invokeStageInsideClient();
                    }
                }

                // 3. Bottom Safe Area (Home Indicator Bar)
                guikit::CanvasWidget(ui, {
                    .width = guikit::SizeMode::Stretch,
                    .height = 16.0f
                }, [](guikit::ICanvas& c, guikit::Rect r, const guikit::Response&, const guikit::UiTheme& th) {
                    RenderDeviceHomeIndicatorSafeArea(c, r, th);
                });
            }
        }
    }
}

template <typename StageFn>
inline void RenderPreviewFullShell(
    guikit::Context& ui,
    const ShowroomContext& demoCtx,
    const guikit::ZoneOptions& previewZone,
    const guikit::ZoneOptions& inspectOpts,
    keel::f32 clientPad,
    StageFn&& invokeStageInsideClient
) {
    // Full Artboard Mode (clean theme-aware bordered surface on the recessed backdrop)
    if (auto previewZoneScope = ui.Zone(previewZone)) {
        const guikit::UiTheme& pt = demoCtx.previewTheme;
        if (auto artboard = guikit::Box(ui, {
            .width = guikit::SizeMode::Stretch,
            .height = guikit::SizeMode::Stretch,
            .background = {pt.palette.surface},
            .border = {
                .width = keel::max(1.0f, pt.shell.panelBorderWidth),
                .radius = pt.GetWindowCornerRadius(),
                .color = {pt.palette.border}
            },
            .clipChildren = true
        })) {
            if (auto inspectZoneScope = ui.Zone(inspectOpts)) {
                if (auto clientBox = guikit::Box(ui, {
                    .padding = guikit::Padding::All(clientPad),
                    .width = guikit::SizeMode::Stretch,
                    .height = guikit::SizeMode::Stretch,
                    .clipChildren = true,
                    .confinePopups = true
                })) {
                    invokeStageInsideClient();
                }
            }
        }
    }
}

} // namespace detail

/// Renders the recessed studio dot-grid backdrop and the selected device/window bezel
/// (`Window`, `Tablet`, `Phone`, or `Full`), with support for `Fit`, `Real 1:1 (mm)`, preset `%`,
/// and `Ctrl + MouseWheel` zoom, invoking `renderClientContent()` inside the isolated client viewport.
template <typename ContentFn>
inline void RenderPreviewViewport(
    guikit::Context& ui,
    ShowroomContext& demoCtx,
    bool isFullStage,
    bool isShellScreen,
    keel::StringRef displayTitle,
    ContentFn&& renderClientContent
) {
    const PreviewFormFactor formFactor = keel::from_underlying<PreviewFormFactor>(
        keel::min<keel::usize>(demoCtx.previewFormFactorIdx, kPreviewFormFactorNames.size() - 1u)
    );
    const bool isDeviceMode =
        (formFactor == PreviewFormFactor::PhonePortrait) ||
        (formFactor == PreviewFormFactor::PhoneLandscape) ||
        (formFactor == PreviewFormFactor::TabletLandscape) ||
        (formFactor == PreviewFormFactor::TabletPortrait);
    const bool isResizableWindow = (formFactor == PreviewFormFactor::Window);
    const bool useCenteredScrollCanvas = isDeviceMode || (isResizableWindow && demoCtx.previewWindowCustomSize);
    const keel::f32 clientPad = isShellScreen ? 0.0f : (isFullStage ? 8.0f : 24.0f);

    if (!isResizableWindow) {
        demoCtx.previewWindowHoverEdge = 0;
        demoCtx.previewWindowResizeEdge = 0;
    }

    const guikit::Color backdropBgCol = (demoCtx.shellTheme.mode == guikit::ThemeMode::Light)
        ? guikit::Color(222, 229, 238, 255)
        : guikit::Color(8, 12, 20, 255);

    // Single stable-ID artboard container: scrollable 2D canvas in Device / Custom-Sized Window modes,
    // pure definite-viewport container (scrollable = false) in Maximized Window / Full modes.
    if (auto backdropBox = guikit::ScrollArea(ui, {
        .orientation = guikit::Orientation::Both,
        .scrollable = useCenteredScrollCanvas,
        .scrollbar = guikit::VisibilityPolicy::Auto,
        .padding = guikit::Padding::All(18.0f),
        .align = useCenteredScrollCanvas ? guikit::Alignment::Center : guikit::Alignment::Stretch,
        .justify = useCenteredScrollCanvas ? guikit::Justify::Center : guikit::Justify::Start,
        .background = {backdropBgCol}
    })) {
        const detail::PreviewViewportMetrics m = detail::ComputePreviewViewportMetrics(
            ui, demoCtx, backdropBox, formFactor, useCenteredScrollCanvas
        );

        guikit::Rect opaqueOcc{};
        const guikit::Rect bdBounds = backdropBox.GetBounds();
        const bool isGlassStage = (demoCtx.previewTheme.chrome.frame == guikit::FrameTreatment::Glass);
        if (bdBounds.w > 40.0f && bdBounds.h > 40.0f && (m.isDeviceMode || !isGlassStage)) {
            const keel::f32 stagePad = 18.0f * ui.GetZone()->density;
            const guikit::Rect innerStage(
                bdBounds.x + stagePad,
                bdBounds.y + stagePad,
                keel::max(0.0f, bdBounds.w - stagePad * 2.0f),
                keel::max(0.0f, bdBounds.h - stagePad * 2.0f)
            );
            const keel::f32 occW = useCenteredScrollCanvas ? (m.targetW * m.relScale) : innerStage.w;
            const keel::f32 occH = useCenteredScrollCanvas ? (m.targetH * m.relScale) : innerStage.h;
            const keel::f32 occX = useCenteredScrollCanvas ? (innerStage.x + keel::max(0.0f, (innerStage.w - occW) * 0.5f)) : innerStage.x;
            const keel::f32 occY = useCenteredScrollCanvas ? (innerStage.y + keel::max(0.0f, (innerStage.h - occH) * 0.5f)) : innerStage.y;
            const keel::f32 cornerIn = m.isDeviceMode
                ? ((m.isPhone ? 38.0f : 24.0f) * m.relScale + 2.0f)
                : (demoCtx.previewTheme.GetWindowCornerRadius() * m.relScale + 2.0f);
            opaqueOcc = guikit::Rect(
                occX + cornerIn,
                occY + cornerIn,
                keel::max(0.0f, occW - cornerIn * 2.0f),
                keel::max(0.0f, occH - cornerIn * 2.0f)
            );
        }

        guikit::CanvasUnderlay(ui, [opaqueOcc](guikit::ICanvas& c, guikit::Rect r, const guikit::UiTheme& th) {
            detail::RenderDotGridBackdrop(c, r, th, opaqueOcc);
        }, keel::hash_args(m.backdropHash, keel::round_i32(opaqueOcc.x), keel::round_i32(opaqueOcc.y), keel::round_i32(opaqueOcc.w), keel::round_i32(opaqueOcc.h)));
        const keel::StringRef hudText = m.hudText;
        const guikit::Vec2 scrollContent = m.scrollContent;
        guikit::CanvasOverlay(ui, [hudText, scrollContent](guikit::ICanvas& c, guikit::Rect r, const guikit::UiTheme& th) {
            detail::RenderBackdropHudBadge(c, r, th, hudText, scrollContent);
        }, m.backdropHash);

        auto invokeStageInsideClient = [&]() {
            if (isFullStage) {
                renderClientContent();
            } else if (auto centerRow = guikit::Row(ui, {
                .align = guikit::Alignment::Center,
                .justify = guikit::Justify::Center,
                .height = guikit::SizeMode::Stretch
            })) {
                renderClientContent();
            }
            if (!guikit::HasToastHostVisited(ui)) {
                guikit::ToastHost(ui, {.confineToParent = true});
            }
        };

        // Each simulated window/device/artboard carries the preview theme, zoom scale and layout density in its `.zone`;
        // `clientBox` adds `inspectOpts` so inspection only covers client content.
        const guikit::ZoneOptions previewZone{
            .theme = demoCtx.previewTheme,
            .scale = m.relScale,
            .density = demoCtx.previewDensity
        };
        const guikit::ZoneOptions inspectOpts{
            .debugBounds = demoCtx.previewBounds,
            .inspectMode = demoCtx.previewInspect
        };

        if (m.isResizableWindow) {
            detail::RenderPreviewWindowShell(
                ui, demoCtx, m, previewZone, inspectOpts, clientPad, displayTitle, invokeStageInsideClient
            );
        } else if (m.isDeviceMode) {
            detail::RenderPreviewDeviceShell(
                ui, m, previewZone, inspectOpts, isFullStage, isShellScreen, invokeStageInsideClient
            );
        } else {
            detail::RenderPreviewFullShell(
                ui, demoCtx, previewZone, inspectOpts, clientPad, invokeStageInsideClient
            );
        }

        // Post-order stage zoom (2-finger pinch & Ctrl+Wheel) — runs after client content so inner
        // zoomable widgets (Markdown, CodeEditor, MapView, BpmnEditor, SignalView, ImageView) consume first.
        if (bdBounds.w > 1.0f && bdBounds.h > 1.0f) {
            const guikit::ZoomInputResult zr = guikit::InteractZoom(ui, backdropBox.GetId(), bdBounds, m.effectiveZoom, {
                .minZoom = 0.35f,
                .maxZoom = 2.50f,
                .defaultZoom = 1.0f,
                .step = 0.05f,
                .mode = guikit::ZoomStepMode::LinearSnap,
                .enableKeyActions = false,
                .hovered = bdBounds.Contains(ui.GetMousePos()) && !ui.IsMouseOccluded(backdropBox.GetId(), ui.GetMousePos())
            });
            if (zr.zoomChanged) {
                demoCtx.previewCustomZoom = zr.zoom;
                demoCtx.previewZoomModeIdx = keel::as<keel::usize>(PreviewZoomMode::Custom);
                ui.InvalidateAll();
            }
        }
    }
}

} // namespace guikit::showroom
