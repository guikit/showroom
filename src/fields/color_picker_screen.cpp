#include "../showroom_context.hpp"

namespace guikit::showroom {

namespace {
struct ColorPickerDemoState {
    guikit::Color color{59, 130, 246, 235};
    bool showHex = true;
    bool showAlpha = true;
    bool showSwatches = true;
    bool inlinePanel = false;
};
ColorPickerDemoState s_state;
} // namespace

void RenderColorPickerInspector(guikit::Context& ui, ShowroomContext&) {
    if (auto el = guikit::Element(ui, {
        .label = "Inline Picker Panel",
        .description = "Embed full SV + Hue/Alpha panel inline vs Popover button"
    })) {
        guikit::Switch(ui, s_state.inlinePanel);
    }

    if (auto el = guikit::Element(ui, {
        .label = "Show #HEX Readout",
        .description = "Show formatted hex code inside closed swatch button",
        .disabled = s_state.inlinePanel
    })) {
        guikit::Switch(ui, s_state.showHex, {.disabled = s_state.inlinePanel});
    }

    if (auto el = guikit::Element(ui, {
        .label = "Enable Alpha Channel",
        .description = "Include opacity slider and #RRGGBBAA format"
    })) {
        guikit::Switch(ui, s_state.showAlpha);
    }

    if (auto el = guikit::Element(ui, {
        .label = "Show Preset Swatches",
        .description = "Display quick-pick color palette row"
    })) {
        guikit::Switch(ui, s_state.showSwatches);
    }
}

void RenderColorPickerStage(guikit::Context& ui, ShowroomContext& ctx) {
    ctx.RunElementStage(ui, [&]() {
        guikit::ColorPickerOptions opts{};
        opts.showHex = s_state.showHex;
        opts.showAlpha = s_state.showAlpha;
        opts.showSwatches = s_state.showSwatches;
        opts.inlinePanel = s_state.inlinePanel;
        opts.disabled = ctx.elemDisabled;
        opts.size = ctx.controlsSize;
        opts.width = ctx.ResolveCtrlWidth();
        opts.height = ctx.ResolveCtrlHeight();
        opts.style = ctx.ctrlFieldStyle;
        opts.status = ctx.ctrlFieldStatus;
        opts.background = ctx.GetControlBackground(NavCategory::FieldColorPicker);
        opts.border = ctx.GetCtrlBorder();
        guikit::ColorPicker(ui, s_state.color, opts);
    });
}

keel::String GenerateColorPickerCode(const ShowroomContext& ctx) {
    const bool hasCustomSize = (ctx.controlsSize != guikit::UiSize::None && ctx.controlsSize != guikit::UiSize::Md);
    const keel::FixedString<64> sizeLine = hasCustomSize
        ? keel::format_fixed<64>("    .size = guikit::UiSize::{},\n", SizeName(ctx.controlsSize))
        : keel::FixedString<64>{};
    const keel::String ctrl = keel::format(
        "guikit::ColorPicker(ui, traceColor, {{\n"
        "    .showHex = {},\n"
        "    .showAlpha = {},\n"
        "    .showSwatches = {},\n"
        "    .inlinePanel = {},\n"
        "    .disabled = {},\n"
        "{}"
        "    .width = {},\n"
        "    .height = {},\n"
        "    .style = guikit::FieldStyle::{},\n"
        "    .status = guikit::UiVariant::{},\n"
        "    .background = {},\n"
        "    .border = {}\n"
        "}});",
        s_state.showHex ? "true" : "false",
        s_state.showAlpha ? "true" : "false",
        s_state.showSwatches ? "true" : "false",
        s_state.inlinePanel ? "true" : "false",
        ctx.elemDisabled ? "true" : "false",
        sizeLine,
        ctx.FormatCtrlWidthCode(),
        ctx.FormatCtrlHeightCode(),
        FieldStyleEnumName(ctx.ctrlFieldStyle),
        VariantName(ctx.ctrlFieldStatus),
        ctx.FormatControlBackgroundCode(NavCategory::FieldColorPicker),
        ctx.FormatCtrlBorderCode()
    );
    return ctx.WrapInElementCode(ctrl);
}

} // namespace guikit::showroom
