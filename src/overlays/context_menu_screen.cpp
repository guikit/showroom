#include "../showroom_context.hpp"

namespace guikit::showroom {

namespace {

struct ContextMenuDemoState {
    bool zoneMenuOpen = false;
    guikit::Vec2 zoneMenuPos{};
    keel::usize triggerModeIdx = 0; // 0 = RightClick, 1 = Click
    keel::f32 minWidth = 200.0f;
    bool itemBookmarked = true;
    bool itemLocked = false;
    bool itemGridSnap = true;
    keel::FixedString<128> lastAction = "Right-click inside the target surface to open ContextMenu";
};

ContextMenuDemoState s_cm;

} // namespace

void RenderContextMenuInspector(guikit::Context& ui, ShowroomContext& ctx) {
    if (auto el = guikit::Element(ui, {.label = "Control Size"})) {
        guikit::StepSlider(ui, ctx.controlsSize, {.showTicks = true, .showLabels = true, .includeNone = true});
    }
    static constexpr keel::StaticArray<keel::StringRef, 2> kTriggerLabels = {"RightClick", "Click"};
    if (auto el = guikit::Element(ui, {.label = "Trigger Mode", .layout = guikit::ElementLayout::Stacked})) {
        guikit::Segmented(ui, s_cm.triggerModeIdx, kTriggerLabels);
    }
    if (auto el = guikit::Element(ui, {.label = "Menu Min Width"})) {
        guikit::Slider(ui, s_cm.minWidth, 150.0f, 280.0f, {.valueFormat = "{:.0f} px", .step = 10.0f});
    }
}

void RenderContextMenuStage(guikit::Context& ui, ShowroomContext& ctx) {
    const keel::StaticArray<guikit::ContextMenuItem, 6> menuItems = {{
        {.text = "Edit Properties", .action = guikit::KeyAction::Confirm,               .icon = guikit::Icon::Edit()},
        {.text = "Copy Settings",   .action = guikit::KeyAction::Copy,                  .icon = guikit::Icon::Copy(), .separatorAfter = true},
        {.text = "Add Bookmark",    .chord = guikit::KeyChord::Primary(guikit::Key::M), .checked = s_cm.itemBookmarked, .hasCheck = true},
        {.text = "Snap to Grid",    .chord = guikit::KeyChord::Primary(guikit::Key::G), .checked = s_cm.itemGridSnap,   .hasCheck = true},
        {.text = "Lock Position",   .chord = guikit::KeyChord::Primary(guikit::Key::L), .separatorAfter = true, .checked = s_cm.itemLocked, .hasCheck = true},
        {.text = "Delete Item",     .action = guikit::KeyAction::DeleteNextChar,        .icon = guikit::Icon::Trash(), .variant = guikit::UiVariant::Danger}
    }};

    const auto zoneTrigger = (s_cm.triggerModeIdx == 0)
        ? guikit::InteractionTrigger::RightClick
        : guikit::InteractionTrigger::Click;

    if (auto stageCol = guikit::Column(ui, {
        .gap = 14.0f,
        .align = guikit::Alignment::Center,
        .justify = guikit::Justify::Center
    })) {
        if (auto zone = guikit::Card(ui, {
            .padding = guikit::Padding::Symmetric(36.0f, 20.0f),
            .width = guikit::SizeMode::Fit,
            .height = 116.0f,
            .minWidth = 360.0f,
            .surface = guikit::SurfaceRole::Sunken
        })) {
            if (auto inner = guikit::Column(ui, {
                .gap = 4.0f,
                .align = guikit::Alignment::Center,
                .justify = guikit::Justify::Center,
                .width = guikit::SizeMode::Stretch,
                .height = guikit::SizeMode::Stretch
            })) {
                guikit::Text(ui,
                    (s_cm.triggerModeIdx == 0)
                        ? "Right-Click inside this target zone"
                        : "Left-Click inside this target zone",
                    {.role = guikit::TextRole::LabelMedium}
                );
                guikit::Text(ui,
                    (s_cm.triggerModeIdx == 0)
                        ? "Opens anchored ContextMenu at cursor"
                        : "Left-click trigger mode active",
                    {.role = guikit::TextRole::BodySmall, .variant = guikit::UiVariant::Muted}
                );
            }
            if (zone.GetResponse().IsTriggered(zoneTrigger)) {
                s_cm.zoneMenuOpen = true;
                s_cm.zoneMenuPos = ui.GetMousePos();
            }
            const auto menuRes = guikit::ContextMenu(ui, s_cm.zoneMenuOpen, menuItems, {
                .anchorPos = s_cm.zoneMenuPos,
                .minWidth = s_cm.minWidth,
                .size = ctx.controlsSize
            });
            if (menuRes.changed && menuRes.clickedIndex >= 0) {
                switch (menuRes.clickedIndex) {
                    case 0: s_cm.lastAction = "Clicked: Edit Properties"; break;
                    case 1: s_cm.lastAction = "Clicked: Copy Settings"; break;
                    case 2:
                        s_cm.itemBookmarked = !s_cm.itemBookmarked;
                        s_cm.lastAction = keel::format_fixed<128>("Bookmark = {}", s_cm.itemBookmarked ? "ON" : "OFF");
                        break;
                    case 3:
                        s_cm.itemGridSnap = !s_cm.itemGridSnap;
                        s_cm.lastAction = keel::format_fixed<128>("Snap to Grid = {}", s_cm.itemGridSnap ? "ON" : "OFF");
                        break;
                    case 4:
                        s_cm.itemLocked = !s_cm.itemLocked;
                        s_cm.lastAction = keel::format_fixed<128>("Lock Position = {}", s_cm.itemLocked ? "ON" : "OFF");
                        break;
                    case 5:
                        s_cm.lastAction = "Clicked: Delete Item";
                        break;
                }
            }
        }

        guikit::Text(ui, s_cm.lastAction.as_ref(), {
            .role = guikit::TextRole::BodySmall,
            .variant = guikit::UiVariant::Secondary
        });
    }
}

keel::String GenerateContextMenuCode(const ShowroomContext& ctx) {
    const auto szPrefix = FormatUiSizePrefix(ctx.controlsSize);
    const keel::StringRef trigName = (s_cm.triggerModeIdx == 0) ? "RightClick" : "Click";
    return keel::format(
        "const keel::StaticArray<guikit::ContextMenuItem, 6> menuItems = {{{{\n"
        "    {{.text = \"Edit Properties\", .action = guikit::KeyAction::Confirm,               .icon = guikit::Icon::Edit()}},\n"
        "    {{.text = \"Copy Settings\",   .action = guikit::KeyAction::Copy,                  .icon = guikit::Icon::Copy(), .separatorAfter = true}},\n"
        "    {{.text = \"Add Bookmark\",    .chord = guikit::KeyChord::Primary(guikit::Key::M), .checked = itemBookmarked, .hasCheck = true}},\n"
        "    {{.text = \"Snap to Grid\",    .chord = guikit::KeyChord::Primary(guikit::Key::G), .checked = itemGridSnap,   .hasCheck = true}},\n"
        "    {{.text = \"Lock Position\",   .chord = guikit::KeyChord::Primary(guikit::Key::L), .separatorAfter = true, .checked = itemLocked, .hasCheck = true}},\n"
        "    {{.text = \"Delete Item\",     .action = guikit::KeyAction::DeleteNextChar,        .icon = guikit::Icon::Trash(), .variant = guikit::UiVariant::Danger}}\n"
        "}}}};\n\n"
        "if (auto zone = guikit::Card(ui, {{\n"
        "    .padding = guikit::Padding::Symmetric(36.0f, 20.0f),\n"
        "    .width = guikit::SizeMode::Fit,\n"
        "    .height = 116.0f,\n"
        "    .minWidth = 360.0f,\n"
        "    .surface = guikit::SurfaceRole::Sunken\n"
        "}})) {{\n"
        "    if (zone.GetResponse().IsTriggered(guikit::InteractionTrigger::{})) {{\n"
        "        zoneMenuOpen = true;\n"
        "        zoneMenuPos = ui.GetMousePos();\n"
        "    }}\n"
        "    auto zoneMenu = guikit::ContextMenu(ui, zoneMenuOpen, menuItems, {{\n"
        "        .anchorPos = zoneMenuPos,\n"
        "        .minWidth = {:.1f}f{}\n"
        "    }});\n"
        "}}",
        trigName,
        s_cm.minWidth,
        szPrefix
    );
}

} // namespace guikit::showroom
