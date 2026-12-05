#include "../showroom_context.hpp"
#include "keel/time.h"

namespace guikit::showroom {

namespace {

[[nodiscard]] constexpr bool IsIdentByte(char c) noexcept {
    return (c >= 'a' && c <= 'z') ||
           (c >= 'A' && c <= 'Z') ||
           (c >= '0' && c <= '9') ||
           c == '_';
}

struct ConsoleShowcaseState {
    guikit::ConsoleBuffer buffer{};

    keel::usize syntaxIdx = 0u;
    static constexpr keel::StaticArray<keel::StringRef, 5> kSyntaxLabels = {{
        "C++20", "Python", "MATLAB", "JSON", "Plain Text"
    }};

    keel::usize promptIdx = 0u;
    static constexpr keel::StaticArray<keel::StringRef, 4> kPromptLabels = {{
        ">> ", "K>> ", "guikit$ ", "dsp> "
    }};

    keel::usize promptVariantIdx = 0u;
    static constexpr keel::StaticArray<keel::StringRef, 5> kPromptVariantLabels = {{
        "Primary", "Success", "Warning", "Danger", "Info"
    }};
    static constexpr keel::StaticArray<guikit::UiVariant, 5> kPromptVariants = {{
        guikit::UiVariant::Primary,
        guikit::UiVariant::Success,
        guikit::UiVariant::Warning,
        guikit::UiVariant::Danger,
        guikit::UiVariant::Info
    }};

    keel::usize fieldStyleIdx = 0u;
    static constexpr keel::StaticArray<keel::StringRef, 3> kFieldStyleLabels = {{
        "Default", "Filled", "Borderless"
    }};
    static constexpr keel::StaticArray<guikit::FieldStyle, 3> kFieldStyles = {{
        guikit::FieldStyle::Default,
        guikit::FieldStyle::Filled,
        guikit::FieldStyle::Borderless
    }};

    keel::usize diagStyleIdx = 0u;
    static constexpr keel::StaticArray<keel::StringRef, 2> kDiagStyleLabels = {{
        "Callout", "TextOnly"
    }};

    keel::usize sizeIdx = 1u; // Sm
    static constexpr keel::StaticArray<keel::StringRef, 4> kSizeLabels = {{
        "Xs", "Sm", "Md", "Lg"
    }};
    static constexpr keel::StaticArray<guikit::UiSize, 4> kSizeValues = {{
        guikit::UiSize::Xs,
        guikit::UiSize::Sm,
        guikit::UiSize::Md,
        guikit::UiSize::Lg
    }};

    bool filterOutput  = true;
    bool filterCommand = true;
    bool filterInfo    = true;
    bool filterWarning = true;
    bool filterError   = true;
    bool filterMuted   = true;

    bool readOnly           = false;
    bool showPrompt         = true;
    bool showPrefixes       = true;
    bool clickableLocations = true;
    bool wordWrap           = false;
    bool autoScroll        = true;
    bool enableZoom        = true;
    bool enableSearch      = true;
    bool enableContextMenu = true;
    bool autoEchoCommand   = true;
    bool manualBusy        = false;
    bool disabled          = false;

    keel::i32 maxLinesLimit = 5000;
    keel::f32 dualSplitRatio = 0.58f;
    bool dualDiagOnly = true;

    // Simulated live `\r` streaming job state
    bool streamingActive = false;
    keel::i32 streamStep = 0;
    keel::f64 streamLastTickSec = 0.0;
    keel::u32 evalCounter = 1u;

    static constexpr keel::StaticArray<keel::StringRef, 19> kCompletionSymbols = {{
        "help",
        "status",
        "sysinfo",
        "ansi",
        "stream",
        "warn",
        "error",
        "bench",
        "clear",
        "auto",
        "constexpr",
        "fft_spectrum",
        "fir_bandpass",
        "hanning_window",
        "kalman_update",
        "matrix_eye",
        "rms_level",
        "signal_gain",
        "window_size"
    }};

    ConsoleShowcaseState() {
        SeedWelcomeTranscript();
    }

    void EmitSampleAnsiReport() {
        buffer.AppendAnsi(
            "\x1b[96m[BUILD]\x1b[0m Compiling \x1b[93mguikit_core\x1b[0m (24/24 targets, \x1b[38;2;192;132;252mC++20 + keel\x1b[0m)\n"
            "\x1b[92m  PASS \x1b[0m context_suite       \x1b[2m(0.24 s, 0 heap leaks)\x1b[0m\n"
            "\x1b[92m  PASS \x1b[0m header_purity_scan  \x1b[2m(zero STL in public headers)\x1b[0m",
            guikit::ConsoleEntryKind::Output,
            "[00:01.42]"
        );
    }

