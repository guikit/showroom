#pragma once

#include "showroom_context.hpp"
#include "guikit/guikit.hpp"
#include "keel/keel.h"

namespace guikit::showroom {

/// Optional showcase screen registered by external GuiKit ecosystem modules (geo, signal, cockpit, diagram).
struct ShowroomExtensionScreen {
    keel::StringRef navLabel{};
    keel::StringRef title{};
    guikit::Icon icon{};
    bool isGpuScene{false};
    void (*renderInspector)(guikit::Context&, ShowroomContext&){nullptr};
    void (*renderStage)(guikit::Context&, ShowroomContext&){nullptr};
    keel::String (*generateCode)(const ShowroomContext&){nullptr};
    void (*releaseBuffers)() noexcept{nullptr};
};

/// Interactive showcase workbench window for the GuiKit C++20 vector GUI library.
class ShowroomWindow : public guikit::MainWindow {
public:
    explicit ShowroomWindow(bool customHeader = false);
    ~ShowroomWindow() override = default;

    /// Registers an additional domain module showcase screen under the "2D SCENES" catalog section.
    void RegisterExtension(ShowroomExtensionScreen ext);

protected:
    void OnInit() override;
    void OnResize(keel::i32 width, keel::i32 height) override;
    void OnRender(guikit::Context& ui) override;

private:
    void RenderTopToolbar(guikit::Context& ui);
    void RenderCatalogSidebar(guikit::Context& ui);
    void RenderInspectorSidebar(guikit::Context& ui);
    void RenderPreviewToolbar(guikit::Context& ui);
    void RenderCodePanel(guikit::Context& ui);
    void RenderWorkspace(guikit::Context& ui);
    void RenderBottomStatusBar(guikit::Context& ui);
    void ApplyShowroomLocale(keel::usize localeIdx) noexcept;

    static void DispatchInspector(guikit::Context& ui, NavCategory cat, ShowroomContext& ctx);
    static void DispatchSandboxStage(guikit::Context& ui, NavCategory cat, ShowroomContext& ctx);
    static keel::String DispatchCodeGenerator(NavCategory cat, const ShowroomContext& ctx);

    guikit::ShellControls m_shellControls;
    guikit::SidebarMode m_navSidebarMode = guikit::SidebarMode::Expanded;
    guikit::SidebarMode m_inspectorSidebarMode = guikit::SidebarMode::Expanded;
    bool m_responsiveInitDone = false;
    bool m_wasNarrowViewport = false;
    guikit::SidebarMode m_prevNavMode = guikit::SidebarMode::Expanded;
    guikit::SidebarMode m_prevInspectorMode = guikit::SidebarMode::Expanded;
    NavCategory m_selectedCategory = NavCategory::StyleThemeStudio;
    keel::i32 m_selectedExtension = -1;
    NavCategory m_prevRenderedCategory = NavCategory::StyleThemeStudio;
    keel::i32 m_prevRenderedExtension = -1;
    NavCategory m_cachedCodeCategory = NavCategory::DisplayHeading;
    keel::i32 m_cachedCodeExtension = -1;
    keel::String m_cachedCodeSnippet;
    keel::Array<ShowroomExtensionScreen> m_extensions;
    ShowroomContext m_demoCtx;
};

} // namespace guikit::showroom
