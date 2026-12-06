#include "../showroom_context.hpp"
#include "guikit/overlays/command_palette.hpp"

namespace guikit::showroom {

namespace {

struct CommandPaletteDemoState {
    bool open = false;
    bool autoWidth = true;
    keel::f32 width = 660.0f;
    keel::i32 maxVisible = 8;
    keel::f32 backdropOpacity = 0.55f;
    bool closeOnBackdrop = true;
    bool closeOnEscape = true;
    bool showFooter = true;
    bool confineToStage = false;
    keel::FixedString<160> lastCommand = "None (press Ctrl+K or click Open)";
};

CommandPaletteDemoState s_cp;

} // namespace

void RenderCommandPaletteInspector(guikit::Context& ui, ShowroomContext& ctx) {
    if (auto el = guikit::Element(ui, {.label = "Control Size"})) {
        guikit::StepSlider(ui, ctx.controlsSize, {.showTicks = true, .showLabels = true, .includeNone = true});
    }
    if (auto el = guikit::Element(ui, {.label = "Auto-Fit Content Width"})) {
        guikit::Switch(ui, s_cp.autoWidth);
    }
    if (auto el = guikit::Element(ui, {.label = "Custom Palette Width", .disabled = s_cp.autoWidth})) {
        guikit::Slider(ui, s_cp.width, 380.0f, 820.0f, {.valueFormat = "{:.0f} px", .step = 10.0f});
    }
    if (auto el = guikit::Element(ui, {.label = "Max Visible Rows"})) {
        guikit::Slider(ui, s_cp.maxVisible, 3, 12, {.valueFormat = "{} rows", .step = 1});
    }
    if (auto el = guikit::Element(ui, {.label = "Backdrop Dimming"})) {
        guikit::Slider(ui, s_cp.backdropOpacity, 0.0f, 0.90f, {.valueFormat = "{:.2f}", .step = 0.05f});
    }
    if (auto el = guikit::Element(ui, {.label = "Close on Backdrop Click"})) {
        guikit::Switch(ui, s_cp.closeOnBackdrop);
    }
    if (auto el = guikit::Element(ui, {.label = "Close on Escape Key"})) {
        guikit::Switch(ui, s_cp.closeOnEscape);
    }
    if (auto el = guikit::Element(ui, {.label = "Show Footer Hints"})) {
        guikit::Switch(ui, s_cp.showFooter);
    }
    if (auto el = guikit::Element(ui, {.label = "Confine Palette to Stage"})) {
        guikit::Switch(ui, s_cp.confineToStage);
    }
}

void RenderCommandPaletteStage(guikit::Context& ui, ShowroomContext& ctx) {
    if (ui.ConsumeAction(guikit::KeyAction::CommandPalette)) {
        s_cp.open = !s_cp.open;
    }

    if (auto stageCol = guikit::Column(ui, {
        .gap = 14.0f,
        .align = guikit::Alignment::Center,
        .justify = guikit::Justify::Center
    })) {
        if (guikit::Button(ui, {
            .text = ui.Format("{}...", ui.FormatTooltip("Open Command Palette", guikit::KeyAction::CommandPalette)),
            .icon = guikit::Icon::Search(),
            .variant = guikit::UiVariant::Primary
        }).clicked) {
            s_cp.open = true;
        }
        guikit::Text(ui, s_cp.lastCommand.as_ref(), {
            .role = guikit::TextRole::BodySmall,
            .variant = guikit::UiVariant::Secondary
        });
    }

    static const keel::StaticArray<guikit::CommandPaletteItem, 6> kPaletteCommands = {{
        {.text = "Open Workspace Settings", .category = "Dialog",    .description = "Configure workspace preferences",        .chord = guikit::KeyChord::Primary(guikit::Key::E), .icon = guikit::Icon::Settings()},
        {.text = "Show Info Notification",  .category = "Toast",     .description = "Display an informational toast",         .chord = guikit::KeyChord(guikit::Key::I, false, false, true), .icon = guikit::Icon::Flash()},
        {.text = "Toggle Bookmark",         .category = "Workspace", .description = "Pin or unpin the current item",          .chord = guikit::KeyChord::Primary(guikit::Key::M), .icon = guikit::Icon::Check()},
        {.text = "Copy Configuration",      .category = "Clipboard", .description = "Copy JSON settings to clipboard",        .action = guikit::KeyAction::Copy,                  .icon = guikit::Icon::Copy()},
        {.text = "Reset Layout",            .category = "View",      .description = "Restore default panel arrangement",      .chord = guikit::KeyChord(guikit::Key::R, false, false, true), .icon = guikit::Icon::Refresh()},
        {.text = "Delete Selected Item...", .category = "Danger",    .description = "Permanently remove the active item",     .action = guikit::KeyAction::DeleteNextChar,        .icon = guikit::Icon::Trash()}
    }};

    auto cpRes = guikit::CommandPalette(ui, s_cp.open, kPaletteCommands, {
        .placeholder = "Type a command or search...",
        .width = s_cp.autoWidth ? keel::kNullOpt : keel::Optional<keel::f32>(s_cp.width),
        .maxVisibleItems = keel::as<keel::u32>(keel::max(1, s_cp.maxVisible)),
        .backdropOpacity = s_cp.backdropOpacity,
        .closeOnBackdropClick = s_cp.closeOnBackdrop,
        .closeOnEscape = s_cp.closeOnEscape,
        .showFooterHints = s_cp.showFooter,
        .confineToParent = s_cp.confineToStage,
        .size = ctx.controlsSize
    });

    if (cpRes.changed && cpRes.selectedIndex >= 0 && keel::as<keel::usize>(cpRes.selectedIndex) < kPaletteCommands.size()) {
        const auto& cmd = kPaletteCommands[keel::as<keel::usize>(cpRes.selectedIndex)];
        s_cp.lastCommand = keel::format_fixed<160>("Executed: [{}] {}", cmd.category, cmd.text.text);
    }
}

keel::String GenerateCommandPaletteCode(const ShowroomContext& ctx) {
    const auto szPrefix = FormatUiSizePrefix(ctx.controlsSize);
    const keel::String widthLine = s_cp.autoWidth
        ? keel::String::from("    .width = keel::kNullOpt,\n")
        : keel::format("    .width = {:.1f}f,\n", s_cp.width);
    return keel::format(
        "if (ui.ConsumeAction(guikit::KeyAction::CommandPalette) ||\n"
        "    guikit::Button(ui, {{.text = ui.FormatTooltip(\"Open Command Palette\", guikit::KeyAction::CommandPalette), .icon = guikit::Icon::Search()}}).clicked) {{\n"
        "    commandPaletteOpen = !commandPaletteOpen;\n"
        "}}\n\n"
        "auto cpRes = guikit::CommandPalette(ui, commandPaletteOpen, kPaletteCommands, {{\n"
        "    .placeholder = \"Type a command or search...\",\n"
        "{}"
        "    .maxVisibleItems = {},\n"
        "    .backdropOpacity = {:.2f}f,\n"
        "    .closeOnBackdropClick = {},\n"
        "    .closeOnEscape = {},\n"
        "    .showFooterHints = {},\n"
        "    .confineToParent = {}{}\n"
        "}});",
        widthLine,
        keel::max(1, s_cp.maxVisible),
        s_cp.backdropOpacity,
        s_cp.closeOnBackdrop ? "true" : "false",
        s_cp.closeOnEscape ? "true" : "false",
        s_cp.showFooter ? "true" : "false",
        s_cp.confineToStage ? "true" : "false",
        szPrefix
    );
}

} // namespace guikit::showroom