    void SeedWelcomeTranscript() {
        buffer.Reset();
        buffer.SetMaxLines(keel::as<keel::usize>(maxLinesLimit));
        buffer.AppendWithPrefix(
            "[00:00.01]",
            "GuiKit Interactive Console v1.0 — O(1) ring buffer, ANSI SGR & REPL engine",
            guikit::ConsoleEntryKind::Info
        );

        buffer.AppendCommand(">> ", "const auto spec = fft_spectrum(signal, 2048, hanning_window);", guikit::UiVariant::Primary, "[00:00.18]");
        buffer.AppendWithPrefix(
            "[00:00.19]",
            "spec = SpectralFrame {\n"
            "  bins:      1025 (0 Hz .. 24.0 kHz, df = 23.44 Hz)\n"
            "  peak_freq: 1000.0 Hz (-0.12 dBFS, SNR = 96.4 dB)\n"
            "}"
        );

        EmitSampleAnsiReport();

        buffer.AppendCommand(">> ", "fir_bandpass(48000, 300.0, 26000.0)", guikit::UiVariant::Primary, "[00:02.05]");
        buffer.AppendWithPrefix(
            "[00:02.06]",
            "Warning [DSP-W104]: Upper cutoff (26.0 kHz) exceeds Nyquist limit (24.0 kHz).\n"
            "  -> Clamped passband upper edge to 23.95 kHz [dsp/fir_design.cpp:88:12].",
            guikit::ConsoleEntryKind::Warning
        );

        buffer.AppendCommand(">> ", "kalman_update(stateCov, singularObs)", guikit::UiVariant::Primary, "[00:03.11]");
        buffer.AppendWithPrefix(
            "[00:03.12]",
            "Error [LINALG-E019]: Cholesky factorization failed (innovation covariance is not positive-definite).\n"
            "  at kalman_update() [dsp/estimator.cpp:142]",
            guikit::ConsoleEntryKind::Error
        );

        buffer.AppendMuted("Tip: Click any [file.cpp:line] link, type 'ansi' or 'help', press Tab to complete, or RMB for custom actions.");

        buffer.PushHistory("const auto spec = fft_spectrum(signal, 2048, hanning_window);");
        buffer.PushHistory("fir_bandpass(48000, 300.0, 26000.0)");
        buffer.PushHistory("ansi");
        buffer.PushHistory("status");
        buffer.PushHistory("stream");
        buffer.PushHistory("help");
    }

    [[nodiscard]] keel::u32 ActiveFilterCount() const noexcept {
        return (filterOutput  ? 1u : 0u) +
               (filterCommand ? 1u : 0u) +
               (filterInfo    ? 1u : 0u) +
               (filterWarning ? 1u : 0u) +
               (filterError   ? 1u : 0u) +
               (filterMuted   ? 1u : 0u);
    }

    [[nodiscard]] keel::u8 ActiveFilterMask() const noexcept {
        keel::u8 mask = 0u;
        if (filterOutput)  mask |= guikit::kConsoleFilterOutput;
        if (filterCommand) mask |= guikit::kConsoleFilterCommand;
        if (filterInfo)    mask |= guikit::kConsoleFilterInfo;
        if (filterWarning) mask |= guikit::kConsoleFilterWarning;
        if (filterError)   mask |= guikit::kConsoleFilterError;
        if (filterMuted)   mask |= guikit::kConsoleFilterMuted;
        return mask;
    }

    [[nodiscard]] guikit::SyntaxConfig ResolveSyntax() const noexcept {
        switch (syntaxIdx) {
            case 0u: return guikit::SyntaxConfig::Cpp();
            case 1u: return guikit::SyntaxConfig::Python();
            case 2u: return guikit::SyntaxConfig::Matlab();
            case 3u: return guikit::SyntaxConfig::Json();
            default: return guikit::SyntaxConfig::Plain();
        }
    }

    void StartStreamJob() {
        streamingActive = true;
        streamStep = 0;
        streamLastTickSec = keel::monotonic_sec();
        buffer.AppendInfo("Starting 16-channel STFT telemetry capture (press Ctrl+C inside Console to abort)...");
        buffer.AppendStream("  [....................]   0%  frame 0/20");
        buffer.ScrollToBottom();
    }

    void TickStreamJob(guikit::Context& ui) {
        if (!streamingActive) {
            return;
        }
        const keel::f64 now = keel::monotonic_sec();
        if ((now - streamLastTickSec) >= 0.08) {
            streamLastTickSec = now;
            ++streamStep;
            constexpr keel::i32 kTotalSteps = 20;
            const keel::i32 clamped = keel::clamp(streamStep, 0, kTotalSteps);
            char bar[21]{};
            for (keel::i32 i = 0; i < kTotalSteps; ++i) {
                bar[i] = (i < clamped) ? '#' : '.';
            }
            const keel::i32 pct = clamped * 5;
            buffer.AppendStream(ui.Format(
                "\r  [{}] {:3}%  frame {}/{}  ({:.1f} MS/s)",
                keel::StringRef(bar, 20u),
                pct,
                clamped,
                kTotalSteps,
                12.4 + keel::as<keel::f64>(clamped) * 0.15
            ));
            if (streamStep >= kTotalSteps) {
                buffer.AppendStream("\n");
                buffer.AppendInfo("Capture complete: 20/20 frames committed (0 dropped packets).");
                streamingActive = false;
            }
        }
        if (streamingActive) {
            ui.RequestRepaint(2);
        }
    }

