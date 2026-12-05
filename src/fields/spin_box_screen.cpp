#include "../showroom_context.hpp"

namespace guikit::showroom {

namespace {
struct SpinBoxState {
    keel::f32 val = 142.5f;
    keel::f32 minVal = 0.0f;
    keel::f32 maxVal = 500.0f;
    keel::f32 step = 2.5f;
    guikit::SpinBoxStepStyle stepStyle = guikit::SpinBoxStepStyle::Detached;
    keel::i32 iconStyleIdx = 0; // 0 = Minus/Plus, 1 = Chevrons, 2 = Arrows
    bool showFillBar = true;
    keel::SmallString<64> prefix{""};
    keel::SmallString<64> suffix{"px"};
    guikit::CursorBlinkMode cursorMode = guikit::CursorBlinkMode::Blinking;
    bool readOnly = false;
};
SpinBoxState s_state;

constexpr keel::StringRef StepStyleEnumName(guikit::SpinBoxStepStyle style) noexcept {
    switch (style) {
        case guikit::SpinBoxStepStyle::None:     return "None";
        case guikit::SpinBoxStepStyle::Inline:   return "Inline";
        case guikit::SpinBoxStepStyle::Detached: return "Detached";
        case guikit::SpinBoxStepStyle::Split:    return "Split";
    }
    return "Inline";
}
} // namespace

void RenderSpinBoxInspector(guikit::Context& ui, ShowroomContext&) {
    static constexpr keel::StaticArray<keel::StringRef, 4> stepStyleLabels = {"None", "Inline", "Detached", "Split"};
    keel::i32 styleIdx = keel::as<keel::i32>(s_state.stepStyle);
    if (auto el = guikit::Element(ui, {
        .label = "Stepper Style (- / +)",
        .description = "None, Inline inside box, Detached square buttons after box, or Split sides"
    })) {
        if (guikit::Segmented(ui, styleIdx, stepStyleLabels).changed) {
            s_state.stepStyle = keel::from_underlying<guikit::SpinBoxStepStyle>(keel::clamp(styleIdx, 0, 3));
        }
    }
    static constexpr keel::StaticArray<keel::StringRef, 3> iconStyleLabels = {"Minus / Plus", "Chevrons", "Arrows"};
    if (auto el = guikit::Element(ui, {
        .label = "Stepper Icons",
        .description = "Custom vector icons for decrement / increment buttons"
    })) {
        guikit::Segmented(ui, s_state.iconStyleIdx, iconStyleLabels);
    }
    if (auto el = guikit::Element(ui, {
        .label = "Progress Fill Bar",
        .description = "Render normalized [min, max] fill bar along bottom edge"
    })) {
        guikit::Switch(ui, s_state.showFillBar);
    }
    if (auto el = guikit::Element(ui, {.label = "Step Increment"})) {
        guikit::Slider(ui, s_state.step, 0.5f, 25.0f, {.valueFormat = "{:.1f}", .step = 0.5f});
    }
    if (auto el = guikit::Element(ui, {.label = "Prefix Text"})) {
        guikit::InputField(ui, s_state.prefix, {.placeholder = "e.g. Width:", .clearable = true});
    }
    if (auto el = guikit::Element(ui, {.label = "Unit Suffix"})) {
        guikit::InputField(ui, s_state.suffix, {.placeholder = "e.g. px / % / ms", .clearable = true});
    }

    static constexpr keel::StaticArray<keel::StringRef, 3> cursorModes = {"Blinking", "Solid", "Hidden"};
    if (auto el = guikit::Element(ui, {.label = "Cursor Blink Mode"})) {
        guikit::Segmented(ui, s_state.cursorMode, cursorModes);
    }
    if (auto el = guikit::Element(ui, {.label = "Read Only"})) {
        guikit::Switch(ui, s_state.readOnly);
    }
}

void RenderSpinBoxStage(guikit::Context& ui, ShowroomContext& ctx) {
    const guikit::Icon minusIc = (s_state.iconStyleIdx == 1)
        ? guikit::Icon::ChevronDown()
        : ((s_state.iconStyleIdx == 2) ? guikit::Icon::ArrowLeft() : guikit::Icon::Minus());
    const guikit::Icon plusIc = (s_state.iconStyleIdx == 1)
        ? guikit::Icon::ChevronUp()
        : ((s_state.iconStyleIdx == 2) ? guikit::Icon::ArrowRight() : guikit::Icon::Plus());

    ctx.RunElementStage(ui, [&]() {
        static constexpr keel::StaticArray<keel::StringRef, 2> kValVariants = {{"0.0", "500.0"}};
        guikit::SpinBoxOptions opts{};
        opts.prefix = s_state.prefix;
        opts.suffix = s_state.suffix;
        opts.valueFormat = {"{:.1f}", kValVariants};
        opts.cursorMode = s_state.cursorMode;
        opts.min = keel::as<keel::f64>(s_state.minVal);
        opts.max = keel::as<keel::f64>(s_state.maxVal);
        opts.step = keel::as<keel::f64>(s_state.step);
        opts.stepStyle = s_state.stepStyle;
        opts.minusIcon = minusIc;
        opts.plusIcon = plusIc;
        opts.showFillBar = s_state.showFillBar;
        opts.readOnly = s_state.readOnly;
        opts.disabled = ctx.elemDisabled;
        opts.size = ctx.controlsSize;
        opts.width = ctx.ResolveCtrlWidth();
        opts.height = ctx.ResolveCtrlHeight();
        opts.style = ctx.ctrlFieldStyle;
        opts.status = ctx.ctrlFieldStatus;
        opts.background = ctx.GetControlBackground(NavCategory::FieldSpinBox);
        opts.border = ctx.GetCtrlBorder();
        guikit::SpinBox(ui, s_state.val, opts);
    });
}

keel::String GenerateSpinBoxCode(const ShowroomContext& ctx) {
    const keel::StringRef minusIconCode = (s_state.iconStyleIdx == 1)
        ? "guikit::Icon::ChevronDown()"
        : ((s_state.iconStyleIdx == 2) ? "guikit::Icon::ArrowLeft()" : "guikit::Icon::Minus()");
    const keel::StringRef plusIconCode = (s_state.iconStyleIdx == 1)
        ? "guikit::Icon::ChevronUp()"
        : ((s_state.iconStyleIdx == 2) ? "guikit::Icon::ArrowRight()" : "guikit::Icon::Plus()");
    const bool hasCustomSize = (ctx.controlsSize != guikit::UiSize::None && ctx.controlsSize != guikit::UiSize::Md);
    const keel::FixedString<64> sizeLine = hasCustomSize
        ? keel::format_fixed<64>("    .size = guikit::UiSize::{},\n", SizeName(ctx.controlsSize))
        : keel::FixedString<64>{};

    const keel::String ctrl = keel::format(
        "guikit::SpinBox(ui, numericValue, {{\n"
        "    .prefix = \"{}\",\n"
        "    .suffix = \"{}\",\n"
        "    .valueFormat = \"{{:.1f}}\",\n"
        "    .cursorMode = guikit::CursorBlinkMode::{},\n"
        "    .min = {:.1f},\n"
        "    .max = {:.1f},\n"
        "    .step = {:.1f},\n"
        "    .stepStyle = guikit::SpinBoxStepStyle::{},\n"
        "    .minusIcon = {},\n"
        "    .plusIcon = {},\n"
        "    .showFillBar = {},\n"
        "    .readOnly = {},\n"
        "    .disabled = {},\n"
        "{}"
        "    .width = {},\n"
        "    .height = {},\n"
        "    .style = guikit::FieldStyle::{},\n"
        "    .status = guikit::UiVariant::{},\n"
        "    .background = {},\n"
        "    .border = {}\n"
        "}});",
        s_state.prefix,
        s_state.suffix,
        CursorModeName(s_state.cursorMode),
        s_state.minVal,
        s_state.maxVal,
        s_state.step,
        StepStyleEnumName(s_state.stepStyle),
        minusIconCode,
        plusIconCode,
        s_state.showFillBar ? "true" : "false",
        s_state.readOnly ? "true" : "false",
        ctx.elemDisabled ? "true" : "false",
        sizeLine,
        ctx.FormatControlWidthCode(),
        ctx.FormatControlHeightCode(),
        FieldStyleEnumName(ctx.ctrlFieldStyle),
        VariantName(ctx.ctrlFieldStatus),
        ctx.FormatControlBackgroundCode(NavCategory::FieldSpinBox),
        ctx.FormatCtrlBorderCode()
    );
    return ctx.WrapInElementCode(ctrl);
}

} // namespace guikit::showroom
