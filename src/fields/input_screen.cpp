#include "../showroom_context.hpp"

namespace guikit::showroom {

namespace {
struct InputState {
    keel::SmallString<128> text{"guikit.dev"};
    keel::SmallString<128> placeholder{"Enter domain..."};
    keel::SmallString<64> prefix{"https://"};
    keel::SmallString<64> suffix{":443"};
    guikit::CursorBlinkMode cursorMode = guikit::CursorBlinkMode::Blinking;
    bool password = false;
    bool clearable = true;
    bool readOnly = false;
    bool withActionButton = false;
    keel::i32 connectCount = 0;
};
InputState s_state;
} // namespace

void RenderInputInspector(guikit::Context& ui, ShowroomContext&) {
    if (auto el = guikit::Element(ui, {.label = "Action Button"})) {
        guikit::Switch(ui, s_state.withActionButton);
    }
    if (auto el = guikit::Element(ui, {.label = "Placeholder"})) {
        guikit::InputField(ui, s_state.placeholder, {
            .placeholder = "No placeholder...",
            .clearable = true
        });
    }
    if (auto el = guikit::Element(ui, {.label = "Prefix Text"})) {
        guikit::InputField(ui, s_state.prefix, {
            .placeholder = "e.g. https://",
            .clearable = true
        });
    }
    if (auto el = guikit::Element(ui, {.label = "Suffix Text"})) {
        guikit::InputField(ui, s_state.suffix, {
            .placeholder = "e.g. :443",
            .clearable = true
        });
    }
    if (auto el = guikit::Element(ui, {.label = "Clearable Button ('X')"})) {
        guikit::Switch(ui, s_state.clearable);
    }
    if (auto el = guikit::Element(ui, {.label = "Password Mask & Reveal"})) {
        guikit::Switch(ui, s_state.password);
    }

    static constexpr keel::StaticArray<keel::StringRef, 3> cursorModes = {"Blinking", "Solid", "Hidden"};
    if (auto el = guikit::Element(ui, {.label = "Cursor Blink Mode"})) {
        guikit::Segmented(ui, s_state.cursorMode, cursorModes);
    }
    if (auto el = guikit::Element(ui, {.label = "Read Only"})) {
        guikit::Switch(ui, s_state.readOnly);
    }
}

void RenderInputStage(guikit::Context& ui, ShowroomContext& ctx) {
    ctx.RunElementStage(ui, [&]() {
        static constexpr keel::StaticArray<keel::StringRef, 2> kHostVariants = {{"guikit.dev", "api.guikit.dev"}};
        guikit::InputFieldOptions opts{};
        opts.placeholder = s_state.placeholder;
        opts.prefix = s_state.prefix;
        opts.suffix = s_state.suffix;
        opts.valueFormat = {kHostVariants};
        opts.cursorMode = s_state.cursorMode;
        opts.password = s_state.password;
        opts.clearable = s_state.clearable;
        opts.readOnly = s_state.readOnly;
        opts.disabled = ctx.elemDisabled;
        opts.size = ctx.controlsSize;
        opts.width = ctx.ResolveCtrlWidth();
        opts.height = ctx.ResolveCtrlHeight();
        opts.style = ctx.ctrlFieldStyle;
        opts.status = ctx.ctrlFieldStatus;
        opts.background = ctx.GetControlBackground(NavCategory::FieldInputField);
        opts.border = ctx.GetCtrlBorder();
        guikit::InputField(ui, s_state.text, opts);

        if (s_state.withActionButton) {
            const keel::StringRef btnLbl = (s_state.connectCount > 0)
                ? ui.Format("Connect ({})", s_state.connectCount)
                : keel::StringRef("Connect");
            if (guikit::Button(ui, {
                .text = btnLbl,
                .icon = guikit::Icon::Play(),
                .disabled = ctx.elemDisabled,
                .size = ctx.controlsSize,
                .height = ctx.ResolveCtrlHeight(),
                .style = (ctx.btnVariant == guikit::UiVariant::Ghost) ? guikit::ButtonStyle::Ghost : guikit::ButtonStyle::Default,
                .variant = (ctx.btnVariant == guikit::UiVariant::Ghost) ? guikit::UiVariant::Default : ctx.btnVariant
            })) {
                ++s_state.connectCount;
            }
        }
    });
}

keel::String GenerateInputCode(const ShowroomContext& ctx) {
    const bool hasCustomSize = (ctx.controlsSize != guikit::UiSize::None && ctx.controlsSize != guikit::UiSize::Md);
    const keel::FixedString<64> sizeLine = hasCustomSize
        ? keel::format_fixed<64>("    .size = guikit::UiSize::{},\n", SizeName(ctx.controlsSize))
        : keel::FixedString<64>{};
    const keel::FixedString<64> sizeInline = hasCustomSize
        ? keel::format_fixed<64>(".size = guikit::UiSize::{}, ", SizeName(ctx.controlsSize))
        : keel::FixedString<64>{};

    keel::String ctrl = keel::format(
        "guikit::InputField(ui, serverEndpoint, {{\n"
        "    .placeholder = \"{}\",\n"
        "    .prefix = \"{}\",\n"
        "    .suffix = \"{}\",\n"
        "    .valueFormat = {{{{\"guikit.dev\", \"api.guikit.dev\"}}}},\n"
        "    .cursorMode = guikit::CursorBlinkMode::{},\n"
        "    .password = {},\n"
        "    .clearable = {},\n"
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
        s_state.placeholder,
        s_state.prefix,
        s_state.suffix,
        CursorModeName(s_state.cursorMode),
        s_state.password ? "true" : "false",
        s_state.clearable ? "true" : "false",
        s_state.readOnly ? "true" : "false",
        ctx.elemDisabled ? "true" : "false",
        sizeLine,
        ctx.FormatCtrlWidthCode(),
        ctx.FormatCtrlHeightCode(),
        FieldStyleEnumName(ctx.ctrlFieldStyle),
        VariantName(ctx.ctrlFieldStatus),
        ctx.FormatControlBackgroundCode(NavCategory::FieldInputField),
        ctx.FormatCtrlBorderCode()
    );

    if (s_state.withActionButton) {
        keel::format_into(
            ctrl,
            "\nif (guikit::Button(ui, {{.text = \"Connect\", .icon = guikit::Icon::Play(), {}.variant = guikit::UiVariant::{}}})) {{\n"
            "    // Trigger endpoint action\n"
            "}}",
            sizeInline,
            VariantName(ctx.btnVariant)
        );
    }

    return ctx.WrapInElementCode(ctrl);
}

} // namespace guikit::showroom