    void EvaluateCommand(guikit::Context& ui, const ShowroomContext& ctx, keel::StringRef rawCmd) {
        const keel::StringRef cmd = rawCmd.trim();
        if (cmd.empty()) {
            return;
        }
        if (!autoEchoCommand) {
            buffer.AppendCommand(kPromptLabels[promptIdx], cmd, kPromptVariants[promptVariantIdx]);
        }

        if (cmd == "help" || cmd == "?") {
            buffer.AppendOutput(
                "Available interactive commands:\n"
                "  help      Show this command summary\n"
                "  ansi      Append multi-color ANSI SGR build & test report\n"
                "  status    Inspect ConsoleBuffer O(1) ring/history/zoom metrics\n"
                "  sysinfo   Show active Showroom theme & chrome configuration\n"
                "  stream    Run live '\\r' in-place progress stream (Ctrl+C to abort)\n"
                "  warn      Append a multi-line Warning diagnostic callout\n"
                "  error     Append a multi-line Error diagnostic trace\n"
                "  bench     Burst-append 500 telemetry lines and measure throughput\n"
                "  clear     Clear console transcript (preserves Up/Down history)"
            );
        } else if (cmd == "ansi") {
            EmitSampleAnsiReport();
        } else if (cmd == "clear" || cmd == "cls") {
            streamingActive = false;
            buffer.Clear();
        } else if (cmd == "status") {
            buffer.AppendOutput(ui.Format(
                "ConsoleBuffer {{ lines: {}/{}, history: {}, zoom: {}%, baseOrdinal: {} }}",
                buffer.LineCount(),
                buffer.MaxLines(),
                buffer.History().size(),
                keel::round_i32(buffer.Zoom() * 100.0f),
                buffer.BaseOrdinal()
            ));
        } else if (cmd == "sysinfo") {
            buffer.AppendInfo(ui.Format(
                "Theme: {} | Chrome: {} | Fill: {} | Syntax: {}",
                guikit::ThemePresetName(ctx.previewTheme.preset),
                guikit::ChromeStyleName(ctx.previewTheme.chromeStyle),
                guikit::FillStyleName(ctx.previewTheme.fillStyle),
                kSyntaxLabels[syntaxIdx]
            ));
        } else if (cmd == "stream") {
            StartStreamJob();
        } else if (cmd == "warn") {
            buffer.AppendWarning(
                "Warning [THERMAL-W08]: Sensor Board B reached 78.4 C (soft threshold: 75.0 C).\n"
                "  -> Active fan profile switched to High-Airflow curve."
            );
        } else if (cmd == "error") {
            buffer.AppendError(
                "Error [DMA-E302]: Ring buffer underrun on ADC Channel 3 (expected 4096 samples, got 3584).\n"
                "  at AcquireFrame() [hal/adc_dma.cpp:219]"
            );
        } else if (cmd == "bench") {
            const keel::u64 t0 = keel::monotonic_us();
            for (keel::u32 i = 0u; i < 500u; ++i) {
                buffer.AppendOutput(ui.Format(
                    "[seq={:05}] ch0={:+.4f} V  ch1={:+.4f} V  rms={:.3f} dBFS",
                    evalCounter * 500u + i,
                    0.42 * keel::sin(keel::as<keel::f64>(i) * 0.11),
                    0.31 * keel::cos(keel::as<keel::f64>(i) * 0.07),
                    -12.4 + keel::as<keel::f64>(i % 9u) * 0.25
                ));
            }
            const keel::u64 elapsedUs = keel::monotonic_us() - t0;
            ++evalCounter;
            buffer.AppendInfo(ui.Format("Appended 500 lines in {} us (total lines in ring: {}).", elapsedUs, buffer.LineCount()));
        } else {
            buffer.AppendOutput(ui.Format("[out {}] => evaluated '{}' (ok)", evalCounter++, cmd));
        }
    }

