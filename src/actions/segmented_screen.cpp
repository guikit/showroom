#include "../showroom_context.hpp"

namespace guikit::showroom {

namespace {
struct SegmentedDemoState {
    keel::usize selectedIdx = 1;
    keel::u32 selectedMask = 0b0101u;
    bool multiSelect = false;
    bool showIcons = true;
    bool showText = true;
    guikit::Placement iconPlacement = guikit::Placement::Leading;
    bool equalWidth = true;
    bool showDividers = true;
    bool disableLastSegment = false;
};
SegmentedDemoState s_state;
} // namespace

void RenderSegmentedInspector(guikit::Context& ui, ShowroomContext&) {
    if (auto el = guikit::Element(ui, {
        .label = "Multi-Toggle Mask Mode",
        .description = "Toggle multiple segments independently (guikit::SegmentedMask)"
    })) {
        guikit::Switch(ui, s_state.multiSelect);
    }

    if (auto el = guikit::Element(ui, {.label = "Show Segment Icons"})) {
        if (guikit::Switch(ui, s_state.showIcons).changed) {
            if (!s_state.showIcons && !s_state.showText) s_state.showText = true;
        }
    }

    if (auto el = guikit::Element(ui, {.label = "Show Segment Labels"})) {
        if (guikit::Switch(ui, s_state.showText).changed) {
            if (!s_state.showText && !s_state.showIcons) s_state.showIcons = true;
        }
    }

    static constexpr keel::StaticArray<keel::StringRef, 4> placeNames = {"Leading", "Trailing", "Top", "Bottom"};
    keel::usize placeIdx = keel::as<keel::usize>(s_state.iconPlacement);
    if (placeIdx > 3) placeIdx = 0;
    if (auto el = guikit::Element(ui, {
        .label = "Icon Placement",
        .disabled = !(s_state.showIcons && s_state.showText)
    })) {
        if (guikit::Segmented(ui, placeIdx, placeNames, {
            .disabled = !(s_state.showIcons && s_state.showText)
        }).changed) {
            s_state.iconPlacement = keel::from_underlying<guikit::Placement>(placeIdx);
        }
    }

    if (auto el = guikit::Element(ui, {
        .label = "Equal Segment Widths",
        .description = "Uniform segment width vs natural content width"
    })) {
        guikit::Switch(ui, s_state.equalWidth);
    }

    if (auto el = guikit::Element(ui, {.label = "Show Track Dividers"})) {
        guikit::Switch(ui, s_state.showDividers);
    }

    if (auto el = guikit::Element(ui, {.label = "Disable Last Segment"})) {
        guikit::Switch(ui, s_state.disableLastSegment);
    }
}

void RenderSegmentedStage(guikit::Context& ui, ShowroomContext& ctx) {
    const keel::StaticArray<guikit::SegmentedItem, 4> items = {{
        {
            .text = s_state.showText ? "Overview" : "",
            .icon = s_state.showIcons ? guikit::Icon::Eye() : guikit::Icon{},
            .iconPlacement = s_state.iconPlacement,
            .tooltip = "Summary overview layout"
        },
        {
            .text = s_state.showText ? "Editor" : "",
            .icon = s_state.showIcons ? guikit::Icon::Edit() : guikit::Icon{},
            .iconPlacement = s_state.iconPlacement,
            .tooltip = "Interactive document editor"
        },
        {
            .text = s_state.showText ? "Preview" : "",
            .icon = s_state.showIcons ? guikit::Icon::Play() : guikit::Icon{},
            .iconPlacement = s_state.iconPlacement,
            .tooltip = "Live rendered preview"
        },
        {
            .text = s_state.showText ? "Archive" : "",
            .icon = s_state.showIcons ? guikit::Icon::Folder() : guikit::Icon{},
            .iconPlacement = s_state.iconPlacement,
            .tooltip = "Archived revisions",
            .disabled = s_state.disableLastSegment
        }
    }};

    guikit::SegmentedOptions segOpts{};
    segOpts.equalWidth = s_state.equalWidth;
    segOpts.showDividers = s_state.showDividers;
    segOpts.disabled = ctx.elemDisabled;
    segOpts.size = ctx.controlsSize;
    segOpts.width = ctx.ResolveCtrlWidth();
    segOpts.height = ctx.ResolveCtrlHeight();
    segOpts.variant = ctx.btnVariant;
    segOpts.background = ctx.GetControlBackground(NavCategory::ActionSegmented);
    segOpts.border = ctx.GetCtrlBorder();

    if (s_state.multiSelect) {
        guikit::SegmentedMask(ui, s_state.selectedMask, items, segOpts);
    } else {
        guikit::Segmented(ui, s_state.selectedIdx, items, segOpts);
    }
}

keel::String GenerateSegmentedCode(const ShowroomContext& ctx) {
    const keel::StringRef fnName = s_state.multiSelect ? "SegmentedMask" : "Segmented";
    const keel::StringRef varName = s_state.multiSelect ? "activeMask" : "selectedMode";
    const keel::FixedString<64> variantCode = keel::format_fixed<64>("guikit::UiVariant::{}", VariantName(ctx.btnVariant));
    const bool hasCustomSize = (ctx.controlsSize != guikit::UiSize::None && ctx.controlsSize != guikit::UiSize::Md);
    const keel::FixedString<64> sizeLine = hasCustomSize
        ? keel::format_fixed<64>("    .size = guikit::UiSize::{},\n", SizeName(ctx.controlsSize))
        : keel::FixedString<64>{};
    const keel::String placePart = (s_state.showIcons && s_state.showText && s_state.iconPlacement != guikit::Placement::Leading)
        ? keel::format(", .iconPlacement = guikit::Placement::{}", PlacementName(s_state.iconPlacement))
        : keel::String{};

    auto formatItem = [&](keel::StringRef text, keel::StringRef icon, bool addDisabled) -> keel::String {
        keel::String item = keel::String::from("{");
        bool first = true;
        if (s_state.showText) {
            keel::format_into(item, ".text = \"{}\"", text);
            first = false;
        }
        if (s_state.showIcons) {
            if (!first) item.append(", ");
            keel::format_into(item, ".icon = guikit::Icon::{}()", icon);
            first = false;
        }
        if (!placePart.empty()) {
            item.append(placePart.as_ref());
        }
        if (addDisabled) {
            if (!first) item.append(", ");
            keel::format_into(item, ".disabled = {}", s_state.disableLastSegment ? "true" : "false");
        }
        item.push_back('}');
        return item;
    };

    return keel::format(
        "guikit::{}(ui, {}, {{\n"
        "    {},\n"
        "    {},\n"
        "    {},\n"
        "    {}\n"
        "}}, {{\n"
        "    .equalWidth = {},\n"
        "    .showDividers = {},\n"
        "    .disabled = {},\n"
        "{}"
        "    .width = {},\n"
        "    .height = {},\n"
        "    .variant = {},\n"
        "    .background = {},\n"
        "    .border = {}\n"
        "}});",
        fnName,
        varName,
        formatItem("Overview", "Eye", false),
        formatItem("Editor", "Edit", false),
        formatItem("Preview", "Play", false),
        formatItem("Archive", "Folder", true),
        s_state.equalWidth ? "true" : "false",
        s_state.showDividers ? "true" : "false",
        ctx.elemDisabled ? "true" : "false",
        sizeLine,
        ctx.FormatCtrlWidthCode(),
        ctx.FormatCtrlHeightCode(),
        variantCode,
        ctx.FormatControlBackgroundCode(NavCategory::ActionSegmented),
        ctx.FormatCtrlBorderCode()
    );
}

} // namespace guikit::showroom
