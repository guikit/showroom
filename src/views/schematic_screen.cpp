#include "../showroom_context.hpp"
#include "schematic_primitives.hpp"

namespace guikit::showroom {

namespace {
struct SchematicState {
    guikit::SceneBackground bg = guikit::SceneBackground::Solid;
    static constexpr keel::StaticArray<keel::StringRef, 4> bgNames = {
        "Solid", "Checker", "Dots", "Lines"
    };
    bool selectableItems = true;
    bool showControls = true;
    bool showScrollbars = true;
    keel::f32 radius = 8.0f;
    keel::f32 gridStep = 32.0f;
};
SchematicState s_state;
} // namespace

void RenderSchematicInspector(guikit::Context& ui, ShowroomContext&) {
    if (auto el = guikit::Element(ui, {.label = "Canvas Backdrop"})) {
        guikit::Segmented(ui, s_state.bg, SchematicState::bgNames);
    }
    if (auto el = guikit::Element(ui, {.label = "Interactive Item Selection"})) {
        guikit::Switch(ui, s_state.selectableItems);
    }
    if (auto el = guikit::Element(ui, {.label = "Floating Zoom & Inspector HUD"})) {
        guikit::Switch(ui, s_state.showControls);
    }
    if (auto el = guikit::Element(ui, {.label = "2D Scrollbars (H + V)"})) {
        guikit::Switch(ui, s_state.showScrollbars);
    }
    if (auto el = guikit::Element(ui, {.label = "Viewport Radius"})) {
        guikit::Slider(ui, s_state.radius, 0.0f, 20.0f, {.valueFormat = "{:.0f} px"});
    }
    if (auto el = guikit::Element(ui, {.label = "Grid Step"})) {
        guikit::Slider(ui, s_state.gridStep, 12.0f, 64.0f, {.valueFormat = "{:.0f} px"});
    }
}

void RenderSchematicStage(guikit::Context& ui, ShowroomContext& ctx) {
    const auto schemPal = ctx.previewLightMode
        ? SchematicPalette::VintagePaper()
        : SchematicPalette::DarkCad();
    if (auto scene = guikit::Scene(ui, {
        .worldSize = guikit::Vec2{2200.0f, 920.0f},
        .backgroundStyle = s_state.bg,
        .gridStep = s_state.gridStep,
        .selectableItems = s_state.selectableItems,
        .showScrollbars = s_state.showScrollbars,
        .showControls = s_state.showControls,
        .height = guikit::SizeMode::Stretch,
        .border = {.width = 1.0f, .radius = s_state.radius}
    })) {
        RenderQuad303Schematic(scene, schemPal);
    }
}

keel::String GenerateSchematicCode(const ShowroomContext& ctx) {
    return keel::format(
        "if (auto scene = guikit::Scene(ui, {{\n"
        "    .worldSize = guikit::Vec2{{2200.0f, 920.0f}},\n"
        "    .backgroundStyle = guikit::SceneBackground::{},\n"
        "    .gridStep = {:.1f}f,\n"
        "    .height = guikit::SizeMode::Stretch,\n"
        "    .selectableItems = {},\n"
        "    .showScrollbars = {},\n"
        "    .showControls = {},\n"
        "    .border = {{.width = 1.0f, .radius = {:.1f}f}}\n"
        "}})) {{\n"
        "    // Interactive BS 3939 Vector Schematic Primitives via scene.Item(...)\n"
        "    const auto pal = guikit::showroom::SchematicPalette::{}();\n"
        "    guikit::showroom::RenderQuad303Schematic(scene, pal);\n"
        "}}",
        SchematicState::bgNames[keel::as<keel::usize>(s_state.bg)],
        s_state.gridStep,
        s_state.selectableItems ? "true" : "false",
        s_state.showScrollbars ? "true" : "false",
        s_state.showControls ? "true" : "false",
        s_state.radius,
        ctx.previewLightMode ? "VintagePaper" : "DarkCad"
    );
}

} // namespace guikit::showroom
