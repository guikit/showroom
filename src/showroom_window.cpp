#include "showroom_window.hpp"
#include "preview_viewport.hpp"
#if defined(__GLIBC__)
#include <malloc.h>
#endif

namespace guikit::showroom {

namespace {

void ReleaseInactiveSceneBuffers(
    NavCategory leavingCat,
    keel::i32 leavingExt,
    const keel::Array<ShowroomExtensionScreen>& extensions
) noexcept {
    bool releasedHeavyBuffers = false;
    if (leavingExt >= 0 && keel::as<keel::usize>(leavingExt) < extensions.size()) {
        if (extensions[keel::as<keel::usize>(leavingExt)].releaseBuffers != nullptr) {
            extensions[keel::as<keel::usize>(leavingExt)].releaseBuffers();
            releasedHeavyBuffers = true;
        }
    } else if (leavingCat == NavCategory::ViewImageView) {
        ReleaseImageViewDemoBuffers();
        releasedHeavyBuffers = true;
    }
    if (releasedHeavyBuffers) {
#if defined(__GLIBC__)
        ::malloc_trim(0);
#endif
    }
}

} // namespace

ShowroomWindow::ShowroomWindow(bool customHeader)
    : guikit::MainWindow({
#if defined(GUIKIT_SHOWROOM_USE_NATIVE) && GUIKIT_SHOWROOM_USE_NATIVE
#if defined(__EMSCRIPTEN__)
          .title = "GuiKit Showroom (C++20 Immediate Mode + Native WebGL2)",
#elif defined(_WIN32)
          .title = "GuiKit Showroom (C++20 Immediate Mode + Native Win32 OpenGL 3.3)",
#else
          .title = "GuiKit Showroom (C++20 Immediate Mode + Native OpenGL ES3)",
#endif
#elif defined(GUIKIT_SHOWROOM_USE_BARE) && GUIKIT_SHOWROOM_USE_BARE
          .title = "GuiKit Showroom (C++20 Bare-Metal Unikernel — keel::bare + guikit::sw)",
#else
          .title = "GuiKit Showroom (C++20 Immediate Mode + SDL3 / ThorVG)",
#endif
          .width = 1380,
          .height = 800,
          .minWidth = 320,
          .minHeight = 240,
          .customTitleBar = customHeader,
          .idleHeartbeatMs = 500,
          .initialThemePreset = guikit::ThemePreset::Classic98,
          .iconAsset = "assets/icons/guikit-showroom-icon.png"
      }) {}

void ShowroomWindow::RegisterExtension(ShowroomExtensionScreen ext) {
    m_extensions.push_back(ext);
}

void ShowroomWindow::OnInit() {
    m_demoCtx.displayPxPerMm = GetDisplayPixelsPerMm();
    m_demoCtx.shellTheme = GetShellTheme();
    m_demoCtx.shellLightMode = IsShellLightMode();
    m_demoCtx.shellFloating = IsShellFloating();
    m_demoCtx.RebuildPreviewTheme();
    ApplyShowroomLocale(m_demoCtx.shellLocaleIdx);
}

void ShowroomWindow::ApplyShowroomLocale(keel::usize localeIdx) noexcept {
    constexpr keel::usize kCount = keel::as<keel::usize>(guikit::BuiltinLocale::Count);
    const keel::usize clamped = (localeIdx < kCount) ? localeIdx : 0u;
    m_demoCtx.shellLocaleIdx = clamped;
    const auto id = keel::from_underlying<guikit::BuiltinLocale>(clamped);
    SetLocale(guikit::Locale::FromBuiltin(id, &GetShowroomShellCatalog(id)));
    m_cachedCodeCategory = NavCategory::DisplayHeading;
    m_cachedCodeExtension = -2;
}

void ShowroomWindow::OnResize(keel::i32 /*width*/, keel::i32 /*height*/) {
    m_demoCtx.displayPxPerMm = GetDisplayPixelsPerMm();
}

void ShowroomWindow::OnRender(guikit::Context& ui) {
    m_demoCtx.displayPxPerMm = GetDisplayPixelsPerMm();
    m_demoCtx.shellTheme = GetShellTheme();
    m_demoCtx.shellLightMode = IsShellLightMode();
    m_demoCtx.shellFloating = IsShellFloating();

    const keel::f32 viewportW = ui.GetLogicalViewport().x;
    if (viewportW > 1.0f) {
        const bool narrowViewport = (viewportW < 760.0f);
        if (!m_responsiveInitDone) {
            m_responsiveInitDone = true;
            m_wasNarrowViewport = narrowViewport;
            if (narrowViewport) {
                m_navSidebarMode = guikit::SidebarMode::Collapsed;
                m_inspectorSidebarMode = guikit::SidebarMode::Collapsed;
            }
            m_prevNavMode = m_navSidebarMode;
            m_prevInspectorMode = m_inspectorSidebarMode;
        } else if (narrowViewport && !m_wasNarrowViewport) {
            m_navSidebarMode = guikit::SidebarMode::Collapsed;
            m_inspectorSidebarMode = guikit::SidebarMode::Collapsed;
            m_wasNarrowViewport = true;
            ui.InvalidateAll();
        } else if (!narrowViewport && m_wasNarrowViewport) {
            m_wasNarrowViewport = false;
            ui.InvalidateAll();
        }

        // On narrow mobile viewports (< 760dp), keep at most one sidebar expanded at a time
        if (narrowViewport) {
            const bool navJustOpened =
                (m_navSidebarMode != guikit::SidebarMode::Collapsed) &&
                (m_prevNavMode == guikit::SidebarMode::Collapsed);
            const bool inspectorJustOpened =
                (m_inspectorSidebarMode != guikit::SidebarMode::Collapsed) &&
                (m_prevInspectorMode == guikit::SidebarMode::Collapsed);
            if (navJustOpened && m_inspectorSidebarMode != guikit::SidebarMode::Collapsed) {
                m_inspectorSidebarMode = guikit::SidebarMode::Collapsed;
            } else if (inspectorJustOpened && m_navSidebarMode != guikit::SidebarMode::Collapsed) {
                m_navSidebarMode = guikit::SidebarMode::Collapsed;
            }
        }
    }

    if (IsCustomTitleBar()) {
        if (auto hb = guikit::HeaderBar(ui, {
            .title = GetTitle(),
            .icon = guikit::Icon::Copy(),
            .size = guikit::UiSize::Sm
        })) {
            // Clean native-style window title bar; CSD toggle lives in Engine menu
        }
    }

    RenderTopToolbar(ui);
    RenderWorkspace(ui);
    RenderBottomStatusBar(ui);

    if (m_demoCtx.pendingShellTheme.has_value()) {
        SetShellTheme(*m_demoCtx.pendingShellTheme);
        m_demoCtx.pendingShellTheme = keel::kNullOpt;
    }
    if (m_demoCtx.pendingShellLocaleIdx.has_value()) {
        ApplyShowroomLocale(*m_demoCtx.pendingShellLocaleIdx);
        m_demoCtx.pendingShellLocaleIdx = keel::kNullOpt;
    }

    if (m_selectedCategory != m_prevRenderedCategory || m_selectedExtension != m_prevRenderedExtension) {
        ReleaseInactiveSceneBuffers(m_prevRenderedCategory, m_prevRenderedExtension, m_extensions);
        m_prevRenderedCategory = m_selectedCategory;
        m_prevRenderedExtension = m_selectedExtension;
    }
    if (!m_demoCtx.previewShowCode && m_cachedCodeSnippet.capacity() > 0) {
        m_cachedCodeSnippet = {};
    }
    m_prevNavMode = m_navSidebarMode;
    m_prevInspectorMode = m_inspectorSidebarMode;
}

void ShowroomWindow::RenderTopToolbar(guikit::Context& ui) {
    if (auto tb = guikit::Toolbar(ui)) {
        m_shellControls.RenderSidebarCycleButton(*this, tb, m_navSidebarMode, "Nav", "Navigation Sidebar", guikit::Icon::Folder());
        m_shellControls.RenderSidebarToggle(*this, tb, m_inspectorSidebarMode, "Inspector", "Inspector Sidebar", guikit::Icon::Settings());
        if (tb.Toggle(m_demoCtx.previewShowCode, {
            .text = ui.TrOr("demo.toolbar.code", "Code"),
            .icon = m_demoCtx.previewShowCode ? guikit::Icon::Eye() : guikit::Icon::EyeOff(),
            .tooltip = m_demoCtx.previewShowCode
                ? ui.TrOr("demo.toolbar.code_open_tip", "Generated C++20 Code Panel: Expanded (Click to Collapse)")
                : ui.TrOr("demo.toolbar.code_closed_tip", "Generated C++20 Code Panel: Collapsed (Click to Expand)"),
            .variant = guikit::UiVariant::Primary
        }).changed) {
            ui.InvalidateAll();
            ui.RequestRepaint(3);
        }

        tb.Separator();

        m_shellControls.RenderThemeControls(*this, tb, /*showShellStyle=*/false);

        static constexpr keel::StaticArray<keel::StringRef, 4> kLangLabels = {{
            "EN  English",
            "RU  Русский",
            "DE  Deutsch",
            "FR  Français"
        }};
        keel::usize langIdx = m_demoCtx.shellLocaleIdx;
        if (guikit::Select(ui, langIdx, kLangLabels, {
            .tooltip = ui.TrOr("demo.toolbar.lang_tooltip", "UI Language & Regional Locale (EN / RU / DE / FR)"),
            .size = guikit::UiSize::Sm,
            .width = 136.0f
        }).changed) {
            ApplyShowroomLocale(langIdx);
        }

        m_shellControls.RenderDebugControls(*this, tb);
        m_shellControls.RenderEngineControls(*this, tb);

        tb.Spacer();
        if (guikit::Text(ui, "https://github.com/guikit/", {.role = guikit::TextRole::TitleMedium, .variant = guikit::UiVariant::Info})) {
            OpenUrl("https://github.com/guikit/");
        }
    }
}

void ShowroomWindow::RenderCatalogSidebar(guikit::Context& ui) {
    if (auto railSidebar = guikit::Sidebar(ui, m_navSidebarMode, {
        .side = guikit::SidebarSide::Left,
        .maxRatio = 0.35f,
        .resizable = true,
        .allowCompact = true,
        .allowCollapse = true
    })) {
        const NavCategory prevCat = m_selectedCategory;
        const keel::i32 prevExt = m_selectedExtension;
        if (auto menu = guikit::SidebarMenu(ui, {.size = guikit::UiSize::Sm})) {
            constexpr keel::i32 kBaseCount = keel::as<keel::i32>(kNavCategoryCount);
            keel::i32 activeIdx = (m_selectedExtension >= 0)
                ? (kBaseCount + m_selectedExtension)
                : keel::as<keel::i32>(m_selectedCategory);

            menu.Option(activeIdx, keel::as<keel::i32>(NavCategory::StyleThemeStudio),   {.text = ui.TrOr("demo.nav.theme_studio", "Theme Studio"), .icon = guikit::Icon::Eye()});
            menu.Option(activeIdx, keel::as<keel::i32>(NavCategory::StyleLocalization),  {.text = ui.TrOr("demo.nav.localization", "Localization"), .icon = guikit::Icon::Info()});
            menu.Option(activeIdx, keel::as<keel::i32>(NavCategory::StyleKeymap),        {.text = ui.TrOr("demo.nav.keymap", "Keymap & Shortcuts"), .icon = guikit::Icon::Settings()});

            menu.Section(ui.TrOr("demo.section.layout", "LAYOUT"));
            menu.Option(activeIdx, keel::as<keel::i32>(NavCategory::LayoutRow),          {.text = "Row",          .icon = guikit::Icon::Copy()});
            menu.Option(activeIdx, keel::as<keel::i32>(NavCategory::LayoutColumn),       {.text = "Column",       .icon = guikit::Icon::Copy()});
            menu.Option(activeIdx, keel::as<keel::i32>(NavCategory::LayoutWrap),         {.text = "Wrap",         .icon = guikit::Icon::Refresh()});
            menu.Option(activeIdx, keel::as<keel::i32>(NavCategory::LayoutGrid),         {.text = "Grid",         .icon = guikit::Icon::Copy()});
            menu.Option(activeIdx, keel::as<keel::i32>(NavCategory::LayoutScrollArea),   {.text = "ScrollArea",   .icon = guikit::Icon::ChevronDown()});
            menu.Option(activeIdx, keel::as<keel::i32>(NavCategory::LayoutSplitView),    {.text = "SplitView",    .icon = guikit::Icon::Copy()});
            menu.Option(activeIdx, keel::as<keel::i32>(NavCategory::LayoutElement),      {.text = "Element",      .icon = guikit::Icon::Settings()});

            menu.Section(ui.TrOr("demo.section.surfaces", "SURFACES"));
            menu.Option(activeIdx, keel::as<keel::i32>(NavCategory::SurfaceBox),         {.text = "Box",          .icon = guikit::Icon::Copy()});
            menu.Option(activeIdx, keel::as<keel::i32>(NavCategory::SurfaceCard),        {.text = "Card",         .icon = guikit::Icon::Copy()});
            menu.Option(activeIdx, keel::as<keel::i32>(NavCategory::SurfaceAccordion),   {.text = "Accordion",    .icon = guikit::Icon::ChevronDown()});
            menu.Option(activeIdx, keel::as<keel::i32>(NavCategory::SurfaceCarousel),    {.text = "Carousel",     .icon = guikit::Icon::ArrowRight()});
            menu.Option(activeIdx, keel::as<keel::i32>(NavCategory::SurfaceMenuBar),     {.text = "MenuBar",      .icon = guikit::Icon::Settings()});
            menu.Option(activeIdx, keel::as<keel::i32>(NavCategory::SurfaceToolbar),     {.text = "Toolbar",      .icon = guikit::Icon::Settings()});
            menu.Option(activeIdx, keel::as<keel::i32>(NavCategory::SurfaceSidebar),     {.text = "Sidebar",      .icon = guikit::Icon::Folder()});
            menu.Option(activeIdx, keel::as<keel::i32>(NavCategory::SurfaceActivityBar), {.text = "ActivityBar",  .icon = guikit::Icon::Folder()});
            menu.Option(activeIdx, keel::as<keel::i32>(NavCategory::SurfaceBottomPanel), {.text = "BottomPanel",  .icon = guikit::Icon::ChevronUp()});
            menu.Option(activeIdx, keel::as<keel::i32>(NavCategory::SurfaceStatusBar),   {.text = "StatusBar",    .icon = guikit::Icon::Info()});
            menu.Option(activeIdx, keel::as<keel::i32>(NavCategory::SurfaceHeaderBar),   {.text = "HeaderBar",    .icon = guikit::Icon::Settings()});
            menu.Option(activeIdx, keel::as<keel::i32>(NavCategory::SurfaceDockArea),    {.text = "DockArea",     .icon = guikit::Icon::Copy()});

            menu.Section(ui.TrOr("demo.section.overlays", "OVERLAYS"));
            menu.Option(activeIdx, keel::as<keel::i32>(NavCategory::OverlayModal),          {.text = "Modal",          .icon = guikit::Icon::Copy()});
            menu.Option(activeIdx, keel::as<keel::i32>(NavCategory::OverlayPopover),        {.text = "Popover",        .icon = guikit::Icon::Flash()});
            menu.Option(activeIdx, keel::as<keel::i32>(NavCategory::OverlayContextMenu),    {.text = "ContextMenu",    .icon = guikit::Icon::Settings()});
            menu.Option(activeIdx, keel::as<keel::i32>(NavCategory::OverlayToast),          {.text = "Toast",          .icon = guikit::Icon::Info()});
            menu.Option(activeIdx, keel::as<keel::i32>(NavCategory::OverlayCommandPalette), {.text = "CommandPalette", .icon = guikit::Icon::Search()});
            menu.Option(activeIdx, keel::as<keel::i32>(NavCategory::OverlayTooltip),        {.text = "Tooltip",        .icon = guikit::Icon::Eye()});
            menu.Option(activeIdx, keel::as<keel::i32>(NavCategory::OverlaySystemDialogs),  {.text = "System Dialogs", .icon = guikit::Icon::Folder()});

            menu.Section(ui.TrOr("demo.section.actions", "ACTIONS"));
            menu.Option(activeIdx, keel::as<keel::i32>(NavCategory::ActionButton),       {.text = "Button",       .icon = guikit::Icon::Play()});
            menu.Option(activeIdx, keel::as<keel::i32>(NavCategory::ActionMenuButton),   {.text = "MenuButton",   .icon = guikit::Icon::ChevronDown()});
            menu.Option(activeIdx, keel::as<keel::i32>(NavCategory::ActionSplitButton),  {.text = "SplitButton",  .icon = guikit::Icon::Play()});
            menu.Option(activeIdx, keel::as<keel::i32>(NavCategory::ActionSegmented),    {.text = "Segmented",    .icon = guikit::Icon::Settings()});
            menu.Option(activeIdx, keel::as<keel::i32>(NavCategory::ActionTabBar),       {.text = "TabBar",       .icon = guikit::Icon::Folder()});
            menu.Option(activeIdx, keel::as<keel::i32>(NavCategory::ActionBreadcrumb),   {.text = "Breadcrumb",   .icon = guikit::Icon::Folder()});
            menu.Option(activeIdx, keel::as<keel::i32>(NavCategory::ActionPagination),   {.text = "Pagination",   .icon = guikit::Icon::ArrowRight()});

            menu.Section(ui.TrOr("demo.section.fields", "FIELDS"));
            menu.Option(activeIdx, keel::as<keel::i32>(NavCategory::FieldInputField),    {.text = "InputField",   .icon = guikit::Icon::Edit()});
            menu.Option(activeIdx, keel::as<keel::i32>(NavCategory::FieldSelect),        {.text = "Select",       .icon = guikit::Icon::Plus()});
            menu.Option(activeIdx, keel::as<keel::i32>(NavCategory::FieldMultiSelect),   {.text = "MultiSelect",  .icon = guikit::Icon::Plus()});
            menu.Option(activeIdx, keel::as<keel::i32>(NavCategory::FieldTagInput),      {.text = "TagInput",     .icon = guikit::Icon::Edit()});
            menu.Option(activeIdx, keel::as<keel::i32>(NavCategory::FieldSpinBox),       {.text = "SpinBox",      .icon = guikit::Icon::Plus()});
            menu.Option(activeIdx, keel::as<keel::i32>(NavCategory::FieldDatePicker),    {.text = "DatePicker",   .icon = guikit::Icon::Edit()});
            menu.Option(activeIdx, keel::as<keel::i32>(NavCategory::FieldColorPicker),   {.text = "ColorPicker",  .icon = guikit::Icon::Eye()});

            menu.Section(ui.TrOr("demo.section.controls", "CONTROLS"));
            menu.Option(activeIdx, keel::as<keel::i32>(NavCategory::ControlCheckbox),    {.text = "Checkbox",     .icon = guikit::Icon::Check()});
            menu.Option(activeIdx, keel::as<keel::i32>(NavCategory::ControlRadio),       {.text = "Radio",        .icon = guikit::Icon::Check()});
            menu.Option(activeIdx, keel::as<keel::i32>(NavCategory::ControlSwitch),      {.text = "Switch",       .icon = guikit::Icon::Refresh()});
            menu.Option(activeIdx, keel::as<keel::i32>(NavCategory::ControlSlider),      {.text = "Slider",       .icon = guikit::Icon::Settings()});
            menu.Option(activeIdx, keel::as<keel::i32>(NavCategory::ControlStepSlider),  {.text = "StepSlider",   .icon = guikit::Icon::Settings()});
            menu.Option(activeIdx, keel::as<keel::i32>(NavCategory::ControlRangeSlider), {.text = "RangeSlider",  .icon = guikit::Icon::Settings()});
            menu.Option(activeIdx, keel::as<keel::i32>(NavCategory::ControlHybridSlider), {.text = "HybridSlider", .icon = guikit::Icon::Settings()});
            menu.Option(activeIdx, keel::as<keel::i32>(NavCategory::ControlKnob),        {.text = "Knob",         .icon = guikit::Icon::Refresh()});

            menu.Section(ui.TrOr("demo.section.display", "DISPLAY"));
            menu.Option(activeIdx, keel::as<keel::i32>(NavCategory::DisplayHeading),     {.text = "Heading",      .icon = guikit::Icon::Edit()});
            menu.Option(activeIdx, keel::as<keel::i32>(NavCategory::DisplayTag),         {.text = "Tag",          .icon = guikit::Icon::Check()});
            menu.Option(activeIdx, keel::as<keel::i32>(NavCategory::DisplayProgressBar), {.text = "ProgressBar",  .icon = guikit::Icon::Flash()});
            menu.Option(activeIdx, keel::as<keel::i32>(NavCategory::DisplayLevelMeter),  {.text = "LevelMeter",   .icon = guikit::Icon::Play()});
            menu.Option(activeIdx, keel::as<keel::i32>(NavCategory::DisplayReadout),     {.text = "Readout",      .icon = guikit::Icon::Target()});
            menu.Option(activeIdx, keel::as<keel::i32>(NavCategory::DisplayImage),       {.text = "Image",        .icon = guikit::Icon::Eye()});

            menu.Section(ui.TrOr("demo.section.views", "VIEWS"));
            menu.Option(activeIdx, keel::as<keel::i32>(NavCategory::ViewTable),          {.text = "Table",        .icon = guikit::Icon::Copy()});
            menu.Option(activeIdx, keel::as<keel::i32>(NavCategory::ViewTreeView),       {.text = "TreeView",     .icon = guikit::Icon::Folder()});
            menu.Option(activeIdx, keel::as<keel::i32>(NavCategory::ViewMarkdown),       {.text = "Markdown",     .icon = guikit::Icon::Edit()});
            menu.Option(activeIdx, keel::as<keel::i32>(NavCategory::ViewCodeEditor),     {.text = "Code Editor",  .icon = guikit::Icon::Edit()});
            menu.Option(activeIdx, keel::as<keel::i32>(NavCategory::ViewConsole),        {.text = "Console",      .icon = guikit::Icon::Play()});
            menu.Option(activeIdx, keel::as<keel::i32>(NavCategory::ViewImageView),      {.text = "Image View",   .icon = guikit::Icon::Eye()});
            menu.Option(activeIdx, keel::as<keel::i32>(NavCategory::ViewSchematic2D),    {.text = "Schematic 2D", .icon = guikit::Icon::Search()});

            if (!m_extensions.empty()) {
                menu.Section(ui.TrOr("demo.section.modules", "MODULES"));
                for (keel::usize ei = 0; ei < m_extensions.size(); ++ei) {
                    const auto& ext = m_extensions[ei];
                    menu.Option(activeIdx, kBaseCount + keel::as<keel::i32>(ei), {
                        .text = ext.navLabel,
                        .icon = ext.icon
                    });
                }
            }

            if (activeIdx >= kBaseCount) {
                m_selectedExtension = activeIdx - kBaseCount;
            } else {
                m_selectedExtension = -1;
                m_selectedCategory = keel::from_underlying<NavCategory>(activeIdx);
            }
        }
        if (m_selectedCategory != prevCat || m_selectedExtension != prevExt) {
            if (ui.GetLogicalViewport().x < 760.0f && m_navSidebarMode == guikit::SidebarMode::Expanded) {
                m_navSidebarMode = guikit::SidebarMode::Collapsed;
            }
            ui.InvalidateAll();
        }
    }
}

void ShowroomWindow::RenderInspectorSidebar(guikit::Context& ui) {
    if (auto inspectorSidebar = guikit::Sidebar(ui, m_inspectorSidebarMode, {
        .side = guikit::SidebarSide::Left,
        .width = 320.0f,
        .maxRatio = 0.45f,
        .resizable = true,
        .allowCollapse = true,
        .gap = 8.0f,
        .padding = guikit::Padding::All(12.0f)
    })) {
        guikit::Heading(ui, {
            .label = ui.TrOr("demo.inspector.title", "INSPECTOR"),
            .level = guikit::HeadingLevel::H6,
            .separator = guikit::HeadingSeparator::Bottom
        });

        if (m_selectedExtension >= 0 && keel::as<keel::usize>(m_selectedExtension) < m_extensions.size()) {
            if (auto fn = m_extensions[keel::as<keel::usize>(m_selectedExtension)].renderInspector) {
                fn(ui, m_demoCtx);
            }
        } else {
            m_demoCtx.RenderDemoVariantSelector(ui, m_selectedCategory);
            m_demoCtx.RenderElementPresetSelector(ui, m_selectedCategory);

            if (IsControlCategory(m_selectedCategory)) {
                const bool hasCtrlLayout = ShowroomContext::HasCtrlLayoutCategory(m_selectedCategory);
                bool collapsedOpen = false;
                guikit::AccordionOptions ctrlLayoutAccOpts{
                    .label = ui.TrOr("demo.inspector.layout", "LAYOUT"),
                    .defaultOpen = false,
                    .size = guikit::UiSize::Sm,
                    .disabled = !hasCtrlLayout
                };
                if (auto ctrlLayoutAcc = guikit::Accordion(ui,
                    hasCtrlLayout ? m_demoCtx.ctrlLayoutOpen : collapsedOpen,
                    ctrlLayoutAccOpts
                )) {
                    m_demoCtx.RenderControlLayoutSection(ui, m_selectedCategory);
                }

                if (auto ctrlStyleAcc = guikit::Accordion(ui, {
                    .label = ui.TrOr("demo.inspector.style", "STYLE"),
                    .defaultOpen = false,
                    .size = guikit::UiSize::Sm
                })) {
                    m_demoCtx.RenderControlStyleSection(ui, m_selectedCategory);
                }

                if (auto specAcc = guikit::Accordion(ui, {
                    .label = ui.TrOr("demo.inspector.specific", "SPECIFIC"),
                    .defaultOpen = true,
                    .size = guikit::UiSize::Sm
                })) {
                    DispatchInspector(ui, m_selectedCategory, m_demoCtx);
                }
            } else {
                DispatchInspector(ui, m_selectedCategory, m_demoCtx);
            }
        }
    }
}

void ShowroomWindow::RenderPreviewToolbar(guikit::Context& ui) {
    if (auto previewTb = guikit::Toolbar(ui)) {
        constexpr keel::f32 kSelectCompactW = 96.0f;
        constexpr keel::f32 kSelectWideW = 160.0f;

        const keel::i32 effZoomPct = keel::round_i32(m_demoCtx.previewEffectiveZoom * 100.0f);
        guikit::SelectOptions zoomSelectOpts{
            .tooltip = ui.TrOr("demo.tip.zoom", "Preview Zoom / Scale (Fit, Real 1:1 physical mm, or Ctrl + MouseWheel)"),
            .size = guikit::UiSize::Sm,
            .width = kSelectCompactW
        };
        if (m_demoCtx.previewZoomModeIdx == keel::as<keel::usize>(PreviewZoomMode::Fit) ||
            m_demoCtx.previewZoomModeIdx == keel::as<keel::usize>(PreviewZoomMode::Real1To1)) {
            zoomSelectOpts.suffix.text = {ui.Format("{}%", effZoomPct), guikit::StateColor::Muted()};
        }

        bool zoomChanged = false;
        if (m_demoCtx.previewZoomModeIdx >= kPreviewZoomPresetNames.size()) {
            const keel::StringRef customLabel = ui.AllocString(ui.Format("{}%", effZoomPct));
            const keel::StaticArray<keel::StringRef, 9> zoomItemsWithCustom = {
                kPreviewZoomPresetNames[0],
                kPreviewZoomPresetNames[1],
                kPreviewZoomPresetNames[2],
                kPreviewZoomPresetNames[3],
                kPreviewZoomPresetNames[4],
                kPreviewZoomPresetNames[5],
                kPreviewZoomPresetNames[6],
                kPreviewZoomPresetNames[7],
                customLabel
            };
            zoomChanged = guikit::Select(ui, m_demoCtx.previewZoomModeIdx, zoomItemsWithCustom, zoomSelectOpts).changed;
        } else {
            zoomChanged = guikit::Select(ui, m_demoCtx.previewZoomModeIdx, kPreviewZoomPresetNames, zoomSelectOpts).changed;
        }
        if (zoomChanged) {
            ui.InvalidateAll();
        }

        keel::usize previewPresetIdx = keel::as<keel::usize>(m_demoCtx.studio.preset);
        if (previewPresetIdx >= guikit::kThemePresetCount) {
            previewPresetIdx = 0u;
        }
        if (guikit::Select(ui, previewPresetIdx, guikit::kThemePresetNames, {
            .tooltip = ui.TrOr("demo.tip.preset", "Preview Theme Palette Preset (synced with Theme Studio)"),
            .size = guikit::UiSize::Sm,
            .width = kSelectWideW
        }).changed) {
            m_demoCtx.SelectPreviewPreset(keel::from_underlying<guikit::ThemePreset>(previewPresetIdx));
            ui.InvalidateAll();
        }

        keel::usize previewChromeIdx = keel::as<keel::usize>(m_demoCtx.studio.chrome);
        if (guikit::Select(ui, previewChromeIdx, guikit::kChromeStyleNames, {
            .tooltip = ui.TrOr("demo.tip.chrome", "Preview Structural Chrome Style (synced with Theme Studio)"),
            .size = guikit::UiSize::Sm,
            .width = kSelectCompactW
        }).changed) {
            m_demoCtx.SelectPreviewChrome(keel::from_underlying<guikit::ChromeStyle>(previewChromeIdx));
            ui.InvalidateAll();
        }

        keel::usize previewFillIdx = keel::as<keel::usize>(m_demoCtx.studio.fillStyle);
        if (guikit::Select(ui, previewFillIdx, guikit::kFillStyleNames, {
            .tooltip = ui.TrOr("demo.tip.fill", "Preview Control Fill Style (synced with Theme Studio)"),
            .size = guikit::UiSize::Sm,
            .width = kSelectCompactW
        }).changed) {
            m_demoCtx.SelectPreviewFillStyle(keel::from_underlying<guikit::FillStyle>(previewFillIdx));
            ui.InvalidateAll();
        }

        static constexpr keel::StaticArray<keel::StringRef, 2> kPreviewShellLabels = {{
            "Docked",
            "Floating"
        }};
        keel::usize previewShellIdx = (m_demoCtx.studio.shellStyle == guikit::ShellStyle::Floating) ? 1u : 0u;
        if (guikit::Select(ui, previewShellIdx, kPreviewShellLabels, {
            .tooltip = ui.TrOr("demo.tip.shell", "Preview Shell Frame (Docked vs Floating, synced with Theme Studio)"),
            .size = guikit::UiSize::Sm,
            .width = 112.0f
        }).changed) {
            m_demoCtx.SelectPreviewShellStyle(previewShellIdx == 1u ? guikit::ShellStyle::Floating : guikit::ShellStyle::Docked);
            ui.InvalidateAll();
        }

        previewTb.Toggle(m_demoCtx.previewBounds, {
            .text = ui.TrOr("guikit.shell.bounds", "Bounds"),
            .icon = m_demoCtx.previewBounds ? guikit::Icon::Eye() : guikit::Icon::EyeOff(),
            .tooltip = ui.FormatTooltip(
                ui.TrOr("guikit.shell.bounds_tooltip", "Show Layout Bounding Boxes"),
                guikit::KeyAction::ToggleDebugBounds
            ),
            .variant = guikit::UiVariant::Info
        });

        previewTb.Toggle(m_demoCtx.previewInspect, {
            .text = ui.TrOr("guikit.shell.inspect", "Inspect"),
            .icon = guikit::Icon::Search(),
            .tooltip = ui.FormatTooltip(
                ui.TrOr("guikit.shell.inspect_tooltip", "Interactive Widget Inspector"),
                guikit::KeyAction::ToggleInspector
            ),
            .variant = guikit::UiVariant::Warning
        });

        previewTb.Spacer();

        const keel::StaticArray<keel::StringRef, 6> formFactorLabels = {{
            ui.TrOr("demo.preview.window", "Window"),
            ui.TrOr("demo.preview.tablet_l", "Tablet (Landscape)"),
            ui.TrOr("demo.preview.tablet_p", "Tablet (Portrait)"),
            ui.TrOr("demo.preview.phone_p", "Phone (Portrait)"),
            ui.TrOr("demo.preview.phone_l", "Phone (Landscape)"),
            ui.TrOr("demo.preview.full", "Full")
        }};
        if (guikit::Select(ui, m_demoCtx.previewFormFactorIdx, formFactorLabels, {
            .tooltip = ui.TrOr("demo.tip.form_factor", "Preview Viewport Form Factor & Orientation"),
            .size = guikit::UiSize::Sm,
            .width = kSelectWideW
        }).changed) {
            const PreviewFormFactor ff = keel::from_underlying<PreviewFormFactor>(
                keel::min<keel::usize>(m_demoCtx.previewFormFactorIdx, kPreviewFormFactorNames.size() - 1u)
            );
            const bool isDevice = (ff == PreviewFormFactor::TabletLandscape ||
                                   ff == PreviewFormFactor::TabletPortrait ||
                                   ff == PreviewFormFactor::PhonePortrait ||
                                   ff == PreviewFormFactor::PhoneLandscape);
            if (isDevice && m_demoCtx.previewZoomModeIdx == keel::as<keel::usize>(PreviewZoomMode::Zoom100)) {
                m_demoCtx.previewZoomModeIdx = keel::as<keel::usize>(PreviewZoomMode::Fit);
            }
            ui.InvalidateAll();
        }
    }
}

void ShowroomWindow::RenderCodePanel(guikit::Context& ui) {
    if (auto codePanel = guikit::BottomPanel(ui, m_demoCtx.previewShowCode, {
        .height = 240.0f,
        .resizable = true,
        .allowCollapse = true
    })) {
        if (auto codeTb = guikit::Toolbar(ui, {
            .style = guikit::ToolbarStyle::Header,
            .size = guikit::UiSize::Sm
        })) {
            guikit::Text(ui, ui.TrOr("demo.code.header", "GENERATED C++20 CODE"), {
                .role = guikit::TextRole::LabelSmall,
                .variant = guikit::UiVariant::Secondary
            });
            codeTb.Spacer();
            if (codeTb.Action({
                .text = ui.GetStrings().commandClose,
                .icon = guikit::Icon::Close(),
                .square = true,
                .tooltip = ui.TrOr("demo.code.close_tip", "Close Code Panel")
            }).clicked) {
                m_demoCtx.previewShowCode = false;
                ui.InvalidateAll();
            }
        }

        if (!IsLiveResizeFrame() || m_cachedCodeSnippet.empty() ||
            m_cachedCodeCategory != m_selectedCategory || m_cachedCodeExtension != m_selectedExtension) {
            if (m_selectedExtension >= 0 && keel::as<keel::usize>(m_selectedExtension) < m_extensions.size()) {
                auto fn = m_extensions[keel::as<keel::usize>(m_selectedExtension)].generateCode;
                m_cachedCodeSnippet = fn ? fn(m_demoCtx) : keel::String{};
            } else {
                m_cachedCodeSnippet = DispatchCodeGenerator(m_selectedCategory, m_demoCtx);
            }
            m_cachedCodeCategory = m_selectedCategory;
            m_cachedCodeExtension = m_selectedExtension;
        }
        guikit::TextArea(ui, m_cachedCodeSnippet, {
            .autoHeight = false,
            .readOnly = true,
            .showLineNumbers = true,
            .showCopyButton = true,
            .monospace = true,
            .allowZoom = true,
            .syntax = guikit::SyntaxConfig::Cpp(),
            .height = guikit::SizeMode::Stretch,
            .background = guikit::StateColor{},
            .border = {.radius = 0.0f}
        });
    }
}

void ShowroomWindow::RenderWorkspace(guikit::Context& ui) {
    if (auto workspaceRow = guikit::Row(ui, {.height = guikit::SizeMode::Stretch})) {
        RenderCatalogSidebar(ui);
        RenderInspectorSidebar(ui);

        if (auto contentCol = guikit::Column(ui, {
            .width = guikit::SizeMode::Stretch,
            .height = guikit::SizeMode::Stretch
        })) {
            RenderPreviewToolbar(ui);

            const bool extActive = (m_selectedExtension >= 0 && keel::as<keel::usize>(m_selectedExtension) < m_extensions.size());
            if (extActive || IsSandboxCategory(m_selectedCategory)) {
                const bool isFullStage = extActive ? true : IsFullStageCategory(m_selectedCategory);
                const bool isShellScreen = !extActive && (
                    m_selectedCategory == NavCategory::StyleThemeStudio ||
                    m_selectedCategory == NavCategory::StyleLocalization ||
                    m_selectedCategory == NavCategory::StyleKeymap ||
                    m_selectedCategory == NavCategory::SurfaceMenuBar ||
                    m_selectedCategory == NavCategory::SurfaceToolbar ||
                    m_selectedCategory == NavCategory::SurfaceActivityBar ||
                    m_selectedCategory == NavCategory::SurfaceSidebar ||
                    m_selectedCategory == NavCategory::SurfaceBottomPanel ||
                    m_selectedCategory == NavCategory::SurfaceStatusBar ||
                    m_selectedCategory == NavCategory::SurfaceHeaderBar ||
                    m_selectedCategory == NavCategory::SurfaceDockArea ||
                    m_selectedCategory == NavCategory::ViewConsole
                );
                const keel::StringRef title = extActive
                    ? m_extensions[keel::as<keel::usize>(m_selectedExtension)].title
                    : (m_selectedCategory == NavCategory::StyleThemeStudio
                        ? ui.TrOr("ts.window_title", CategoryDisplayTitle(m_selectedCategory))
                        : (m_selectedCategory == NavCategory::StyleLocalization
                            ? ui.TrOr("i18n.window_title", CategoryDisplayTitle(m_selectedCategory))
                            : (m_selectedCategory == NavCategory::StyleKeymap
                                ? ui.TrOr("keymap.window_title", CategoryDisplayTitle(m_selectedCategory))
                                : CategoryDisplayTitle(m_selectedCategory))));
                RenderPreviewViewport(ui, m_demoCtx, isFullStage, isShellScreen, title, [&]() {
                    if (extActive) {
                        if (auto fn = m_extensions[keel::as<keel::usize>(m_selectedExtension)].renderStage) {
                            fn(ui, m_demoCtx);
                        }
                    } else {
                        DispatchSandboxStage(ui, m_selectedCategory, m_demoCtx);
                    }
                });
                RenderCodePanel(ui);
            }
        }
    }
}

void ShowroomWindow::RenderBottomStatusBar(guikit::Context& ui) {
    if (auto sb = guikit::StatusBar(ui)) {
        const bool isGpuScene = (m_selectedExtension >= 0 &&
                                 keel::as<keel::usize>(m_selectedExtension) < m_extensions.size() &&
                                 m_extensions[keel::as<keel::usize>(m_selectedExtension)].isGpuScene);
        m_shellControls.RenderTelemetryStatus(*this, sb, isGpuScene);

        sb.Spacer();

        static const keel::StaticArray<guikit::CommandPaletteItem, 27> kGlobalCommands = {{
            {.text = "Go to Theme Studio (Palette × Chrome × Fill)", .category = "Style",    .description = "Presets, ChromeStyle, FillStyle, WCAG & JSON", .icon = guikit::Icon::Eye()},
            {.text = "Go to Localization",                           .category = "Style",    .description = "Locale, CLDR Plurals, UTF-8 JSON & Regional Formats", .icon = guikit::Icon::Info()},
            {.text = "Go to Keymap & Shortcuts",                     .category = "Style",    .description = "Live KeyAction recorder, conflict check & JSONC diff", .icon = guikit::Icon::Settings()},
            {.text = "Go to Element Form-Field Wrapper",             .category = "Layout",   .description = "5 ElementLayout modes & composite slots",      .icon = guikit::Icon::Settings()},
            {.text = "Go to SplitView Resizable Panes",              .category = "Layout",   .description = "Horizontal & Vertical splitters",              .icon = guikit::Icon::Copy()},
            {.text = "Go to Modal Dialogs",                          .category = "Overlays", .description = "Backdrops, confirmation & form modals",        .icon = guikit::Icon::Copy()},
            {.text = "Go to Popover Floating Card",                  .category = "Overlays", .description = "Anchored non-modal card & placements",         .icon = guikit::Icon::Flash()},
            {.text = "Go to ContextMenu",                            .category = "Overlays", .description = "Right-click & cursor-anchored menus",          .icon = guikit::Icon::Settings()},
            {.text = "Go to Toast Notifications",                    .category = "Overlays", .description = "Stacked notifications, variants & timers",     .icon = guikit::Icon::Info()},
            {.text = "Go to CommandPalette",                         .category = "Overlays", .description = "Fuzzy search launcher & global accelerators",  .icon = guikit::Icon::Search()},
            {.text = "Go to Tooltip Hover Hints",                    .category = "Overlays", .description = "Declarative, rich text & cursor-tracking",     .icon = guikit::Icon::Eye()},
            {.text = "Go to MenuButton Dropdown Trigger",            .category = "Actions",  .description = "Autonomous MenuScope & item-array button",     .icon = guikit::Icon::ChevronDown()},
            {.text = "Go to SplitButton Primary + Menu",             .category = "Actions",  .description = "Dual-zone primary action & dropdown chevron",  .icon = guikit::Icon::Play()},
            {.text = "Go to Breadcrumb Path Navigation",             .category = "Actions",  .description = "Hierarchical path trail & collapse",           .icon = guikit::Icon::Folder()},
            {.text = "Go to Pagination Control",                     .category = "Actions",  .description = "Page numbers & smart ellipsis jump",           .icon = guikit::Icon::ArrowRight()},
            {.text = "Go to Select / MultiSelect / ComboBox",        .category = "Fields",   .description = "Dropdown, live filter & tag chips",            .icon = guikit::Icon::Plus()},
            {.text = "Go to DatePicker & TimePicker",                .category = "Fields",   .description = "Calendar grid & time stepper",                 .icon = guikit::Icon::Edit()},
            {.text = "Go to SpinBox Numeric Stepper",                .category = "Fields",   .description = "Inline, Detached & Split steppers",            .icon = guikit::Icon::Plus()},
            {.text = "Go to TagInput Editable Chips",                .category = "Fields",   .description = "Editable tag pills & delimiter split",         .icon = guikit::Icon::Edit()},
            {.text = "Go to ColorPicker HSV/HEX",                    .category = "Fields",   .description = "2D SV canvas, hue & alpha sliders",            .icon = guikit::Icon::Eye()},
            {.text = "Go to LevelMeter / Segmented VU Meter",        .category = "Display",  .description = "LED dB meters, peak-hold & clip LED",          .icon = guikit::Icon::Play()},
            {.text = "Go to Table / Virtualized Grid",               .category = "Views",    .description = "100,000 rows virtualized data grid",           .icon = guikit::Icon::Copy()},
            {.text = "Go to Console / Interactive REPL & Log Viewer",.category = "Views",    .description = "REPL prompt, Tab-completion, streaming & filters", .icon = guikit::Icon::Play()},
            {.text = "Toggle Preview Dark / Light Theme",            .category = "Style",    .description = "Switch stage palette mode (Theme Studio)",     .icon = guikit::Icon::Refresh()},
            {.text = "Cycle UI Language (EN / RU / DE / FR)",        .category = "Style",    .description = "Switch shell & preview Locale live",           .icon = guikit::Icon::Refresh()},
            {.text = "Toggle Generated C++20 Code Panel",            .category = "View",     .description = "Show or hide bottom code generator",           .icon = guikit::Icon::Eye()},
            {.text = "Toggle Docked / Floating Island Shell",        .category = "View",     .description = "Switch between flush IDE & floating island frame", .icon = guikit::Icon::Copy()}
        }};

        const auto cmdResp = m_shellControls.RenderCommandPalette(*this, sb, kGlobalCommands);

        if (m_selectedExtension >= 0 || IsSandboxCategory(m_selectedCategory)) {
            if (sb.Action({
                .text = ui.TrOr("demo.status.cpp_code", "C++ Code"),
                .icon = m_demoCtx.previewShowCode ? guikit::Icon::Eye() : guikit::Icon::EyeOff(),
                .tooltip = ui.TrOr("demo.status.cpp_code_tip", "Toggle BottomPanel C++20 Code Generator"),
                .active = m_demoCtx.previewShowCode
            }).clicked) {
                m_demoCtx.previewShowCode = !m_demoCtx.previewShowCode;
                ui.InvalidateAll();
            }
        }

        if (cmdResp.changed && cmdResp.selectedIndex >= 0) {
            switch (cmdResp.selectedIndex) {
                case 0:  m_selectedExtension = -1; m_selectedCategory = NavCategory::StyleThemeStudio; break;
                case 1:  m_selectedExtension = -1; m_selectedCategory = NavCategory::StyleLocalization; break;
                case 2:  m_selectedExtension = -1; m_selectedCategory = NavCategory::StyleKeymap; break;
                case 3:  m_selectedExtension = -1; m_selectedCategory = NavCategory::LayoutElement; break;
                case 4:  m_selectedExtension = -1; m_selectedCategory = NavCategory::LayoutSplitView; break;
                case 5:  m_selectedExtension = -1; m_selectedCategory = NavCategory::OverlayModal; break;
                case 6:  m_selectedExtension = -1; m_selectedCategory = NavCategory::OverlayPopover; break;
                case 7:  m_selectedExtension = -1; m_selectedCategory = NavCategory::OverlayContextMenu; break;
                case 8:  m_selectedExtension = -1; m_selectedCategory = NavCategory::OverlayToast; break;
                case 9:  m_selectedExtension = -1; m_selectedCategory = NavCategory::OverlayCommandPalette; break;
                case 10: m_selectedExtension = -1; m_selectedCategory = NavCategory::OverlayTooltip; break;
                case 11: m_selectedExtension = -1; m_selectedCategory = NavCategory::ActionMenuButton; break;
                case 12: m_selectedExtension = -1; m_selectedCategory = NavCategory::ActionSplitButton; break;
                case 13: m_selectedExtension = -1; m_selectedCategory = NavCategory::ActionBreadcrumb; break;
                case 14: m_selectedExtension = -1; m_selectedCategory = NavCategory::ActionPagination; break;
                case 15: m_selectedExtension = -1; m_selectedCategory = NavCategory::FieldSelect; break;
                case 16: m_selectedExtension = -1; m_selectedCategory = NavCategory::FieldDatePicker; break;
                case 17: m_selectedExtension = -1; m_selectedCategory = NavCategory::FieldSpinBox; break;
                case 18: m_selectedExtension = -1; m_selectedCategory = NavCategory::FieldTagInput; break;
                case 19: m_selectedExtension = -1; m_selectedCategory = NavCategory::FieldColorPicker; break;
                case 20: m_selectedExtension = -1; m_selectedCategory = NavCategory::DisplayLevelMeter; break;
                case 21: m_selectedExtension = -1; m_selectedCategory = NavCategory::ViewTable; break;
                case 22: m_selectedExtension = -1; m_selectedCategory = NavCategory::ViewConsole; break;
                case 23:
                    m_demoCtx.TogglePreviewDarkLight();
                    break;
                case 24:
                    ApplyShowroomLocale((m_demoCtx.shellLocaleIdx + 1u) % 4u);
                    break;
                case 25:
                    m_demoCtx.previewShowCode = !m_demoCtx.previewShowCode;
                    break;
                case 26:
                    SetShellFloating(!IsShellFloating());
                    break;
                default: break;
            }
            ui.InvalidateAll();
        }
    }
}

void ShowroomWindow::DispatchInspector(guikit::Context& ui, NavCategory cat, ShowroomContext& ctx) {
    using InspectorFn = void (*)(guikit::Context&, ShowroomContext&);
    static constexpr keel::StaticArray<InspectorFn, kNavCategoryCount> kInspectors = {
        // 1. STYLE
        &RenderThemeStudioInspector,
        &RenderLocalizationInspector,
        &RenderKeymapInspector,
        // 2. LAYOUT
        &RenderRowInspector,
        &RenderColumnInspector,
        &RenderWrapInspector,
        &RenderGridInspector,
        &RenderScrollAreaInspector,
        &RenderSplitViewInspector,
        &RenderElementInspector,
        // 3. SURFACES
        &RenderBoxInspector,
        &RenderCardInspector,
        &RenderAccordionInspector,
        &RenderCarouselInspector,
        &RenderMenuBarInspector,
        &RenderToolbarInspector,
        &RenderSidebarInspector,
        &RenderActivityBarInspector,
        &RenderBottomPanelInspector,
        &RenderStatusBarInspector,
        &RenderHeaderBarInspector,
        &RenderDockAreaInspector,
        // 4. OVERLAYS
        &RenderModalInspector,
        &RenderPopoverInspector,
        &RenderContextMenuInspector,
        &RenderToastInspector,
        &RenderCommandPaletteInspector,
        &RenderTooltipInspector,
        &RenderSystemDialogsInspector,
        // 5. ACTIONS
        &RenderButtonInspector,
        &RenderMenuButtonInspector,
        &RenderSplitButtonInspector,
        &RenderSegmentedInspector,
        &RenderTabBarInspector,
        &RenderBreadcrumbInspector,
        &RenderPaginationInspector,
        // 6. FIELDS
        &RenderInputInspector,
        &RenderSelectInspector,
        &RenderMultiSelectInspector,
        &RenderTagInputInspector,
        &RenderSpinBoxInspector,
        &RenderDatePickerInspector,
        &RenderColorPickerInspector,
        // 7. CONTROLS
        &RenderCheckboxInspector,
        &RenderRadioInspector,
        &RenderSwitchInspector,
        &RenderSliderInspector,
        &RenderStepSliderInspector,
        &RenderRangeSliderInspector,
        &RenderHybridSliderInspector,
        &RenderKnobInspector,
        // 8. DISPLAY
        &RenderHeadingInspector,
        &RenderTagInspector,
        &RenderProgressBarInspector,
        &RenderLevelMeterInspector,
        &RenderReadoutInspector,
        &RenderImageInspector,
        // 9. VIEWS
        &RenderTableInspector,
        &RenderTreeViewInspector,
        &RenderMarkdownInspector,
        &RenderCodeEditorInspector,
        &RenderConsoleInspector,
        &RenderImageViewInspector,
        &RenderSchematicInspector,
    };
    static_assert(kInspectors.size() == kNavCategoryCount);

    const keel::usize idx = keel::as<keel::usize>(cat);
    if (idx < kInspectors.size()) {
        kInspectors[idx](ui, ctx);
    }
}

void ShowroomWindow::DispatchSandboxStage(guikit::Context& ui, NavCategory cat, ShowroomContext& ctx) {
    using StageFn = void (*)(guikit::Context&, ShowroomContext&);
    static constexpr keel::StaticArray<StageFn, kNavCategoryCount> kStages = {
        // 1. STYLE
        &RenderThemeStudioStage,
        &RenderLocalizationStage,
        &RenderKeymapStage,
        // 2. LAYOUT
        &RenderRowStage,
        &RenderColumnStage,
        &RenderWrapStage,
        &RenderGridStage,
        &RenderScrollAreaStage,
        &RenderSplitViewStage,
        &RenderElementStage,
        // 3. SURFACES
        &RenderBoxStage,
        &RenderCardStage,
        &RenderAccordionStage,
        &RenderCarouselStage,
        &RenderMenuBarStage,
        &RenderToolbarStage,
        &RenderSidebarStage,
        &RenderActivityBarStage,
        &RenderBottomPanelStage,
        &RenderStatusBarStage,
        &RenderHeaderBarStage,
        &RenderDockAreaStage,
        // 4. OVERLAYS
        &RenderModalStage,
        &RenderPopoverStage,
        &RenderContextMenuStage,
        &RenderToastStage,
        &RenderCommandPaletteStage,
        &RenderTooltipStage,
        &RenderSystemDialogsStage,
        // 5. ACTIONS
        &RenderButtonStage,
        &RenderMenuButtonStage,
        &RenderSplitButtonStage,
        &RenderSegmentedStage,
        &RenderTabBarStage,
        &RenderBreadcrumbStage,
        &RenderPaginationStage,
        // 6. FIELDS
        &RenderInputStage,
        &RenderSelectStage,
        &RenderMultiSelectStage,
        &RenderTagInputStage,
        &RenderSpinBoxStage,
        &RenderDatePickerStage,
        &RenderColorPickerStage,
        // 7. CONTROLS
        &RenderCheckboxStage,
        &RenderRadioStage,
        &RenderSwitchStage,
        &RenderSliderStage,
        &RenderStepSliderStage,
        &RenderRangeSliderStage,
        &RenderHybridSliderStage,
        &RenderKnobStage,
        // 8. DISPLAY
        &RenderHeadingStage,
        &RenderTagStage,
        &RenderProgressBarStage,
        &RenderLevelMeterStage,
        &RenderReadoutStage,
        &RenderImageStage,
        // 9. VIEWS
        &RenderTableStage,
        &RenderTreeViewStage,
        &RenderMarkdownStage,
        &RenderCodeEditorStage,
        &RenderConsoleStage,
        &RenderImageViewStage,
        &RenderSchematicStage,
    };
    static_assert(kStages.size() == kNavCategoryCount);

    const keel::usize idx = keel::as<keel::usize>(cat);
    if (idx < kStages.size()) {
        kStages[idx](ui, ctx);
    }
}

keel::String ShowroomWindow::DispatchCodeGenerator(NavCategory cat, const ShowroomContext& ctx) {
    using CodeGenFn = keel::String (*)(const ShowroomContext&);
    static constexpr keel::StaticArray<CodeGenFn, kNavCategoryCount> kGenerators = {
        // 1. STYLE
        &GenerateThemeStudioCode,
        &GenerateLocalizationCode,
        &GenerateKeymapCode,
        // 2. LAYOUT
        &GenerateRowCode,
        &GenerateColumnCode,
        &GenerateWrapCode,
        &GenerateGridCode,
        &GenerateScrollAreaCode,
        &GenerateSplitViewCode,
        &GenerateElementCode,
        // 3. SURFACES
        &GenerateBoxCode,
        &GenerateCardCode,
        &GenerateAccordionCode,
        &GenerateCarouselCode,
        &GenerateMenuBarCode,
        &GenerateToolbarCode,
        &GenerateSidebarCode,
        &GenerateActivityBarCode,
        &GenerateBottomPanelCode,
        &GenerateStatusBarCode,
        &GenerateHeaderBarCode,
        &GenerateDockAreaCode,
        // 4. OVERLAYS
        &GenerateModalCode,
        &GeneratePopoverCode,
        &GenerateContextMenuCode,
        &GenerateToastCode,
        &GenerateCommandPaletteCode,
        &GenerateTooltipCode,
        &GenerateSystemDialogsCode,
        // 5. ACTIONS
        &GenerateButtonCode,
        &GenerateMenuButtonCode,
        &GenerateSplitButtonCode,
        &GenerateSegmentedCode,
        &GenerateTabBarCode,
        &GenerateBreadcrumbCode,
        &GeneratePaginationCode,
        // 6. FIELDS
        &GenerateInputCode,
        &GenerateSelectCode,
        &GenerateMultiSelectCode,
        &GenerateTagInputCode,
        &GenerateSpinBoxCode,
        &GenerateDatePickerCode,
        &GenerateColorPickerCode,
        // 7. CONTROLS
        &GenerateCheckboxCode,
        &GenerateRadioCode,
        &GenerateSwitchCode,
        &GenerateSliderCode,
        &GenerateStepSliderCode,
        &GenerateRangeSliderCode,
        &GenerateHybridSliderCode,
        &GenerateKnobCode,
        // 8. DISPLAY
        &GenerateHeadingCode,
        &GenerateTagCode,
        &GenerateProgressBarCode,
        &GenerateLevelMeterCode,
        &GenerateReadoutCode,
        &GenerateImageCode,
        // 9. VIEWS
        &GenerateTableCode,
        &GenerateTreeViewCode,
        &GenerateMarkdownCode,
        &GenerateCodeEditorCode,
        &GenerateConsoleCode,
        &GenerateImageViewCode,
        &GenerateSchematicCode,
    };
    static_assert(kGenerators.size() == kNavCategoryCount);

    const keel::usize idx = keel::as<keel::usize>(cat);
    if (idx < kGenerators.size()) {
        return kGenerators[idx](ctx);
    }
    return {};
}

} // namespace guikit::showroom
