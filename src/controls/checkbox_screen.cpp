#include "../showroom_context.hpp"

namespace guikit::showroom {

namespace {
struct CheckboxState {
    bool state = true;
    bool indet = false;
};
CheckboxState s_state;
} // namespace

void RenderCheckboxInspector(guikit::Context& ui, ShowroomContext&) {
    if (auto el = guikit::Element(ui, {
        .label = "Checked State",
        .description = "Toggle checkbox checked boolean"
    })) {
        guikit::Switch(ui, s_state.state);
    }
    if (auto el = guikit::Element(ui, {
        .label = "Indeterminate Tri-State",
        .description = "Render horizontal dash inside checkbox"
    })) {
        guikit::Switch(ui, s_state.indet);
    }
}

void RenderCheckboxStage(guikit::Context& ui, ShowroomContext& ctx) {
    ctx.RunElementStage(ui, [&]() {
        guikit::CheckboxOptions opts{};
        opts.indeterminate = s_state.indet;
        opts.disabled = ctx.elemDisabled;
        opts.size = ctx.controlsSize;
        opts.color = ctx.GetControlColor();
        guikit::Checkbox(ui, s_state.state, opts);
    });
}

keel::String GenerateCheckboxCode(const ShowroomContext& ctx) {
    const bool hasCustomSize = (ctx.controlsSize != guikit::UiSize::None && ctx.controlsSize != guikit::UiSize::Md);
    const keel::FixedString<64> sizeLine = hasCustomSize
        ? keel::format_fixed<64>("    .size = guikit::UiSize::{},\n", SizeName(ctx.controlsSize))
        : keel::FixedString<64>{};
    const keel::String ctrl = keel::format(
        "guikit::Checkbox(ui, checkState, {{\n"
        "    .indeterminate = {},\n"
        "    .disabled = {},\n"
        "{}"
        "    .color = {}\n"
        "}});",
        s_state.indet ? "true" : "false",
        ctx.elemDisabled ? "true" : "false",
        sizeLine,
        ctx.FormatControlColorCode()
    );
    return ctx.WrapInElementCode(ctrl);
}

} // namespace guikit::showroom
