#include "../showroom_context.hpp"

namespace guikit::showroom {

namespace {
struct SidebarState {
    keel::i32 activityIdx = 0;
    keel::i32 menuIdx = 0;
    bool showActivityBar = false;
    guikit::ActivityBarStyle activityStyle = guikit::ActivityBarStyle::Indicator;
    guikit::SidebarMode mode = guikit::SidebarMode::Expanded;
    guikit::SidebarMenuStyle menuStyle = guikit::SidebarMenuStyle::Pill;
    guikit::SidebarSide side = guikit::SidebarSide::Left;
    bool resizable = true;
    bool allowCompact = true;
    bool allowCollapse = true;
    bool showBadges = true;
    bool showSections = true;
    bool autoWidth = false;
    keel::f32 sidebarWidth = 210.0f;

    // Optional Workbench shell companions
    bool gearMenuOpen = false;
    bool showBottomPanel = false;
    keel::i32 bottomTabIdx = 0;
    bool showStatusBar = false;
    guikit::StatusBarStyle statusBarStyle = guikit::StatusBarStyle::Surface;
};
SidebarState s_state;

constexpr keel::StringRef ModeEnumName(guikit::SidebarMode m) noexcept {
    switch (m) {
        case guikit::SidebarMode::Compact:   return "Compact";
        case guikit::SidebarMode::Collapsed: return "Collapsed";
        default:                             return "Expanded";
    }
}

constexpr keel::StringRef StatusStyleName(guikit::StatusBarStyle s) noexcept {
    switch (s) {
        case guikit::StatusBarStyle::Header: return "Header";
        case guikit::StatusBarStyle::Accent: return "Accent";
        default:                             return "Surface";
    }
}
} // namespace

void RenderSidebarInspector(guikit::Context& ui, ShowroomContext& ctx) {
    if (auto el = guikit::Element(ui, {.label = "Sidebar Mode", .layout = guikit::ElementLayout::Stacked})) {
        guikit::Segmented(ui, s_state.mode, {"Expanded", "Compact", "Collapsed"});
    }

    if (auto el = guikit::Element(ui, {.label = "Menu Size"})) {
        guikit::StepSlider(ui, ctx.controlsSize, {.showTicks = true, .showLabels = true, .includeNone = true});
    }
    ctx.RenderVariantPicker(ui);

    static constexpr keel::StaticArray<keel::StringRef, 2> sbMenuStyleNames = {"Pill", "Indicator"};
    keel::usize sbStyleIdx = (s_state.menuStyle == guikit::SidebarMenuStyle::Indicator) ? 1 : 0;
    if (auto el = guikit::Element(ui, {.label = "Menu Style"})) {
        if (guikit::Segmented(ui, sbStyleIdx, sbMenuStyleNames).changed) {
            s_state.menuStyle = (sbStyleIdx == 1) ? guikit::SidebarMenuStyle::Indicator : guikit::SidebarMenuStyle::Pill;
        }
    }

    static constexpr keel::StaticArray<keel::StringRef, 2> sbSideNames = {"Left", "Right"};
    keel::usize sbSideIdx = (s_state.side == guikit::SidebarSide::Right) ? 1 : 0;
    if (auto el = guikit::Element(ui, {.label = "Dock Side"})) {
        if (guikit::Segmented(ui, sbSideIdx, sbSideNames).changed) {
            s_state.side = (sbSideIdx == 1) ? guikit::SidebarSide::Right : guikit::SidebarSide::Left;
        }
    }

    if (auto el = guikit::Element(ui, {
        .label = "Mouse Resizable (Sash)",
        .description = "Drag inner border to resize or snap"
    })) {
        guikit::Switch(ui, s_state.resizable);
    }
    if (auto el = guikit::Element(ui, {
        .label = "Allow Compact (Icons)",
        .description = "Snap/toggle to icons-only rail"
    })) {
        guikit::Switch(ui, s_state.allowCompact);
    }
    if (auto el = guikit::Element(ui, {
        .label = "Allow Collapse (0px)",
        .description = "Snap/toggle to completely minimized"
    })) {
        guikit::Switch(ui, s_state.allowCollapse);
    }
    if (auto el = guikit::Element(ui, {.label = "Show Section Headers"})) {
        guikit::Switch(ui, s_state.showSections);
    }
    if (auto el = guikit::Element(ui, {.label = "Show Badges"})) {
        guikit::Switch(ui, s_state.showBadges);
    }
    const bool notExpanded = (s_state.mode != guikit::SidebarMode::Expanded);
    if (auto el = guikit::Element(ui, {.label = "Auto-Fit Width", .disabled = notExpanded})) {
        guikit::Switch(ui, s_state.autoWidth, {.disabled = notExpanded});
    }
    if (auto el = guikit::Element(ui, {.label = "Default Width", .disabled = notExpanded || s_state.autoWidth})) {
        guikit::Slider(ui, s_state.sidebarWidth, 140.0f, 320.0f, {.valueFormat = "{:.0f} px", .disabled = notExpanded || s_state.autoWidth});
    }

    guikit::Heading(ui, {.label = "SHELL COMPANIONS", .level = guikit::HeadingLevel::H6, .separator = guikit::HeadingSeparator::Bottom});

    if (auto el = guikit::Element(ui, {
        .label = "ActivityBar Rail",
        .description = "Primary icon rail docked flush to Sidebar"
    })) {
        guikit::Switch(ui, s_state.showActivityBar);
    }

    if (s_state.showActivityBar) {
        static constexpr keel::StaticArray<keel::StringRef, 2> abStyleNames = {"Indicator", "Pill"};
        keel::usize abStyleIdx = (s_state.activityStyle == guikit::ActivityBarStyle::Pill) ? 1 : 0;
        if (auto el = guikit::Element(ui, {.label = "ActivityBar Style"})) {
            if (guikit::Segmented(ui, abStyleIdx, abStyleNames).changed) {
                s_state.activityStyle = (abStyleIdx == 1) ? guikit::ActivityBarStyle::Pill : guikit::ActivityBarStyle::Indicator;
            }
        }
    }

    if (auto el = guikit::Element(ui, {
        .label = "BottomPanel Dock",
        .description = "Resizable bottom panel below workspace"
    })) {
        guikit::Switch(ui, s_state.showBottomPanel);
    }

    if (auto el = guikit::Element(ui, {
        .label = "StatusBar Strip",
        .description = "Compact status strip at window bottom"
    })) {
        guikit::Switch(ui, s_state.showStatusBar);
    }

    if (s_state.showStatusBar) {
        if (auto el = guikit::Element(ui, {.label = "StatusBar Style", .layout = guikit::ElementLayout::Stacked})) {
            guikit::Segmented(ui, s_state.statusBarStyle, {"Surface", "Header", "Accent"});
        }
    }
}

void RenderSidebarStage(guikit::Context& ui, ShowroomContext& ctx) {
    if (auto workbenchShell = guikit::Column(ui, {
        .width = guikit::SizeMode::Stretch,
        .height = guikit::SizeMode::Stretch
    })) {
            if (auto demoWorkspace = guikit::Box(ui, {
                .width = guikit::SizeMode::Stretch,
                .height = guikit::SizeMode::Stretch
            })) {
                // 1. Optional VS Code style ActivityBar docked on the outer edge, linked to s_state.mode
                if (s_state.showActivityBar) {
                    if (auto bar = guikit::ActivityBar(ui, s_state.mode, {
                        .side = s_state.side,
                        .style = s_state.activityStyle,
                        .color = ctx.ResolveControlColor(),
                        .size = ctx.controlsSize
                    })) {
                        if (bar.Option(s_state.activityIdx, 0, {
                            .icon = guikit::Icon::Folder(),
                            .text = "Explorer",
                            .tooltip = "Explorer (Click active icon to toggle Sidebar)"
                        }).changed) {
                            s_state.menuIdx = 0;
                        }
                        if (bar.Option(s_state.activityIdx, 1, {
                            .icon = guikit::Icon::Search(),
                            .text = "Analytics",
                            .tooltip = "Search & Real-Time Analytics",
                            .badge = s_state.showBadges ? "2" : ""
                        }).changed) {
                            s_state.menuIdx = 1;
                        }
                        if (bar.Option(s_state.activityIdx, 2, {
                            .icon = guikit::Icon::Play(),
                            .text = "Deployments",
                            .tooltip = "Deployments & CI/CD Pipelines",
                            .badge = s_state.showBadges ? "3" : ""
                        }).changed) {
                            s_state.menuIdx = 2;
                        }

                        bar.Spacer();
                        bar.Separator();

                        const guikit::Response gearBtn = bar.Action({
                            .icon = guikit::Icon::Settings(),
                            .text = "Settings",
                            .tooltip = "Settings & Quick Actions",
                            .active = s_state.gearMenuOpen
                        });
                        if (gearBtn.clicked) {
                            s_state.gearMenuOpen = !s_state.gearMenuOpen;
                        }
                        const auto gearMenu = guikit::ContextMenu(ui, s_state.gearMenuOpen, {
                            {.text = "Command Palette...", .action = guikit::KeyAction::CommandPalette,                .icon = guikit::Icon::Search()},
                            {.text = "Settings",           .chord = guikit::KeyChord::Primary(guikit::Key::Comma),     .icon = guikit::Icon::Settings(), .separatorAfter = true},
                            {.text = "Toggle Sidebar",     .chord = guikit::KeyChord::Primary(guikit::Key::Backslash), .icon = guikit::Icon::ChevronLeft()},
                            {.text = "Toggle BottomPanel", .chord = guikit::KeyChord::Primary(guikit::Key::J),         .icon = guikit::Icon::ChevronUp()}
                        }, {
                            .anchorRect = gearBtn.rect,
                            .minWidth = 220.0f
                        });
                        if (gearMenu.clickedIndex == 1) {
                            s_state.menuIdx = 3;
                            if (s_state.mode == guikit::SidebarMode::Collapsed) {
                                s_state.mode = guikit::SidebarMode::Expanded;
                            }
                        } else if (gearMenu.clickedIndex == 2) {
                            s_state.mode = (s_state.mode == guikit::SidebarMode::Collapsed)
                                ? guikit::SidebarMode::Expanded
                                : guikit::SidebarMode::Collapsed;
                        } else if (gearMenu.clickedIndex == 3) {
                            s_state.showBottomPanel = !s_state.showBottomPanel;
                        }
                    }
                }

                // 2. Primary Sidebar docked flush next to ActivityBar (or on outer edge when standalone)
                if (auto sb = guikit::Sidebar(ui, s_state.mode, {
                    .side = s_state.side,
                    .width = s_state.autoWidth ? keel::kNullOpt : keel::Optional<keel::f32>(s_state.sidebarWidth),
                    .resizable = s_state.resizable,
                    .allowCompact = s_state.allowCompact,
                    .allowCollapse = s_state.allowCollapse,
                    .scrollable = true
                })) {
                    const keel::i32 prevIdx = s_state.menuIdx;
                    if (auto menu = guikit::SidebarMenu(ui, {
                        .style = s_state.menuStyle,
                        .variant = ctx.btnVariant,
                        .size = ctx.controlsSize
                    })) {
                        static constexpr keel::StaticArray<keel::StringRef, 3> actHeaders = {
                            "EXPLORER", "ANALYTICS", "PIPELINES"
                        };
                        if (s_state.showSections) {
                            menu.Section(s_state.showActivityBar
                                ? actHeaders[keel::as<keel::usize>(keel::clamp(s_state.activityIdx, 0, 2))]
                                : keel::StringRef("WORKSPACE"));
                        }
                        menu.Option(s_state.menuIdx, 0, {
                            .text = "Overview",
                            .icon = guikit::Icon::Folder(),
                            .badge = s_state.showBadges ? "3" : ""
                        });
                        menu.Option(s_state.menuIdx, 1, {
                            .text = "Analytics",
                            .icon = guikit::Icon::Search(),
                            .badge = s_state.showBadges ? "New" : ""
                        });
                        menu.Option(s_state.menuIdx, 2, {
                            .text = "Deployments",
                            .icon = guikit::Icon::Play()
                        });
                        if (s_state.showSections) {
                            menu.Section("SYSTEM");
                        }
                        menu.Option(s_state.menuIdx, 3, {
                            .text = "Settings",
                            .icon = guikit::Icon::Settings()
                        });
                    }
                    if (s_state.menuIdx != prevIdx) {
                        if (s_state.menuIdx <= 2) {
                            s_state.activityIdx = s_state.menuIdx;
                        }
                    }
                }

                // 3. Minimal Center Area (keeps visual focus on the Sidebar)
                if (auto mainPane = guikit::Column(ui, {
                    .padding = guikit::Padding::All(24.0f),
                    .align = guikit::Alignment::Center,
                    .justify = guikit::Justify::Center,
                    .width = guikit::SizeMode::Stretch,
                    .height = guikit::SizeMode::Stretch
                })) {
                    static constexpr keel::StaticArray<keel::StringRef, 4> pageTitles = {
                        "Overview", "Analytics", "Deployments", "Settings"
                    };
                    guikit::Heading(ui, {
                        .label = pageTitles[keel::as<keel::usize>(keel::clamp(s_state.menuIdx, 0, 3))],
                        .description = "Drag the Sidebar border sash to resize or snap between Expanded, Compact, and Collapsed modes.",
                        .badge = {ModeEnumName(s_state.mode), ctx.ResolveControlColor()},
                        .level = guikit::HeadingLevel::H5
                    });
                }

                // 4. Resizable & Collapsible BottomPanel (docked below Main Pane)
                if (auto bp = guikit::BottomPanel(ui, s_state.showBottomPanel, {
                    .height = 145.0f,
                    .resizable = s_state.resizable,
                    .allowCollapse = s_state.allowCollapse
                })) {
                    if (auto bpTb = guikit::Toolbar(ui, {
                        .style = guikit::ToolbarStyle::Header,
                        .size = guikit::UiSize::Sm
                    })) {
                        bpTb.Option(s_state.bottomTabIdx, 0, {.text = "Output", .icon = guikit::Icon::Play()});
                        bpTb.Option(s_state.bottomTabIdx, 1, {
                            .text = "Problems",
                            .icon = guikit::Icon::Warning(),
                            .badge = s_state.showBadges ? "2" : ""
                        });
                        bpTb.Option(s_state.bottomTabIdx, 2, {.text = "Preview", .icon = guikit::Icon::Eye()});
                        bpTb.Spacer();
                        guikit::Text(ui, ui.Format("H: {:.0f}px", bp.Height()), {
                            .role = guikit::TextRole::LabelSmall,
                            .variant = guikit::UiVariant::Muted
                        });
                        if (bpTb.Action({
                            .text = "Close",
                            .icon = guikit::Icon::Close(),
                            .square = true,
                            .tooltip = "Collapse BottomPanel"
                        }).clicked) {
                            s_state.showBottomPanel = false;
                        }
                    }

                    if (auto bpBody = guikit::Box(ui, {
                        .gap = 6.0f,
                        .padding = guikit::Padding::All(10.0f),
                        .width = guikit::SizeMode::Stretch,
                        .height = guikit::SizeMode::Stretch
                    })) {
                        static constexpr keel::StaticArray<keel::StringRef, 3> tabContents = {
                            "[Build] Workspace compiled cleanly (0 warnings, 0 errors) in 142 ms.",
                            "[Warn] 2 layout rules adjusted to fit narrow viewport width.",
                            "[Preview] Drag the top border of this BottomPanel up/down to resize the panel."
                        };
                        guikit::Text(ui, tabContents[keel::as<keel::usize>(keel::clamp(s_state.bottomTabIdx, 0, 2))], {
                            .role = guikit::TextRole::BodySmall,
                            .variant = guikit::UiVariant::Secondary
                        });
                    }
                }
            }

            // 5. Optional Bottom StatusBar spanning the full workbench width
            if (s_state.showStatusBar) {
                if (auto sb = guikit::StatusBar(ui, {
                    .style = s_state.statusBarStyle,
                    .size = ctx.controlsSize
                })) {
                    sb.Segment({
                        .text = "Workbench Ready",
                        .dotColor = ctx.previewTheme.GetVariant(guikit::UiVariant::Success).bg,
                        .color = guikit::StateColor::Success(),
                        .badge = s_state.showBadges ? "GPU" : ""
                    });
                    sb.Separator();
                    sb.Segment({
                        .text = ui.Format("Sidebar: {}", ModeEnumName(s_state.mode)),
                        .icon = guikit::Icon::Folder()
                    });
                    sb.Spacer();
                    if (sb.Action({
                        .text = s_state.showBottomPanel ? "Hide Panel" : "Show Panel",
                        .icon = s_state.showBottomPanel ? guikit::Icon::ChevronDown() : guikit::Icon::ChevronUp(),
                        .tooltip = "Toggle BottomPanel (Ctrl+J)",
                        .active = s_state.showBottomPanel
                    }).clicked) {
                        s_state.showBottomPanel = !s_state.showBottomPanel;
                    }
                }
            }
        }
}

keel::String GenerateSidebarCode(const ShowroomContext& ctx) {
    const keel::StringRef sideStr = (s_state.side == guikit::SidebarSide::Right) ? "Right" : "Left";
    keel::String out;

    keel::format_into(
        out,
        "// Theme-driven application shell framing (Docked vs Floating)\n"
        "theme.SetShellStyle(guikit::ShellStyle::{});\n"
        "ui.SetTheme(theme);\n\n",
        (ctx.studio.shellStyle == guikit::ShellStyle::Floating) ? "Floating" : "Docked"
    );

    if (s_state.showActivityBar) {
        keel::format_into(
            out,
            "if (auto bar = guikit::ActivityBar(ui, sidebarMode, {{\n"
            "    .side = guikit::SidebarSide::{},\n"
            "    .style = guikit::ActivityBarStyle::{},\n"
            "    .color = guikit::StateColor::{}(){}\n"
            "}})) {{\n"
            "    bar.Option(activeTool, 0, {{.icon = guikit::Icon::Folder(), .tooltip = \"Explorer\"}});\n"
            "    bar.Option(activeTool, 1, {{.icon = guikit::Icon::Search(), .tooltip = \"Analytics\"{}}});\n"
            "    bar.Spacer();\n"
            "    bar.Separator();\n"
            "    auto gear = bar.Action({{.icon = guikit::Icon::Settings(), .tooltip = \"Settings\"}});\n"
            "}}\n\n",
            sideStr,
            s_state.activityStyle == guikit::ActivityBarStyle::Pill ? "Pill" : "Indicator",
            VariantName(ctx.btnVariant),
            FormatUiSizePrefix(ctx.controlsSize),
            s_state.showBadges ? ", .badge = \"2\"" : ""
        );
    }

    const auto widthExpr = s_state.autoWidth
        ? keel::FixedString<32>("keel::kNullOpt")
        : keel::format_fixed<32>("{:.1f}f", s_state.sidebarWidth);

    keel::format_into(
        out,
        "if (auto sb = guikit::Sidebar(ui, sidebarMode, {{\n"
        "    .side = guikit::SidebarSide::{},\n"
        "    .width = {},\n"
        "    .resizable = {},\n"
        "    .allowCompact = {},\n"
        "    .allowCollapse = {},\n"
        "    .scrollable = true\n"
        "}})) {{\n"
        "    if (auto menu = guikit::SidebarMenu(ui, {{\n"
        "        .style = guikit::SidebarMenuStyle::{},\n"
        "        .variant = guikit::UiVariant::{}{}\n"
        "    }})) {{\n"
        "{}"
        "        menu.Option(selected, 0, {{.text = \"Overview\", .icon = guikit::Icon::Folder(){}}});\n"
        "        menu.Option(selected, 1, {{.text = \"Analytics\", .icon = guikit::Icon::Search(){}}});\n"
        "    }}\n"
        "}}",
        sideStr,
        widthExpr,
        s_state.resizable ? "true" : "false",
        s_state.allowCompact ? "true" : "false",
        s_state.allowCollapse ? "true" : "false",
        s_state.menuStyle == guikit::SidebarMenuStyle::Indicator ? "Indicator" : "Pill",
        VariantName(ctx.btnVariant),
        FormatUiSizePrefix(ctx.controlsSize),
        s_state.showSections ? "        menu.Section(\"WORKSPACE\");\n" : "",
        s_state.showBadges ? ", .badge = \"3\"" : "",
        s_state.showBadges ? ", .badge = \"New\"" : ""
    );

    if (s_state.showBottomPanel) {
        keel::format_into(
            out,
            "\n\nif (auto bp = guikit::BottomPanel(ui, showBottomPanel, {{\n"
            "    .height = 180.0f,\n"
            "    .resizable = {},\n"
            "    .allowCollapse = {}\n"
            "}})) {{\n"
            "    if (auto tb = guikit::Toolbar(ui, {{.style = guikit::ToolbarStyle::Header}})) {{\n"
            "        tb.Option(activeTab, 0, {{.text = \"Output\", .icon = guikit::Icon::Play()}});\n"
            "        tb.Spacer();\n"
            "        if (tb.Action({{.icon = guikit::Icon::Close(), .square = true}}).clicked) showBottomPanel = false;\n"
            "    }}\n"
            "    // Bottom panel content (charts, logs, preview pane)\n"
            "}}",
            s_state.resizable ? "true" : "false",
            s_state.allowCollapse ? "true" : "false"
        );
    }

    if (s_state.showStatusBar) {
        keel::format_into(
            out,
            "\n\nif (auto sb = guikit::StatusBar(ui, {{.style = guikit::StatusBarStyle::{}}})) {{\n"
            "    sb.Segment({{.text = \"Ready\", .dotColor = theme.GetVariant(guikit::UiVariant::Success).bg}});\n"
            "    sb.Spacer();\n"
            "    if (sb.Action({{.text = \"Bottom Panel\", .active = showBottomPanel}}).clicked) {{\n"
            "        showBottomPanel = !showBottomPanel;\n"
            "    }}\n"
            "}}",
            StatusStyleName(s_state.statusBarStyle)
        );
    }

    return out;
}

} // namespace guikit::showroom
