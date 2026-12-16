#include "../showroom_context.hpp"
#include "guikit/surfaces/menu_bar.hpp"

namespace guikit::showroom {

namespace {

struct MenuBarDemoState {
    guikit::MenuBarStyle style = guikit::MenuBarStyle::Header;
    bool disabled = false;
    keel::f32 maxMenuHeight = 260.0f;

    // Interactive workspace state driven by MenuBar & ContextMenu
    bool showGrid = true;
    bool showMinimap = true;
    bool showRulers = false;
    keel::i32 densityIdx = 1;
    keel::i32 zoomPct = 100;
    keel::SmallString<128> lastAction{"Click File / Edit / View / Tools / Help or right-click below"};

    // Right-click RAII ContextMenu state
    bool ctxMenuOpen = false;
    guikit::Vec2 ctxMenuPos{0.0f, 0.0f};
};

MenuBarDemoState s_mb;

constexpr keel::StaticArray<keel::StringRef, 3> kStyleLabels = {
    "Header", "Surface", "Compact"
};

keel::StringRef StyleName(guikit::MenuBarStyle st) noexcept {
    switch (st) {
        case guikit::MenuBarStyle::Surface: return "Surface";
        case guikit::MenuBarStyle::Compact: return "Compact";
        default:                            return "Header";
    }
}

void RecordAction(guikit::Context& ui, keel::StringRef action, guikit::UiVariant var = guikit::UiVariant::Info) {
    s_mb.lastAction.assign(action);
    guikit::ShowToast(ui, {.title = "Menu Command", .message = action, .variant = var, .duration = 2.6f});
}

} // namespace

void RenderMenuBarInspector(guikit::Context& ui, ShowroomContext&) {
    keel::i32 styleIdx = keel::as<keel::i32>(s_mb.style);
    if (auto el = guikit::Element(ui, {.label = "MenuBar Style"})) {
        if (guikit::Segmented(ui, styleIdx, kStyleLabels).changed) {
            s_mb.style = keel::from_underlying<guikit::MenuBarStyle>(styleIdx);
        }
    }

    if (auto el = guikit::Element(ui, {
        .label = "Max Dropdown Height",
        .description = "Long menus (e.g. Tools) scroll smoothly when taller than this limit"
    })) {
        guikit::Slider(ui, s_mb.maxMenuHeight, 140.0f, 420.0f, {
            .valueFormat = "{:.0f} dp",
            .step = 10.0f
        });
    }

    if (auto el = guikit::Element(ui, {.label = "Disabled"})) {
        guikit::Switch(ui, s_mb.disabled);
    }
}

void RenderMenuBarStage(guikit::Context& ui, ShowroomContext& ctx) {
    const guikit::UiSize effSize = (ctx.controlsSize == guikit::UiSize::None) ? guikit::UiSize::Sm : ctx.controlsSize;
    guikit::ContextMenuOptions dropOpts{};
    dropOpts.size = effSize;
    dropOpts.maxHeight = s_mb.maxMenuHeight;

    if (auto root = guikit::Column(ui, {
        .width = guikit::SizeMode::Stretch,
        .height = guikit::SizeMode::Stretch,
        .shell = true
    })) {
        // 1. Desktop MenuBar with hover-scrubbing, cascading SubMenus, Sections, Checkboxes, Radios & Scrolling
        if (auto mb = guikit::MenuBar(ui, {
            .style = s_mb.style,
            .size = effSize,
            .disabled = s_mb.disabled || ctx.elemDisabled
        })) {
            if (auto file = mb.Menu("File", dropOpts)) {
                if (file.Item("New Workspace", {.action = guikit::KeyAction::New, .icon = guikit::Icon::Plus()})) {
                    RecordAction(ui, "File -> New Workspace", guikit::UiVariant::Primary);
                }
                if (file.Item("Open Project...", {.action = guikit::KeyAction::Open, .icon = guikit::Icon::Folder()})) {
                    RecordAction(ui, "File -> Open Project...");
                }
                if (auto recent = file.SubMenu("Recent Projects")) {
                    if (recent.Item("dashboard_app.gk")) RecordAction(ui, "Opened dashboard_app.gk");
                    if (recent.Item("design_system.gk")) RecordAction(ui, "Opened design_system.gk");
                    if (recent.Item("release_notes.gk")) RecordAction(ui, "Opened release_notes.gk");
                    recent.Separator();
                    if (recent.Item("Clear Recent", {.variant = guikit::UiVariant::Danger})) {
                        RecordAction(ui, "Cleared recent history", guikit::UiVariant::Warning);
                    }
                }
                file.Separator();
                if (auto exp = file.SubMenu("Export", {.icon = guikit::Icon::Save()})) {
                    if (exp.Item("PNG Image", {.chord = guikit::KeyChord::Primary(guikit::Key::E)})) RecordAction(ui, "Export -> PNG Image", guikit::UiVariant::Success);
                    if (exp.Item("SVG Vector"))                        RecordAction(ui, "Export -> SVG Vector", guikit::UiVariant::Success);
                    exp.Separator();
                    if (auto data = exp.SubMenu("Structured Data")) {
                        if (data.Item("CSV Table"))   RecordAction(ui, "Export -> Structured Data -> CSV Table", guikit::UiVariant::Success);
                        if (data.Item("JSON Bundle")) RecordAction(ui, "Export -> Structured Data -> JSON Bundle", guikit::UiVariant::Success);
                    }
                }
                file.Separator();
                if (file.Item("Save", {.action = guikit::KeyAction::Save, .icon = guikit::Icon::Save()})) {
                    RecordAction(ui, "File -> Save", guikit::UiVariant::Success);
                }
                if (file.Item("Close Window", {.chord = guikit::KeyChord(guikit::Key::F4, false, false, true), .icon = guikit::Icon::Close(), .variant = guikit::UiVariant::Danger})) {
                    RecordAction(ui, "File -> Close Window", guikit::UiVariant::Danger);
                }
            }

            if (auto edit = mb.Menu("Edit", dropOpts)) {
                if (edit.Item("Undo", {.action = guikit::KeyAction::Undo, .icon = guikit::Icon::ArrowLeft()}))  RecordAction(ui, "Edit -> Undo");
                if (edit.Item("Redo", {.action = guikit::KeyAction::Redo, .icon = guikit::Icon::ArrowRight(), .disabled = true})) {}
                edit.Separator();
                if (edit.Item("Cut",   {.action = guikit::KeyAction::Cut}))                                      RecordAction(ui, "Edit -> Cut");
                if (edit.Item("Copy",  {.action = guikit::KeyAction::Copy, .icon = guikit::Icon::Copy()}))       RecordAction(ui, "Edit -> Copy");
                if (edit.Item("Paste", {.action = guikit::KeyAction::Paste}))                                    RecordAction(ui, "Edit -> Paste");
                edit.Separator();
                if (edit.Item("Find & Replace...", {.action = guikit::KeyAction::Replace, .icon = guikit::Icon::Replace()})) {
                    RecordAction(ui, "Edit -> Find & Replace");
                }
            }

            if (auto view = mb.Menu("View", dropOpts)) {
                view.Section("WORKSPACE");
                keel::discard(view.Checkbox("Show Grid", s_mb.showGrid, {.keepOpen = true}));
                keel::discard(view.Checkbox("Show Minimap", s_mb.showMinimap, {.keepOpen = true}));
                keel::discard(view.Checkbox("Show Rulers", s_mb.showRulers, {.keepOpen = true}));
                view.Separator();
                view.Section("DENSITY");
                keel::discard(view.Radio("Compact", s_mb.densityIdx, 0));
                keel::discard(view.Radio("Standard", s_mb.densityIdx, 1));
                keel::discard(view.Radio("Comfortable", s_mb.densityIdx, 2));
                view.Separator();
                if (auto zoom = view.SubMenu("Zoom Level", {.icon = guikit::Icon::Search()})) {
                    static constexpr keel::i32 kZooms[] = {50, 75, 100, 125, 150, 200};
                    for (keel::i32 z : kZooms) {
                        if (zoom.Radio(ui.Format("{}%", z), s_mb.zoomPct, z)) {
                            RecordAction(ui, ui.Format("Zoom set to {}%", z));
                        }
                    }
                }
            }

            if (auto tools = mb.Menu("Tools", dropOpts)) {
                tools.Section("SCROLLABLE TOOLBOX");
                static constexpr keel::StringRef kTools[] = {
                    "Profiler", "Frame Inspector", "Memory Map", "Asset Browser",
                    "Shader Console", "Audio Mixer", "Network Trace", "Theme Editor",
                    "Font Atlas", "Glyph Metrics", "Layout Debugger", "Keymap Bindings",
                    "Plugin Manager", "Package Cache", "Diagnostic Export", "Reset Settings"
                };
                for (keel::StringRef name : kTools) {
                    if (tools.Item(name)) {
                        RecordAction(ui, ui.Format("Tools -> {}", name));
                    }
                }
            }

            if (auto help = mb.Menu("Help", dropOpts)) {
                if (help.Item("Keyboard Navigation", {.icon = guikit::Icon::Info()})) {
                    RecordAction(ui, "Arrows, Enter, Esc, and first-letter type-ahead supported");
                }
                help.Separator();
                if (help.Item("About GuiKit")) {
                    RecordAction(ui, ui.Format("GuiKit v{}", guikit::Version::string), guikit::UiVariant::Primary);
                }
            }
        }

        // 2. Clean workspace area supporting Right-Click RAII ContextMenu with cascading submenus
        if (auto body = guikit::Card(ui, {
            .gap = 0.0f,
            .padding = guikit::Padding{},
            .width = guikit::SizeMode::Stretch,
            .height = guikit::SizeMode::Stretch
        })) {
            const auto bodyRes = body.GetResponse();
            if (bodyRes.rightClicked) {
                s_mb.ctxMenuPos = ui.GetMousePos();
                s_mb.ctxMenuOpen = true;
            }

            if (auto center = guikit::Column(ui, {
                .gap = 8.0f,
                .padding = guikit::Padding::All(18.0f),
                .align = guikit::Alignment::Center,
                .justify = guikit::Justify::Center,
                .width = guikit::SizeMode::Stretch,
                .height = guikit::SizeMode::Stretch
            })) {
                guikit::Text(ui, s_mb.lastAction.as_ref(), {
                    .role = guikit::TextRole::BodySmall,
                    .variant = guikit::UiVariant::Muted
                });
            }

            // Right-click RAII ContextMenu using the exact same cascading engine
            if (auto ctxMenu = guikit::ContextMenu(ui, s_mb.ctxMenuOpen, {
                .title = "WORKSPACE",
                .anchorPos = s_mb.ctxMenuPos,
                .maxHeight = s_mb.maxMenuHeight,
                .size = effSize
            })) {
                if (auto ins = ctxMenu.SubMenu("Insert Element", {.icon = guikit::Icon::Plus()})) {
                    if (ins.Item("Text Block"))  RecordAction(ui, "Inserted Text Block");
                    if (ins.Item("Image Frame")) RecordAction(ui, "Inserted Image Frame");
                    if (ins.Item("Data Table"))  RecordAction(ui, "Inserted Data Table");
                }
                ctxMenu.Separator();
                keel::discard(ctxMenu.Checkbox("Show Grid", s_mb.showGrid, {.keepOpen = true}));
                keel::discard(ctxMenu.Checkbox("Show Rulers", s_mb.showRulers, {.keepOpen = true}));
                ctxMenu.Separator();
                if (ctxMenu.Item("Clear Selection", {.icon = guikit::Icon::Trash(), .variant = guikit::UiVariant::Danger})) {
                    RecordAction(ui, "Selection cleared", guikit::UiVariant::Danger);
                }
            }
        }
    }
}

keel::String GenerateMenuBarCode(const ShowroomContext& ctx) {
    const bool isDisabled = s_mb.disabled || ctx.elemDisabled;
    const keel::String disabledPart = isDisabled ? keel::String(", .disabled = true") : keel::String{};
    return keel::format(
        "guikit::ContextMenuOptions dropOpts{{.maxHeight = {:.0f}.0f}};\n"
        "if (auto mb = guikit::MenuBar(ui, {{.style = guikit::MenuBarStyle::{}{}}})) {{\n"
        "    if (auto file = mb.Menu(\"File\", dropOpts)) {{\n"
        "        if (file.Item(\"New\", {{.action = guikit::KeyAction::New, .icon = guikit::Icon::Plus()}})) {{}}\n"
        "        if (auto exp = file.SubMenu(\"Export\", {{.icon = guikit::Icon::Save()}})) {{\n"
        "            if (exp.Item(\"PNG Image\")) {{}}\n"
        "            if (exp.Item(\"SVG Vector\")) {{}}\n"
        "        }}\n"
        "        file.Separator();\n"
        "        if (file.Item(\"Exit\", {{.variant = guikit::UiVariant::Danger}})) {{}}\n"
        "    }}\n"
        "    if (auto view = mb.Menu(\"View\", dropOpts)) {{\n"
        "        view.Section(\"WORKSPACE\");\n"
        "        view.Checkbox(\"Show Grid\", showGrid, {{.keepOpen = true}});\n"
        "        view.Radio(\"Standard\", densityIdx, 1);\n"
        "    }}\n"
        "}}",
        s_mb.maxMenuHeight,
        StyleName(s_mb.style),
        disabledPart
    );
}

} // namespace guikit::showroom
