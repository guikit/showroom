#include "../showroom_context.hpp"
#include "guikit/layout/grid.hpp"
#include "guikit/layout/scroll_area.hpp"

namespace guikit::showroom {

namespace {

struct GridDemoState {
    keel::u32 equalColumns = 3;
    keel::u32 equalItemCount = 6;
    keel::f32 minColWidth = 0.0f;
    keel::f32 gap = 12.0f;
    keel::f32 runGap = 12.0f;
    keel::f32 padding = 16.0f;
    keel::usize alignIdx = 3; // 0=Start, 1=Center, 2=End, 3=Stretch
};

GridDemoState s_grid;

constexpr keel::StaticArray<keel::StringRef, 4> kAlignNames = {
    "Start", "Center", "End", "Stretch"
};

void RenderGridCard(
    guikit::Context& ui,
    keel::StringRef title,
    keel::f32 minHeight
) {
    if (auto card = guikit::Card(ui, {
        .padding = guikit::Padding::All(14.0f),
        .width = guikit::SizeMode::Stretch,
        .height = guikit::SizeMode::Stretch,
        .minHeight = minHeight
    })) {
        guikit::Text(ui, title);
    }
}

} // namespace

void RenderGridInspector(guikit::Context& ui, ShowroomContext& ctx) {
    const bool isEqualCols = (ctx.GetDemoVariant(NavCategory::LayoutGrid) == 1u);

    if (isEqualCols) {
        if (auto el = guikit::Element(ui, {.label = "Columns"})) {
            guikit::Slider(ui, s_grid.equalColumns, 1u, 6u, {.valueFormat = "{} cols", .step = 1.0});
        }
        if (auto el = guikit::Element(ui, {.label = "Item Count"})) {
            guikit::Slider(ui, s_grid.equalItemCount, 3u, 12u, {.valueFormat = "{} items", .step = 1.0});
        }
    }

    if (auto el = guikit::Element(ui, {
        .label = "Min Column Width",
        .description = "Auto-wrap cells when track drops below threshold (0 = fixed tracks)"
    })) {
        guikit::Slider(ui, s_grid.minColWidth, 0.0f, 220.0f, {.valueFormat = "{:.0f} px", .step = 10.0f});
    }

    if (auto el = guikit::Element(ui, {.label = "Column Gap"})) {
        guikit::Slider(ui, s_grid.gap, 0.0f, 28.0f, {.valueFormat = "{:.0f} px", .step = 2.0f});
    }

    if (auto el = guikit::Element(ui, {.label = "Row Gap"})) {
        guikit::Slider(ui, s_grid.runGap, 0.0f, 28.0f, {.valueFormat = "{:.0f} px", .step = 2.0f});
    }

    if (auto el = guikit::Element(ui, {.label = "Padding"})) {
        guikit::Slider(ui, s_grid.padding, 0.0f, 32.0f, {.valueFormat = "{:.0f} px", .step = 2.0f});
    }

    if (auto el = guikit::Element(ui, {
        .label = "Row Align",
        .layout = guikit::ElementLayout::Stacked
    })) {
        guikit::Segmented(ui, s_grid.alignIdx, kAlignNames);
    }
}

void RenderGridStage(guikit::Context& ui, ShowroomContext& ctx) {
    const bool isEqualCols = (ctx.GetDemoVariant(NavCategory::LayoutGrid) == 1u);
    const auto& pal = ui.GetThemePalette();
    const guikit::Alignment align = keel::from_underlying<guikit::Alignment>(s_grid.alignIdx);

    if (auto frame = guikit::ScrollArea(ui, {
        .orientation = guikit::Orientation::Vertical,
        .scrollbar = guikit::VisibilityPolicy::Auto,
        .width = guikit::SizeMode::Stretch,
        .height = guikit::SizeMode::Stretch,
        .background = {pal.background.WithAlphaF(0.45f)},
        .border = {.width = 1.0f, .radius = ui.GetTheme().GetRadius(guikit::UiSize::Md), .color = {pal.borderSubtle}}
    })) {
        if (!isEqualCols) {
            if (auto grid = guikit::Grid(ui, {
                .columns = 12,
                .minColWidth = s_grid.minColWidth,
                .gap = s_grid.gap,
                .runGap = s_grid.runGap,
                .padding = guikit::Padding::All(s_grid.padding),
                .align = align
            })) {
                if (auto c = grid.Cell8()) {
                    RenderGridCard(ui, "Item 1 (8/12)", 112.0f);
                }
                if (auto c = grid.Cell4()) {
                    RenderGridCard(ui, "Item 2 (4/12)", 84.0f);
                }
                if (auto c = grid.Cell6()) {
                    RenderGridCard(ui, "Item 3 (6/12)", 92.0f);
                }
                if (auto c = grid.Cell6()) {
                    RenderGridCard(ui, "Item 4 (6/12)", 72.0f);
                }
                if (auto c = grid.Cell4()) {
                    RenderGridCard(ui, "Item 5 (4/12)", 76.0f);
                }
                if (auto c = grid.Cell4()) {
                    RenderGridCard(ui, "Item 6 (4/12)", 96.0f);
                }
                if (auto c = grid.Cell4()) {
                    RenderGridCard(ui, "Item 7 (4/12)", 76.0f);
                }
            }
        } else {
            if (auto grid = guikit::Grid(ui, {
                .columns = keel::as<keel::i32>(s_grid.equalColumns),
                .minColWidth = s_grid.minColWidth,
                .gap = s_grid.gap,
                .runGap = s_grid.runGap,
                .padding = guikit::Padding::All(s_grid.padding),
                .align = align
            })) {
                for (keel::u32 i = 0; i < s_grid.equalItemCount; ++i) {
                    auto scope = ui.IdScope(keel::as<keel::u64>(i));
                    const keel::f32 minH = (i % 2u == 0u) ? 88.0f : 68.0f;
                    if (auto c = grid.Cell(1)) {
                        RenderGridCard(ui, ui.Format("Item {:02u}", i + 1u), minH);
                    }
                }
            }
        }
    }
}

keel::String GenerateGridCode(const ShowroomContext& ctx) {
    const bool isEqualCols = (ctx.GetDemoVariant(NavCategory::LayoutGrid) == 1u);
    const keel::StringRef alignName = kAlignNames[s_grid.alignIdx];

    if (!isEqualCols) {
        return keel::format(
            "if (auto grid = guikit::Grid(ui, {{\n"
            "    .columns = 12,\n"
            "    .minColWidth = {:.0f}.0f,\n"
            "    .gap = {:.0f}.0f,\n"
            "    .runGap = {:.0f}.0f,\n"
            "    .padding = guikit::Padding::All({:.0f}.0f),\n"
            "    .align = guikit::Alignment::{}\n"
            "}})) {{\n"
            "    if (auto c = grid.Cell8()) {{\n"
            "        if (auto card = guikit::Card(ui, {{.height = guikit::SizeMode::Stretch}})) {{\n"
            "            guikit::Text(ui, \"Item 1 (8/12)\");\n"
            "        }}\n"
            "    }}\n"
            "    if (auto c = grid.Cell4()) {{\n"
            "        if (auto card = guikit::Card(ui, {{.height = guikit::SizeMode::Stretch}})) {{\n"
            "            guikit::Text(ui, \"Item 2 (4/12)\");\n"
            "        }}\n"
            "    }}\n"
            "    if (auto c = grid.Cell6()) {{\n"
            "        if (auto card = guikit::Card(ui, {{.height = guikit::SizeMode::Stretch}})) {{\n"
            "            guikit::Text(ui, \"Item 3 (6/12)\");\n"
            "        }}\n"
            "    }}\n"
            "    if (auto c = grid.Cell6()) {{\n"
            "        if (auto card = guikit::Card(ui, {{.height = guikit::SizeMode::Stretch}})) {{\n"
            "            guikit::Text(ui, \"Item 4 (6/12)\");\n"
            "        }}\n"
            "    }}\n"
            "    if (auto c = grid.Cell4()) {{\n"
            "        if (auto card = guikit::Card(ui, {{.height = guikit::SizeMode::Stretch}})) {{\n"
            "            guikit::Text(ui, \"Item 5 (4/12)\");\n"
            "        }}\n"
            "    }}\n"
            "    if (auto c = grid.Cell4()) {{\n"
            "        if (auto card = guikit::Card(ui, {{.height = guikit::SizeMode::Stretch}})) {{\n"
            "            guikit::Text(ui, \"Item 6 (4/12)\");\n"
            "        }}\n"
            "    }}\n"
            "    if (auto c = grid.Cell4()) {{\n"
            "        if (auto card = guikit::Card(ui, {{.height = guikit::SizeMode::Stretch}})) {{\n"
            "            guikit::Text(ui, \"Item 7 (4/12)\");\n"
            "        }}\n"
            "    }}\n"
            "}}",
            s_grid.minColWidth,
            s_grid.gap,
            s_grid.runGap,
            s_grid.padding,
            alignName
        );
    }

    return keel::format(
        "if (auto grid = guikit::Grid(ui, {{\n"
        "    .columns = {},\n"
        "    .minColWidth = {:.0f}.0f,\n"
        "    .gap = {:.0f}.0f,\n"
        "    .runGap = {:.0f}.0f,\n"
        "    .padding = guikit::Padding::All({:.0f}.0f),\n"
        "    .align = guikit::Alignment::{}\n"
        "}})) {{\n"
        "    for (int i = 0; i < {}; ++i) {{\n"
        "        auto scope = ui.IdScope(i);\n"
        "        if (auto cell = grid.Cell(1)) {{\n"
        "            if (auto card = guikit::Card(ui, {{.height = guikit::SizeMode::Stretch}})) {{\n"
        "                guikit::Text(ui, ui.Format(\"Item {{:02d}}\", i + 1));\n"
        "            }}\n"
        "        }}\n"
        "    }}\n"
        "}}",
        s_grid.equalColumns,
        s_grid.minColWidth,
        s_grid.gap,
        s_grid.runGap,
        s_grid.padding,
        alignName,
        s_grid.equalItemCount
    );
}

} // namespace guikit::showroom
