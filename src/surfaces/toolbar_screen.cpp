#include "../showroom_context.hpp"

namespace guikit::showroom {

namespace {
struct ToolbarDemoState {
    guikit::ToolbarStyle style = guikit::ToolbarStyle::Surface;
    guikit::ButtonStyle buttonStyle = guikit::ButtonStyle::Ghost;
    guikit::Orientation orientation = guikit::Orientation::Horizontal;
    guikit::ToolbarOverflow overflow = guikit::ToolbarOverflow::AutoCompact;
    bool showBadges = true;
    bool squareIcons = false;
    keel::i32 activeTool = 0;
    bool snapToGrid = true;
    bool livePreview = false;
    bool syncEnabled = true;
    keel::i32 syncMode = 0;
};
ToolbarDemoState s_tb;

constexpr keel::StringRef StyleEnumName(guikit::ToolbarStyle s) noexcept {
    switch (s) {
        case guikit::ToolbarStyle::Header:   return "Header";
        case guikit::ToolbarStyle::Floating: return "Floating";
        default:                             return "Surface";
    }
}

constexpr keel::StringRef OverflowEnumName(guikit::ToolbarOverflow o) noexcept {
    switch (o) {
        case guikit::ToolbarOverflow::Scroll: return "Scroll";
        case guikit::ToolbarOverflow::Wrap:   return "Wrap";
        case guikit::ToolbarOverflow::Clip:   return "Clip";
        default:                              return "AutoCompact";
    }
}
} // namespace

void RenderToolbarInspector(guikit::Context& ui, ShowroomContext& ctx) {
    static constexpr keel::StaticArray<keel::StringRef, 3> kStyleLabels = {"Surface", "Header", "Floating"};
    keel::usize styleIdx = (s_tb.style == guikit::ToolbarStyle::Header)
        ? 1
        : (s_tb.style == guikit::ToolbarStyle::Floating ? 2 : 0);
    if (auto el = guikit::Element(ui, {.label = "Toolbar Style", .layout = guikit::ElementLayout::Stacked})) {
        if (guikit::Segmented(ui, styleIdx, kStyleLabels).changed) {
            s_tb.style = (styleIdx == 1)
                ? guikit::ToolbarStyle::Header
                : (styleIdx == 2 ? guikit::ToolbarStyle::Floating : guikit::ToolbarStyle::Surface);
        }
    }

    static constexpr keel::StaticArray<keel::StringRef, 4> kBtnStyleLabels = {"Ghost", "Default", "Soft", "Outline"};
    keel::usize btnStyleIdx = 0;
    if (s_tb.buttonStyle == guikit::ButtonStyle::Default) btnStyleIdx = 1;
    else if (s_tb.buttonStyle == guikit::ButtonStyle::Soft) btnStyleIdx = 2;
    else if (s_tb.buttonStyle == guikit::ButtonStyle::Outline) btnStyleIdx = 3;
    if (auto el = guikit::Element(ui, {.label = "Button Style", .layout = guikit::ElementLayout::Stacked})) {
        if (guikit::Segmented(ui, btnStyleIdx, kBtnStyleLabels).changed) {
            switch (btnStyleIdx) {
                case 1:  s_tb.buttonStyle = guikit::ButtonStyle::Default; break;
                case 2:  s_tb.buttonStyle = guikit::ButtonStyle::Soft;    break;
                case 3:  s_tb.buttonStyle = guikit::ButtonStyle::Outline; break;
                default: s_tb.buttonStyle = guikit::ButtonStyle::Ghost;   break;
            }
        }
    }

    static constexpr keel::StaticArray<keel::StringRef, 2> kOrientLabels = {"Horizontal", "Vertical"};
    keel::usize orientIdx = (s_tb.orientation == guikit::Orientation::Vertical) ? 1 : 0;
    if (auto el = guikit::Element(ui, {.label = "Orientation", .layout = guikit::ElementLayout::Stacked})) {
        if (guikit::Segmented(ui, orientIdx, kOrientLabels).changed) {
            s_tb.orientation = (orientIdx == 1)
                ? guikit::Orientation::Vertical
                : guikit::Orientation::Horizontal;
        }
    }

    if (s_tb.orientation == guikit::Orientation::Horizontal) {
        static constexpr keel::StaticArray<keel::StringRef, 4> kOverflowLabels = {"Compact", "Scroll", "Wrap", "Clip"};
        keel::usize overflowIdx = keel::as<keel::usize>(s_tb.overflow);
        if (auto el = guikit::Element(ui, {.label = "Overflow Policy", .layout = guikit::ElementLayout::Stacked})) {
            if (guikit::Segmented(ui, overflowIdx, kOverflowLabels).changed) {
                s_tb.overflow = keel::from_underlying<guikit::ToolbarOverflow>(overflowIdx);
            }
        }
    }

    if (auto el = guikit::Element(ui, {.label = "Toolbar Size"})) {
        guikit::StepSlider(ui, ctx.controlsSize, {.showTicks = true, .showLabels = true, .includeNone = true});
    }
    ctx.RenderVariantPicker(ui);

    if (auto el = guikit::Element(ui, {.label = "Icon-Only Square Tools"})) {
        guikit::Switch(ui, s_tb.squareIcons);
    }
    if (auto el = guikit::Element(ui, {.label = "Show Action Badges"})) {
        guikit::Switch(ui, s_tb.showBadges);
    }
}

void RenderToolbarStage(guikit::Context& ui, ShowroomContext& ctx) {
    const bool isVert = (s_tb.orientation == guikit::Orientation::Vertical);
    const bool isSq = s_tb.squareIcons || isVert;
    const bool isFloating = (s_tb.style == guikit::ToolbarStyle::Floating);
    const bool isSurface = (s_tb.style == guikit::ToolbarStyle::Surface);

    const guikit::UiVariant toolVar = (ctx.btnVariant == guikit::UiVariant::Ghost)
        ? guikit::UiVariant::Primary
        : ctx.btnVariant;

    auto renderToolbarWidget = [&]() {
        if (auto tb = guikit::Toolbar(ui, {
            .style = s_tb.style,
            .orientation = s_tb.orientation,
            .overflow = s_tb.overflow,
            .buttonStyle = s_tb.buttonStyle,
            .size = ctx.controlsSize
        })) {
            tb.Option(s_tb.activeTool, 0, {
                .text = "Select",
                .icon = guikit::Icon::Check(),
                .square = isSq,
                .tooltip = "Select Tool (V)",
                .variant = toolVar
            });
            tb.Option(s_tb.activeTool, 1, {
                .text = "Pan",
                .icon = guikit::Icon::Folder(),
                .square = isSq,
                .tooltip = "Pan Viewport (H)",
                .variant = toolVar
            });
            tb.Option(s_tb.activeTool, 2, {
                .text = "Measure",
                .icon = guikit::Icon::Search(),
                .square = isSq,
                .tooltip = "Measure Cursor (M)",
                .variant = toolVar
            });

            tb.Separator();

            tb.Toggle(s_tb.snapToGrid, {
                .text = "Snap",
                .icon = guikit::Icon::Settings(),
                .square = isSq,
                .tooltip = "Toggle Grid Snapping",
                .variant = guikit::UiVariant::Info
            });
            tb.Toggle(s_tb.livePreview, {
                .text = s_tb.livePreview ? "Live" : "Preview",
                .icon = s_tb.livePreview ? guikit::Icon::Pause() : guikit::Icon::Play(),
                .square = isSq,
                .badge = (s_tb.showBadges && s_tb.livePreview) ? "LIVE" : "",
                .tooltip = "Toggle Live Preview",
                .variant = s_tb.livePreview ? guikit::UiVariant::Success : guikit::UiVariant::Warning
            });

            static constexpr keel::StaticArray<keel::StringRef, 3> kSyncModes = {
                "Auto Sync", "Manual Sync", "Offline"
            };
            tb.SplitToggle(s_tb.syncEnabled, s_tb.syncMode, kSyncModes, {
                .text = kSyncModes[keel::as<keel::usize>(keel::clamp(s_tb.syncMode, 0, 2))],
                .icon = guikit::Icon::Flash(),
                .square = isSq,
                .tooltip = "Toggle Sync & Select Mode"
            });

            tb.Separator();

            tb.Dropdown({
                .text = "Export",
                .icon = guikit::Icon::Save(),
                .square = isSq,
                .badge = s_tb.showBadges ? "3" : "",
                .tooltip = "Export Snapshot"
            }, {
                {.text = "Export Vector SVG...",   .chord = guikit::KeyChord::Primary(guikit::Key::E),       .icon = guikit::Icon::Folder()},
                {.text = "Export JSON Data...",    .chord = guikit::KeyChord::Primary(guikit::Key::E, true), .icon = guikit::Icon::Copy(), .separatorAfter = true},
                {.text = "Copy Clipboard Summary", .action = guikit::KeyAction::Copy,                        .icon = guikit::Icon::Check()}
            });

            if (isFloating) {
                tb.Separator();
            } else {
                tb.Spacer();
            }
            if (tb.Action({
                .text = "Reset",
                .icon = guikit::Icon::Refresh(),
                .square = isSq,
                .tooltip = "Reset Toolbar State"
            }).clicked) {
                s_tb.activeTool = 0;
                s_tb.snapToGrid = true;
                s_tb.livePreview = false;
                s_tb.syncEnabled = true;
                s_tb.syncMode = 0;
            }
        }
    };

    auto renderStatusBody = [&]() {
        static constexpr keel::StaticArray<keel::StringRef, 3> kToolNames = {"Select", "Pan", "Measure"};
        static constexpr keel::StaticArray<keel::StringRef, 3> kSyncNames = {"Auto Sync", "Manual Sync", "Offline"};
        const keel::usize toolIdx = keel::as<keel::usize>(keel::clamp(s_tb.activeTool, 0, 2));
        const keel::usize syncIdx = keel::as<keel::usize>(keel::clamp(s_tb.syncMode, 0, 2));

        if (auto center = guikit::Column(ui, {
            .gap = 8.0f,
            .padding = guikit::Padding::All(20.0f),
            .align = guikit::Alignment::Center,
            .justify = guikit::Justify::Center,
            .width = guikit::SizeMode::Stretch,
            .height = guikit::SizeMode::Stretch
        })) {
            guikit::Text(ui, ui.Format(
                "Tool: {}  |  Snap: {}  |  Preview: {}  |  Sync: {} ({})",
                kToolNames[toolIdx],
                s_tb.snapToGrid ? "ON" : "OFF",
                s_tb.livePreview ? "Live" : "Paused",
                s_tb.syncEnabled ? "ON" : "OFF",
                kSyncNames[syncIdx]
            ), {
                .role = guikit::TextRole::BodySmall,
                .variant = guikit::UiVariant::Muted
            });
        }
    };

    auto renderShellContent = [&]() {
        if (isSurface) {
            // Standalone shell panel: separate from workspace Card in Floating, flush in Docked
            renderToolbarWidget();
            if (auto workspace = guikit::Card(ui, {
                .gap = 0.0f,
                .padding = guikit::Padding{},
                .width = guikit::SizeMode::Stretch,
                .height = guikit::SizeMode::Stretch
            })) {
                renderStatusBody();
            }
        } else if (isFloating) {
            // Compact floating tool palette hovering inside the workspace Card
            if (auto workspace = guikit::Card(ui, {
                .gap = 0.0f,
                .padding = guikit::Padding::All(12.0f),
                .width = guikit::SizeMode::Stretch,
                .height = guikit::SizeMode::Stretch
            })) {
                if (isVert) {
                    if (auto stage = guikit::Row(ui, {
                        .gap = 0.0f,
                        .align = guikit::Alignment::Center,
                        .width = guikit::SizeMode::Stretch,
                        .height = guikit::SizeMode::Stretch
                    })) {
                        renderToolbarWidget();
                        renderStatusBody();
                    }
                } else {
                    if (auto stage = guikit::Column(ui, {
                        .gap = 0.0f,
                        .align = guikit::Alignment::Center,
                        .width = guikit::SizeMode::Stretch,
                        .height = guikit::SizeMode::Stretch
                    })) {
                        renderToolbarWidget();
                        renderStatusBody();
                    }
                }
            }
        } else {
            // Integrated flush header strip docked inside the workspace Card
            if (auto workspace = guikit::Card(ui, {
                .gap = 0.0f,
                .padding = guikit::Padding{},
                .width = guikit::SizeMode::Stretch,
                .height = guikit::SizeMode::Stretch,
                .clipChildren = true
            })) {
                if (isVert) {
                    if (auto split = guikit::Row(ui, {
                        .gap = 0.0f,
                        .width = guikit::SizeMode::Stretch,
                        .height = guikit::SizeMode::Stretch
                    })) {
                        renderToolbarWidget();
                        renderStatusBody();
                    }
                } else {
                    renderToolbarWidget();
                    renderStatusBody();
                }
            }
        }
    };

    if (isVert && isSurface) {
        if (auto shellRow = guikit::Row(ui, {
            .width = guikit::SizeMode::Stretch,
            .height = guikit::SizeMode::Stretch,
            .shell = true
        })) {
            renderShellContent();
        }
    } else {
        if (auto shellCol = guikit::Column(ui, {
            .width = guikit::SizeMode::Stretch,
            .height = guikit::SizeMode::Stretch,
            .shell = true
        })) {
            renderShellContent();
        }
    }
}

keel::String GenerateToolbarCode(const ShowroomContext& ctx) {
    const bool isVert = (s_tb.orientation == guikit::Orientation::Vertical);
    const bool isSq = s_tb.squareIcons || isVert;
    const guikit::UiVariant toolVar = (ctx.btnVariant == guikit::UiVariant::Ghost)
        ? guikit::UiVariant::Primary
        : ctx.btnVariant;
    const bool isSurface = (s_tb.style == guikit::ToolbarStyle::Surface);
    const bool isFloating = (s_tb.style == guikit::ToolbarStyle::Floating);
    const keel::StringRef sqStr = isSq ? "true" : "false";
    const keel::StringRef varStr = VariantName(toolVar);
    const keel::String shellHeader = isSurface
        ? keel::format(
            "// theme.SetShellStyle(guikit::ShellStyle::{});\n"
            "if (auto shell = guikit::{}(ui, {{.shell = true}})) {{\n",
            (ctx.studio.shellStyle == guikit::ShellStyle::Floating) ? "Floating" : "Docked",
            isVert ? "Row" : "Column"
        )
        : keel::String{};
    const keel::StringRef ind = isSurface ? "    " : "";
    const keel::StringRef shellFooter = isSurface ? "\n}" : "";
    return keel::format(
        "{}"
        "{}if (auto tb = guikit::Toolbar(ui, {{\n"
        "{}    .style = guikit::ToolbarStyle::{},\n"
        "{}    .orientation = guikit::Orientation::{},\n"
        "{}    .overflow = guikit::ToolbarOverflow::{},\n"
        "{}    .buttonStyle = guikit::ButtonStyle::{}{}\n"
        "{}}})) {{\n"
        "{}    tb.Option(activeTool, 0, {{.text = \"Select\",  .icon = guikit::Icon::Check(),  .variant = guikit::UiVariant::{}, .square = {}}});\n"
        "{}    tb.Option(activeTool, 1, {{.text = \"Pan\",     .icon = guikit::Icon::Folder(), .variant = guikit::UiVariant::{}, .square = {}}});\n"
        "{}    tb.Option(activeTool, 2, {{.text = \"Measure\", .icon = guikit::Icon::Search(), .variant = guikit::UiVariant::{}, .square = {}}});\n"
        "{}    tb.Separator();\n"
        "{}    tb.Toggle(snapToGrid,  {{.text = \"Snap\",    .icon = guikit::Icon::Settings(), .variant = guikit::UiVariant::Info,    .square = {}}});\n"
        "{}    tb.Toggle(livePreview, {{.text = \"Preview\", .icon = guikit::Icon::Play(),     .variant = guikit::UiVariant::Success, .square = {}}});\n"
        "{}    tb.SplitToggle(syncEnabled, syncMode, {{\"Auto Sync\", \"Manual Sync\", \"Offline\"}}, {{\n"
        "{}        .text = \"Auto Sync\", .icon = guikit::Icon::Flash(), .square = {}\n"
        "{}    }});\n"
        "{}    tb.Separator();\n"
        "{}    auto menu = tb.Dropdown({{.text = \"Export\"{}}}, {{\n"
        "{}        {{.text = \"Export Vector SVG...\", .chord = guikit::KeyChord::Primary(guikit::Key::E), .icon = guikit::Icon::Folder()}},\n"
        "{}        {{.text = \"Copy Summary\",         .action = guikit::KeyAction::Copy,                  .icon = guikit::Icon::Check()}}\n"
        "{}    }});\n"
        "{}    {}\n"
        "{}    if (tb.Action({{.text = \"Reset\", .icon = guikit::Icon::Refresh(), .square = {}}}).clicked) {{ /* ... */ }}\n"
        "{}}}"
        "{}",
        shellHeader,
        ind,
        ind, StyleEnumName(s_tb.style),
        ind, isVert ? "Vertical" : "Horizontal",
        ind, OverflowEnumName(s_tb.overflow),
        ind, ButtonStyleEnumName(s_tb.buttonStyle), FormatUiSizePrefix(ctx.controlsSize),
        ind,
        ind, varStr, sqStr,
        ind, varStr, sqStr,
        ind, varStr, sqStr,
        ind,
        ind, sqStr,
        ind, sqStr,
        ind,
        ind, sqStr,
        ind,
        ind,
        ind, s_tb.showBadges ? ", .badge = \"3\"" : "",
        ind,
        ind,
        ind,
        ind, isFloating ? "tb.Separator();" : "tb.Spacer();",
        ind, sqStr,
        ind,
        shellFooter
    );
}

} // namespace guikit::showroom
