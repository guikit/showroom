#include "../showroom_context.hpp"

namespace guikit::showroom {

namespace {

enum class ElementSlotPreset : keel::u8 {
    InputField = 0,
    Switch,
    CompositeRow,
    Standalone
};

struct ElementStudioState {
    keel::usize layoutIdx = 0; // 0 = Auto, 1 = Stacked, 2 = Top, 3 = Bottom, 4 = Leading, 5 = Trailing
    guikit::UiSize elemSize = guikit::UiSize::Md;
    guikit::Alignment align = guikit::Alignment::Start;
    keel::usize widthModeIdx = 0; // 0 = Auto, 1 = Fit, 2 = Stretch, 3 = Fixed
    keel::f32 widthDp = 380.0f;
    bool showDescription = true;
    bool showIconAndBadge = true;
    bool disabled = false;

    // Interactive slot state
    keel::SmallString<128> textValue{"Sample value"};
    bool switchEnabled = true;
    keel::SmallString<128> searchQuery{"Sample query"};
    keel::u32 triggerCount = 0;
};

ElementStudioState s_state;

constexpr keel::StringRef kSampleLabel = "Element Label";
constexpr keel::StringRef kSampleDesc =
    "Helper description explaining the control or setting";
constexpr keel::StringRef kSampleBadge = "Badge";

keel::Optional<guikit::ElementLayout> ResolveExplicitLayout() noexcept {
    switch (s_state.layoutIdx) {
        case 1:  return guikit::ElementLayout::Stacked;
        case 2:  return guikit::ElementLayout::Top;
        case 3:  return guikit::ElementLayout::Bottom;
        case 4:  return guikit::ElementLayout::Leading;
        case 5:  return guikit::ElementLayout::Trailing;
        default: return keel::kNullOpt;
    }
}

guikit::AxisSize ActiveElementWidth() noexcept {
    return ShowroomContext::ResolveAxisSize(s_state.widthModeIdx, s_state.widthDp);
}

guikit::ElementOptions BuildElementOptions() noexcept {
    return guikit::ElementOptions{
        .label = kSampleLabel,
        .description = s_state.showDescription
            ? guikit::UiText{kSampleDesc, guikit::UiVariant::Muted, guikit::TextWrap::Word()}
            : guikit::UiText{},
        .icon = s_state.showIconAndBadge ? guikit::Icon::Settings() : guikit::Icon{},
        .badge = s_state.showIconAndBadge
            ? guikit::UiText{kSampleBadge, guikit::UiVariant::Primary}
            : guikit::UiText{},
        .layout = ResolveExplicitLayout(),
        .align = s_state.align,
        .width = ActiveElementWidth(),
        .size = s_state.elemSize,
        .disabled = s_state.disabled
    };
}

void RenderSlotControl(guikit::Context& ui, ElementSlotPreset preset) {
    switch (preset) {
        case ElementSlotPreset::InputField: {
            guikit::InputField(ui, s_state.textValue, {
                .placeholder = "Enter value...",
                .clearable = true
            });
            break;
        }
        case ElementSlotPreset::Switch: {
            guikit::Switch(ui, s_state.switchEnabled);
            break;
        }
        case ElementSlotPreset::CompositeRow: {
            if (auto row = guikit::Row(ui, {.gap = 8.0f, .align = guikit::Alignment::Center})) {
                guikit::InputField(ui, s_state.searchQuery, {
                    .placeholder = "Filter items...",
                    .prefix = {guikit::Icon::Search()},
                    .clearable = true
                });
                if (guikit::Button(ui, {
                    .text = "Apply",
                    .variant = guikit::UiVariant::Primary
                })) {
                    ++s_state.triggerCount;
                }
            }
            break;
        }
        case ElementSlotPreset::Standalone:
            break;
    }
}

keel::String FormatSlotControlCode(ElementSlotPreset preset) {
    switch (preset) {
        case ElementSlotPreset::InputField:
            return keel::String::from(
                "guikit::InputField(ui, textValue, {.placeholder = \"Enter value...\", .clearable = true});"
            );
        case ElementSlotPreset::Switch:
            return keel::String::from("guikit::Switch(ui, enabled);");
        case ElementSlotPreset::CompositeRow:
            return keel::String::from(
                "if (auto row = guikit::Row(ui, {.gap = 8.0f, .align = guikit::Alignment::Center})) {\n"
                "    guikit::InputField(ui, searchQuery, {.placeholder = \"Filter items...\", .prefix = {guikit::Icon::Search()}, .clearable = true});\n"
                "    guikit::Button(ui, {.text = \"Apply\", .variant = guikit::UiVariant::Primary});\n"
                "}"
            );
        case ElementSlotPreset::Standalone:
            return {};
    }
    return {};
}

} // namespace

void RenderElementInspector(guikit::Context& ui, ShowroomContext& /*ctx*/) {
    if (auto el = guikit::Element(ui, {.label = "Layout"})) {
        guikit::Select(ui, s_state.layoutIdx, kElemLayoutNames);
    }

    if (auto el = guikit::Element(ui, {.label = "Size"})) {
        guikit::StepSlider(ui, s_state.elemSize, {.showTicks = true, .showLabels = true});
    }

    keel::usize alignIdx = keel::as<keel::usize>(s_state.align);
    if (auto el = guikit::Element(ui, {.label = "Alignment"})) {
        if (guikit::Segmented(ui, alignIdx, kLabelAlignNames).changed) {
            s_state.align = keel::from_underlying<guikit::Alignment>(alignIdx);
        }
    }

    if (auto el = guikit::Element(ui, {.label = "Width"})) {
        guikit::Segmented(ui, s_state.widthModeIdx, kAxisModeNames);
    }

    const bool fixedWidth = (s_state.widthModeIdx == 3);
    if (auto el = guikit::Element(ui, {.label = "Width (dp)", .disabled = !fixedWidth})) {
        guikit::Slider(ui, s_state.widthDp, 160.0f, 560.0f, {
            .valueFormat = "{:.0f} dp",
            .step = 10.0f,
            .disabled = !fixedWidth
        });
    }

    if (auto el = guikit::Element(ui, {.label = "Show Description"})) {
        guikit::Switch(ui, s_state.showDescription);
    }

    if (auto el = guikit::Element(ui, {.label = "Icon & Badge"})) {
        guikit::Switch(ui, s_state.showIconAndBadge);
    }

    if (auto el = guikit::Element(ui, {.label = "Disabled"})) {
        guikit::Switch(ui, s_state.disabled);
    }
}

void RenderElementStage(guikit::Context& ui, ShowroomContext& ctx) {
    const auto slotPreset = keel::from_underlying<ElementSlotPreset>(ctx.GetDemoVariant(NavCategory::LayoutElement));
    const guikit::ElementOptions opts = BuildElementOptions();
    if (slotPreset == ElementSlotPreset::Standalone) {
        guikit::FieldLabel(ui, opts);
    } else if (auto el = guikit::Element(ui, opts)) {
        RenderSlotControl(ui, slotPreset);
    }
}

keel::String GenerateElementCode(const ShowroomContext& ctx) {
    const auto slotPreset = keel::from_underlying<ElementSlotPreset>(ctx.GetDemoVariant(NavCategory::LayoutElement));
    keel::String elemOpen = keel::format(
        "{}{{\n"
        "    .label = \"{}\"",
        (slotPreset == ElementSlotPreset::Standalone) ? "guikit::FieldLabel(ui, " : "if (auto el = guikit::Element(ui, ",
        kSampleLabel
    );

    if (s_state.showDescription) {
        keel::format_into(elemOpen, ",\n    .description = \"{}\"", kSampleDesc);
    }
    if (s_state.showIconAndBadge) {
        elemOpen.append(",\n    .icon = guikit::Icon::Settings()");
        keel::format_into(
            elemOpen,
            ",\n    .badge = {{\"{}\", guikit::UiVariant::Primary}}",
            kSampleBadge
        );
    }
    if (const auto layoutOpt = ResolveExplicitLayout(); layoutOpt.has_value()) {
        keel::format_into(
            elemOpen,
            ",\n    .layout = guikit::ElementLayout::{}",
            ElementLayoutEnumName(*layoutOpt)
        );
    }
    if (s_state.align != guikit::Alignment::Start) {
        keel::format_into(elemOpen, ",\n    .align = guikit::Alignment::{}", LabelAlignEnumName(s_state.align));
    }
    if (const guikit::AxisSize elemW = ActiveElementWidth(); !elemW.IsAuto()) {
        keel::format_into(elemOpen, ",\n    .width = {}", ShowroomContext::FormatAxisSizeCode(elemW));
    }
    if (s_state.elemSize != guikit::UiSize::None && s_state.elemSize != guikit::UiSize::Md) {
        keel::format_into(elemOpen, ",\n    .size = guikit::UiSize::{}", SizeName(s_state.elemSize));
    }
    if (s_state.disabled) {
        elemOpen.append(",\n    .disabled = true");
    }

    if (slotPreset == ElementSlotPreset::Standalone) {
        elemOpen.append("\n});");
        return elemOpen;
    }
    elemOpen.append("\n})) {\n");
    const keel::String slotCode = FormatSlotControlCode(slotPreset);
    AppendIndentedLines(elemOpen, slotCode.as_ref(), "    ");
    elemOpen.push_back('}');
    return elemOpen;
}

} // namespace guikit::showroom
