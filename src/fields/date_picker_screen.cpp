#include "../showroom_context.hpp"
#include "guikit/fields/date_picker.hpp"

namespace guikit::showroom {

namespace {

struct DatePickerDemoState {
    guikit::DateTime value{2026, 10, 20, 14, 30, 0};
    keel::i32 modeIdx = 0; // 0 = Date, 1 = DateTime, 2 = Time
    bool showSeconds = false;
    bool showTodayButton = true;
    bool firstDayMonday = true;
};
DatePickerDemoState s_state;

guikit::DatePickerMode ActiveMode() noexcept {
    switch (s_state.modeIdx) {
        case 0:  return guikit::DatePickerMode::Date;
        case 1:  return guikit::DatePickerMode::DateTime;
        case 2:  return guikit::DatePickerMode::Time;
        default: return guikit::DatePickerMode::Date;
    }
}

keel::StringRef ModeEnumName(guikit::DatePickerMode mode) noexcept {
    switch (mode) {
        case guikit::DatePickerMode::Date:     return "Date";
        case guikit::DatePickerMode::DateTime: return "DateTime";
        case guikit::DatePickerMode::Time:     return "Time";
    }
    return "Date";
}

} // namespace

void RenderDatePickerInspector(guikit::Context& ui, ShowroomContext&) {
    if (auto el = guikit::Element(ui, {.label = "Picker Mode"})) {
        guikit::Segmented(ui, s_state.modeIdx, {"Date", "DateTime", "Time"});
    }
    if (auto el = guikit::Element(ui, {.label = "Show Seconds"})) {
        guikit::Switch(ui, s_state.showSeconds);
    }
    if (auto el = guikit::Element(ui, {.label = "Show Today / Now Button"})) {
        guikit::Switch(ui, s_state.showTodayButton);
    }
    if (auto el = guikit::Element(ui, {.label = "Start Week on Monday"})) {
        guikit::Switch(ui, s_state.firstDayMonday);
    }
}

void RenderDatePickerStage(guikit::Context& ui, ShowroomContext& ctx) {
    const NavCategory navCat = NavCategory::FieldDatePicker;
    ctx.RunElementStage(ui, [&]() {
        guikit::DatePickerOptions opts{};
        opts.mode = ActiveMode();
        opts.showSeconds = s_state.showSeconds;
        opts.showTodayButton = s_state.showTodayButton;
        opts.firstDayMonday = s_state.firstDayMonday;
        opts.disabled = ctx.elemDisabled;
        opts.size = ctx.controlsSize;
        opts.width = ctx.ResolveCtrlWidth();
        opts.height = ctx.ResolveCtrlHeight();
        opts.style = ctx.ctrlFieldStyle;
        opts.status = ctx.ctrlFieldStatus;
        opts.background = ctx.GetControlBackground(navCat);
        opts.border = ctx.GetCtrlBorder();
        keel::discard(guikit::DatePicker(ui, s_state.value, opts));
    });
}

keel::String GenerateDatePickerCode(const ShowroomContext& ctx) {
    const NavCategory navCat = NavCategory::FieldDatePicker;
    const guikit::DatePickerMode mode = ActiveMode();
    const bool hasCustomSize = (ctx.controlsSize != guikit::UiSize::None && ctx.controlsSize != guikit::UiSize::Md);
    const keel::FixedString<64> sizeLine = hasCustomSize
        ? keel::format_fixed<64>("    .size = guikit::UiSize::{},\n", SizeName(ctx.controlsSize))
        : keel::FixedString<64>{};
    const keel::String ctrl = keel::format(
        "guikit::DatePicker(ui, dateTimeValue, {{\n"
        "    .mode = guikit::DatePickerMode::{},\n"
        "    .showSeconds = {},\n"
        "    .showTodayButton = {},\n"
        "    .firstDayMonday = {},\n"
        "    .disabled = {},\n"
        "{}"
        "    .width = {},\n"
        "    .height = {},\n"
        "    .style = guikit::FieldStyle::{},\n"
        "    .status = guikit::UiVariant::{},\n"
        "    .background = {},\n"
        "    .border = {}\n"
        "}});",
        ModeEnumName(mode),
        s_state.showSeconds ? "true" : "false",
        s_state.showTodayButton ? "true" : "false",
        s_state.firstDayMonday ? "true" : "false",
        ctx.elemDisabled ? "true" : "false",
        sizeLine,
        ctx.FormatCtrlWidthCode(),
        ctx.FormatCtrlHeightCode(),
        FieldStyleEnumName(ctx.ctrlFieldStyle),
        VariantName(ctx.ctrlFieldStatus),
        ctx.FormatControlBackgroundCode(navCat),
        ctx.FormatCtrlBorderCode()
    );
    return ctx.WrapInElementCode(ctrl);
}

} // namespace guikit::showroom