    void HandleTabCompletion(keel::StringRef input, keel::usize cursorByte) {
        const keel::usize clampedCursor = keel::min(cursorByte, input.size());
        keel::usize start = clampedCursor;
        while (start > 0u && IsIdentByte(input[start - 1u])) {
            --start;
        }
        const keel::usize end = clampedCursor;
        const keel::StringRef prefix = input.substr(start, end - start);

        keel::SmallArray<keel::StringRef, 19> matches{};
        for (const keel::StringRef cand : kCompletionSymbols) {
            if (prefix.empty() || cand.starts_with(prefix)) {
                matches.push_back(cand);
            }
        }
        if (!matches.empty()) {
            buffer.SetCompletions(matches.as_ref(), start, end);
        }
    }
};

static ConsoleShowcaseState s_state{};

} // namespace

void RenderConsoleInspector(guikit::Context& ui, ShowroomContext& /*ctx*/) {
    if (auto el = guikit::Element(ui, {.label = "Syntax Highlighting", .layout = guikit::ElementLayout::Top})) {
        guikit::Select(ui, s_state.syntaxIdx, ConsoleShowcaseState::kSyntaxLabels);
    }

    if (auto el = guikit::Element(ui, {.label = "Prompt Prefix", .layout = guikit::ElementLayout::Top})) {
        guikit::Select(ui, s_state.promptIdx, ConsoleShowcaseState::kPromptLabels);
    }

    if (auto el = guikit::Element(ui, {.label = "Prompt Semantic Color", .layout = guikit::ElementLayout::Top})) {
        guikit::Select(ui, s_state.promptVariantIdx, ConsoleShowcaseState::kPromptVariantLabels);
    }

    if (auto el = guikit::Element(ui, {.label = "Frame Style", .layout = guikit::ElementLayout::Top})) {
        guikit::Segmented(ui, s_state.fieldStyleIdx, ConsoleShowcaseState::kFieldStyleLabels);
    }

    if (auto el = guikit::Element(ui, {.label = "Diagnostic Style", .layout = guikit::ElementLayout::Top})) {
        guikit::Segmented(ui, s_state.diagStyleIdx, ConsoleShowcaseState::kDiagStyleLabels);
    }

    if (auto el = guikit::Element(ui, {.label = "Typography Size", .layout = guikit::ElementLayout::Top})) {
        guikit::Segmented(ui, s_state.sizeIdx, ConsoleShowcaseState::kSizeLabels);
    }

    keel::f32 zoomVal = s_state.buffer.Zoom();
    if (auto el = guikit::Element(ui, {.label = "Console Zoom (Ctrl+Wheel)"})) {
        if (guikit::Slider(ui, zoomVal, guikit::ConsoleBuffer::kMinZoom, guikit::ConsoleBuffer::kMaxZoom, {.valueFormat = "{:.2f}x"}).changed) {
            s_state.buffer.SetZoom(zoomVal);
        }
    }

    if (auto el = guikit::Element(ui, {.label = "Max Ring Capacity"})) {
        if (guikit::Slider(ui, s_state.maxLinesLimit, 100, 10000, {.valueFormat = "{} lines"}).changed) {
            s_state.buffer.SetMaxLines(keel::as<keel::usize>(s_state.maxLinesLimit));
        }
    }

    guikit::Separator(ui);

    if (auto el = guikit::Element(ui, {.label = "Read-Only Mode"})) {
        guikit::Switch(ui, s_state.readOnly);
    }
    if (auto el = guikit::Element(ui, {.label = "Show Live Prompt"})) {
        guikit::Switch(ui, s_state.showPrompt);
    }
    if (auto el = guikit::Element(ui, {.label = "Show Line Timestamps"})) {
        guikit::Switch(ui, s_state.showPrefixes);
    }
    if (auto el = guikit::Element(ui, {.label = "Clickable file:line Links"})) {
        guikit::Switch(ui, s_state.clickableLocations);
    }
    if (auto el = guikit::Element(ui, {.label = "Word Wrap"})) {
        guikit::Switch(ui, s_state.wordWrap);
    }
    if (auto el = guikit::Element(ui, {.label = "Auto-Scroll to Bottom"})) {
        guikit::Switch(ui, s_state.autoScroll);
    }
    if (auto el = guikit::Element(ui, {.label = "Simulate Busy (Ctrl+C)"})) {
        guikit::Switch(ui, s_state.manualBusy);
    }
    if (auto el = guikit::Element(ui, {.label = "Inline Search (Ctrl+F)"})) {
        guikit::Switch(ui, s_state.enableSearch);
    }
    if (auto el = guikit::Element(ui, {.label = "Context Menu (RMB)"})) {
        guikit::Switch(ui, s_state.enableContextMenu);
    }
    if (auto el = guikit::Element(ui, {.label = "Auto-Echo Commands"})) {
        guikit::Switch(ui, s_state.autoEchoCommand);
    }
    if (auto el = guikit::Element(ui, {.label = "Allow Zoom (Ctrl+Wheel)"})) {
        guikit::Switch(ui, s_state.enableZoom);
    }
    if (auto el = guikit::Element(ui, {.label = "Disabled"})) {
        guikit::Switch(ui, s_state.disabled);
    }
}

void RenderConsoleStage(guikit::Context& ui, ShowroomContext& ctx) {
    s_state.TickStreamJob(ui);

    const guikit::UiTheme& th = ui.GetTheme();
    const bool isFloatingShell = (th.shellStyle == guikit::ShellStyle::Floating);
    const keel::usize variant = ctx.GetDemoVariant(NavCategory::ViewConsole);
    const auto formFactor = keel::from_underlying<PreviewFormFactor>(ctx.previewFormFactorIdx);
    const bool isPortraitDevice = (formFactor == PreviewFormFactor::PhonePortrait ||
                                   formFactor == PreviewFormFactor::TabletPortrait);
    const bool isBusy = s_state.streamingActive || s_state.manualBusy;
    const keel::u32 activeFilters = s_state.ActiveFilterCount();

    if (auto col = guikit::Column(ui, {
        .gap = th.shell.panelGap,
        .padding = th.shell.windowPadding,
        .width = guikit::SizeMode::Stretch,
        .height = guikit::SizeMode::Stretch
    })) {
        // 1. Top Console Action & Category Filter Toolbar
        if (auto tb = guikit::Toolbar(ui, {.size = guikit::UiSize::Sm})) {
            if (auto filterMenu = guikit::MenuButton(ui, {
                .text = (activeFilters == 6u)
                    ? keel::StringRef("Filter")
                    : ui.Format("Filter ({}/6)", activeFilters),
                .icon = guikit::Icon::Search(),
                .tooltip = "Filter visible ConsoleEntryKind categories",
                .size = guikit::UiSize::Sm,
                .style = (activeFilters == 6u) ? guikit::ButtonStyle::Ghost : guikit::ButtonStyle::Soft,
                .variant = (activeFilters == 6u) ? guikit::UiVariant::Default : guikit::UiVariant::Warning
            })) {
                filterMenu.Section("VISIBLE CATEGORIES");
                filterMenu.Checkbox("Standard Output", s_state.filterOutput,  {.keepOpen = true});
                filterMenu.Checkbox("REPL Commands",   s_state.filterCommand, {.keepOpen = true});
                filterMenu.Checkbox("Info Messages",   s_state.filterInfo,    {.keepOpen = true});
                filterMenu.Checkbox("Warnings",        s_state.filterWarning, {.keepOpen = true});
                filterMenu.Checkbox("Errors",          s_state.filterError,   {.keepOpen = true});
                filterMenu.Checkbox("Muted Notes",     s_state.filterMuted,   {.keepOpen = true});
                filterMenu.Separator();
                if (filterMenu.Item("Show All (6/6)", {.keepOpen = true})) {
                    s_state.filterOutput = s_state.filterCommand = s_state.filterInfo =
                        s_state.filterWarning = s_state.filterError = s_state.filterMuted = true;
                }
                if (filterMenu.Item("Warnings & Errors Only", {.keepOpen = true})) {
                    s_state.filterOutput = s_state.filterCommand = s_state.filterInfo = s_state.filterMuted = false;
                    s_state.filterWarning = s_state.filterError = true;
                }
            }

            tb.Separator();

            if (s_state.streamingActive) {
                if (tb.Action({
                    .text = "Abort",
                    .icon = guikit::Icon::Close(),
                    .tooltip = "Interrupt active stream (or press Ctrl+C inside Console)",
                    .variant = guikit::UiVariant::Danger
                }).clicked) {
                    s_state.streamingActive = false;
                    s_state.buffer.AppendStream("\n");
                    s_state.buffer.AppendMuted("^C — Stream aborted by user.");
                }
            } else {
                if (tb.Action({
                    .text = "Stream",
                    .icon = guikit::Icon::Play(),
                    .tooltip = "Start live '\\r' in-place progress stream",
                    .variant = guikit::UiVariant::Success
                }).clicked) {
                    s_state.StartStreamJob();
                }
            }

            if (tb.Action({.text = "+ANSI", .tooltip = "Append ANSI SGR colored build report", .variant = guikit::UiVariant::Info}).clicked) {
                s_state.EmitSampleAnsiReport();
            }
            if (tb.Action({.text = "+Warn", .tooltip = "Append sample Warning block", .variant = guikit::UiVariant::Warning}).clicked) {
                s_state.EvaluateCommand(ui, ctx, "warn");
            }
            if (tb.Action({.text = "+Err", .tooltip = "Append sample Error block", .variant = guikit::UiVariant::Danger}).clicked) {
                s_state.EvaluateCommand(ui, ctx, "error");
            }
            if (tb.Action({.text = "+500", .tooltip = "Burst-append 500 telemetry lines"}).clicked) {
                s_state.EvaluateCommand(ui, ctx, "bench");
            }

            tb.Spacer();

            if (variant == 1u) {
                tb.Toggle(s_state.dualDiagOnly, {
                    .text = "Alerts",
                    .tooltip = "Filter secondary read-only monitor to Info / Warning / Error",
                    .variant = guikit::UiVariant::Warning
                });
            }

            if (tb.Action({
                .icon = guikit::Icon::Refresh(),
                .square = true,
                .tooltip = "Restore welcome REPL transcript"
            }).clicked) {
                s_state.streamingActive = false;
                s_state.SeedWelcomeTranscript();
            }
            if (tb.Action({
                .icon = guikit::Icon::Trash(),
                .square = true,
                .tooltip = "Clear transcript lines"
            }).clicked) {
                s_state.streamingActive = false;
                s_state.buffer.Clear();
            }
        }

        // 2. Main Console Viewport (Single REPL vs Dual Shared-Buffer SplitView)
        const guikit::Border consoleBorder = isFloatingShell
            ? guikit::Border{}
            : guikit::Border{.width = 0.0f, .radius = 0.0f};

        auto extendConsoleMenu = [&](guikit::MenuScope& menu) {
            if (menu.Item("Copy Full Transcript", {.icon = guikit::Icon::Copy(), .disabled = s_state.buffer.Empty()})) {
                const keel::String all = s_state.buffer.ExportPlainText(s_state.showPrefixes);
                ui.SetClipboardText(all.as_ref());
            }
            if (menu.Item("Emit ANSI Build Report")) {
                s_state.EmitSampleAnsiReport();
            }
        };

        const guikit::ConsoleOptions replOpts{
            .prompt = isBusy
                ? guikit::UiText("K>> ")
                : guikit::UiText(ConsoleShowcaseState::kPromptLabels[s_state.promptIdx]),
            .emptyPlaceholder = "Buffer is empty — type 'help' or click Reset.",
            .promptVariant = isBusy
                ? guikit::UiVariant::Warning
                : ConsoleShowcaseState::kPromptVariants[s_state.promptVariantIdx],
            .syntax = s_state.ResolveSyntax(),
            .diagnosticStyle = (s_state.diagStyleIdx == 0u)
                ? guikit::ConsoleDiagnosticStyle::Callout
                : guikit::ConsoleDiagnosticStyle::TextOnly,
            .filterMask = s_state.ActiveFilterMask(),
            .readOnly = s_state.readOnly,
            .showPrompt = s_state.showPrompt,
            .showPrefixes = s_state.showPrefixes,
            .clickableLocations = s_state.clickableLocations,
            .busy = isBusy,
            .wordWrap = s_state.wordWrap,
            .autoScroll = s_state.autoScroll,
            .enableZoom = s_state.enableZoom,
            .enableSearch = s_state.enableSearch,
            .enableContextMenu = s_state.enableContextMenu,
            .autoEchoCommand = s_state.autoEchoCommand,
            .contextMenu = extendConsoleMenu,
            .disabled = s_state.disabled,
            .size = ConsoleShowcaseState::kSizeValues[s_state.sizeIdx],
            .width = guikit::SizeMode::Stretch,
            .height = guikit::SizeMode::Stretch,
            .style = ConsoleShowcaseState::kFieldStyles[s_state.fieldStyleIdx],
            .border = consoleBorder
        };

        guikit::ConsoleResponse resp{};

        guikit::ConsoleResponse monitorResp{};

        if (variant == 0u) {
            resp = guikit::Console(ui, s_state.buffer, replOpts);
        } else {
            const guikit::ConsoleBuffer& constBuf = s_state.buffer;
            if (auto split = guikit::SplitView(ui, s_state.dualSplitRatio, {
                .orientation = isPortraitDevice
                    ? guikit::Orientation::Vertical
                    : guikit::Orientation::Horizontal,
                .minFirstSize = isPortraitDevice ? 110.0f : 150.0f,
                .minSecondSize = isPortraitDevice ? 90.0f : 130.0f,
                .width = guikit::SizeMode::Stretch,
                .height = guikit::SizeMode::Stretch
            })) {
                if (auto leftPane = split.First()) {
                    resp = guikit::Console(ui, s_state.buffer, replOpts);
                }
                if (auto rightPane = split.Second()) {
                    guikit::ConsoleOptions monitorOpts = replOpts;
                    monitorOpts.readOnly = true;
                    monitorOpts.showPrompt = false;
                    monitorOpts.wordWrap = true;
                    monitorOpts.emptyPlaceholder = "No matching diagnostic entries.";
                    if (s_state.dualDiagOnly) {
                        monitorOpts.filterMask = keel::as<keel::u8>(
                            guikit::kConsoleFilterInfo |
                            guikit::kConsoleFilterWarning |
                            guikit::kConsoleFilterError
                        );
                    }
                    monitorResp = guikit::Console(ui, constBuf, monitorOpts);
                }
            }
        }

        const guikit::ConsoleResponse& locResp = resp.locationClicked ? resp : monitorResp;
        if (locResp.locationClicked) {
            guikit::ShowToast(ui, {
                .title = "Open Source Location",
                .message = (locResp.clickedColumn > 0u)
                    ? ui.Format("{}:{}:{}", locResp.clickedFile, locResp.clickedLine, locResp.clickedColumn)
                    : ui.Format("{}:{}", locResp.clickedFile, locResp.clickedLine),
                .variant = guikit::UiVariant::Info,
                .duration = 3.0f
            });
        }

        if (resp.submitted) {
            s_state.EvaluateCommand(ui, ctx, resp.submittedCommand);
        }
        if (resp.completionRequested) {
            s_state.HandleTabCompletion(resp.completionInput, resp.completionCursor);
        }
        if (resp.interruptRequested) {
            s_state.streamingActive = false;
            s_state.manualBusy = false;
            s_state.buffer.AppendStream("\n");
            s_state.buffer.AppendMuted("^C — Execution interrupted (SIGINT).");
        }

        // 3. Bottom Telemetry Status Strip
        if (auto sb = guikit::StatusBar(ui, {.size = guikit::UiSize::Sm})) {
            guikit::Tag(ui, isBusy ? "BUSY (Ctrl+C)" : (s_state.readOnly ? "READ-ONLY" : "REPL READY"), {
                .size = guikit::UiSize::Xs,
                .variant = isBusy
                    ? guikit::UiVariant::Warning
                    : (s_state.readOnly ? guikit::UiVariant::Secondary : guikit::UiVariant::Success)
            });
            guikit::Text(ui, ui.Format(
                "Lines: {}/{}   History: {}   Zoom: {}%",
                s_state.buffer.LineCount(),
                s_state.buffer.MaxLines(),
                s_state.buffer.History().size(),
                keel::round_i32(s_state.buffer.Zoom() * 100.0f)
            ), {.role = guikit::TextRole::BodySmall});

            sb.Spacer();

            if (sb.Action({
                .text = "Bottom",
                .icon = guikit::Icon::ChevronDown(),
                .tooltip = "Programmatic ConsoleBuffer::ScrollToBottom() across all bound views"
            }).clicked) {
                s_state.buffer.ScrollToBottom();
            }
            if (sb.Action({
                .text = "Focus Prompt",
                .icon = guikit::Icon::Edit(),
                .tooltip = "Programmatic ConsoleBuffer::RequestFocus()"
            }).clicked) {
                s_state.buffer.RequestFocus();
            }
        }
    }
}

keel::String GenerateConsoleCode(const ShowroomContext& ctx) {
    keel::StringRef synExpr = "guikit::SyntaxConfig::Cpp()";
    switch (s_state.syntaxIdx) {
        case 1u: synExpr = "guikit::SyntaxConfig::Python()"; break;
        case 2u: synExpr = "guikit::SyntaxConfig::Matlab()"; break;
        case 3u: synExpr = "guikit::SyntaxConfig::Json()";   break;
        case 4u: synExpr = "guikit::SyntaxConfig::Plain()";  break;
        default: break;
    }

    const keel::StringRef diagExpr = (s_state.diagStyleIdx == 0u)
        ? "guikit::ConsoleDiagnosticStyle::Callout"
        : "guikit::ConsoleDiagnosticStyle::TextOnly";
    const keel::StringRef promptStr = ConsoleShowcaseState::kPromptLabels[s_state.promptIdx];
    const keel::StringRef promptVar = VariantName(ConsoleShowcaseState::kPromptVariants[s_state.promptVariantIdx]);
    const keel::StringRef sizeStr   = SizeName(ConsoleShowcaseState::kSizeValues[s_state.sizeIdx]);
    const keel::u8 mask = s_state.ActiveFilterMask();
    const keel::String filterLine = (mask != guikit::kConsoleFilterAll)
        ? keel::format("    .filterMask = 0x{:02X}u,\n", mask)
        : keel::String{};

    keel::String bufSetup{};
    if (s_state.maxLinesLimit != 5000) {
        bufSetup.append(keel::format("consoleBuf.SetMaxLines({}u);\n", s_state.maxLinesLimit).as_ref());
    }
    if (keel::abs(s_state.buffer.Zoom() - 1.0f) > 0.01f) {
        bufSetup.append(keel::format("consoleBuf.SetZoom({:.2f}f);\n", s_state.buffer.Zoom()).as_ref());
    }

    keel::String extraFlags{};
    if (!s_state.showPrefixes)       extraFlags.append("    .showPrefixes = false,\n");
    if (!s_state.clickableLocations) extraFlags.append("    .clickableLocations = false,\n");
    if (!s_state.enableZoom)         extraFlags.append("    .enableZoom = false,\n");
    if (!s_state.enableSearch)       extraFlags.append("    .enableSearch = false,\n");
    if (!s_state.enableContextMenu)  extraFlags.append("    .enableContextMenu = false,\n");
    if (!s_state.autoEchoCommand)    extraFlags.append("    .autoEchoCommand = false,\n");
    if (s_state.disabled)            extraFlags.append("    .disabled = true,\n");
    const keel::String styleLine = (s_state.fieldStyleIdx != 0u)
        ? keel::format("    .style = guikit::FieldStyle::{}\n", ConsoleShowcaseState::kFieldStyleLabels[s_state.fieldStyleIdx])
        : keel::String{};

    if (ctx.GetDemoVariant(NavCategory::ViewConsole) == 1u) {
        const auto formFactor = keel::from_underlying<PreviewFormFactor>(ctx.previewFormFactorIdx);
        const bool isPortrait = (formFactor == PreviewFormFactor::PhonePortrait ||
                                 formFactor == PreviewFormFactor::TabletPortrait);
        const keel::StringRef orientStr = isPortrait
            ? "guikit::Orientation::Vertical"
            : "guikit::Orientation::Horizontal";
        const keel::StringRef rightMask = s_state.dualDiagOnly
            ? "guikit::kConsoleFilterInfo | guikit::kConsoleFilterWarning | guikit::kConsoleFilterError"
            : "guikit::kConsoleFilterAll";

        return keel::format(
            "// Shared ConsoleBuffer rendered simultaneously as interactive REPL + read-only alert monitor:\n"
            "// guikit::ConsoleBuffer consoleBuf;\n"
            "{}"
            "const guikit::ConsoleBuffer& readOnlyRef = consoleBuf;\n"
            "if (auto split = guikit::SplitView(ui, splitRatio, {{.orientation = {}}})) {{\n"
            "    if (auto left = split.First()) {{\n"
            "        auto resp = guikit::Console(ui, consoleBuf, {{\n"
            "            .prompt = \"{}\",\n"
            "            .promptVariant = guikit::UiVariant::{},\n"
            "            .syntax = {},\n"
            "            .diagnosticStyle = {},\n"
            "{}"
            "            .readOnly = {},\n"
            "            .showPrompt = {},\n"
            "            .wordWrap = {},\n"
            "            .autoScroll = {},\n"
            "{}"
            "            .size = guikit::UiSize::{}{}\n"
            "{}"
            "        }});\n"
            "        if (resp.submitted) EvaluateRepl(consoleBuf, resp.submittedCommand);\n"
            "    }}\n"
            "    if (auto right = split.Second()) {{\n"
            "        guikit::Console(ui, readOnlyRef, {{\n"
            "            .filterMask = {},\n"
            "            .wordWrap = true,\n"
            "            .size = guikit::UiSize::{}\n"
            "        }});\n"
            "    }}\n"
            "}}",
            bufSetup,
            orientStr,
            promptStr,
            promptVar,
            synExpr,
            diagExpr,
            filterLine,
            s_state.readOnly ? "true" : "false",
            s_state.showPrompt ? "true" : "false",
            s_state.wordWrap ? "true" : "false",
            s_state.autoScroll ? "true" : "false",
            extraFlags,
            sizeStr,
            styleLine.empty() ? "" : ",",
            styleLine,
            rightMask,
            sizeStr
        );
    }

    return keel::format(
        "// Persistent ConsoleBuffer (decoupled from immediate-mode view):\n"
        "// guikit::ConsoleBuffer consoleBuf;\n"
        "{}"
        "auto resp = guikit::Console(ui, consoleBuf, {{\n"
        "    .prompt = \"{}\",\n"
        "    .promptVariant = guikit::UiVariant::{},\n"
        "    .syntax = {},\n"
        "    .diagnosticStyle = {},\n"
        "{}"
        "    .readOnly = {},\n"
        "    .showPrompt = {},\n"
        "    .busy = isTaskRunning,\n"
        "    .wordWrap = {},\n"
        "    .autoScroll = {},\n"
        "{}"
        "    .size = guikit::UiSize::{}{}\n"
        "{}"
        "}});\n"
        "if (resp.submitted) {{\n"
        "    EvaluateRepl(consoleBuf, resp.submittedCommand);\n"
        "}}\n"
        "if (resp.locationClicked) {{\n"
        "    OpenSourceFile(resp.clickedFile, resp.clickedLine, resp.clickedColumn);\n"
        "}}\n"
        "if (resp.completionRequested) {{\n"
        "    consoleBuf.SetCompletions(candidates, tokStart, resp.completionCursor);\n"
        "}}\n"
        "if (resp.interruptRequested) {{\n"
        "    AbortRunningTask();\n"
        "}}",
        bufSetup,
        promptStr,
        promptVar,
        synExpr,
        diagExpr,
        filterLine,
        s_state.readOnly ? "true" : "false",
        s_state.showPrompt ? "true" : "false",
        s_state.wordWrap ? "true" : "false",
        s_state.autoScroll ? "true" : "false",
        extraFlags,
        sizeStr,
        styleLine.empty() ? "" : ",",
        styleLine
    );
}

} // namespace guikit::showroom
