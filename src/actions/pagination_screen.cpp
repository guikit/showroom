#include "../showroom_context.hpp"

namespace guikit::showroom {

namespace {

struct PaginationDemoState {
    keel::usize currentPage{4};
    keel::i32 totalPages{20};
    keel::i32 siblingCount{1};
    bool showFirstLast{true};
    bool showPrevNext{true};
    bool showPageInfo{true};
    bool interactiveEllipsis{false};
    bool showSurfaceBox{false};
};

PaginationDemoState s_pg;

} // namespace

void RenderPaginationInspector(guikit::Context& ui, ShowroomContext& ctx) {
    if (auto el = guikit::Element(ui, {.label = "Control Size"})) {
        guikit::StepSlider(ui, ctx.controlsSize, {.showTicks = true, .showLabels = true, .includeNone = true});
    }

    if (auto el = guikit::Element(ui, {.label = "Semantic Variant"})) {
        guikit::Select(ui, ctx.btnVariant, kUiVariantNames);
    }

    guikit::Heading(ui, {
        .label = "Pagination Options",
        .level = guikit::HeadingLevel::H6,
        .separator = guikit::HeadingSeparator::Bottom
    });

    if (auto el = guikit::Element(ui, {.label = "Total Pages"})) {
        if (guikit::Slider(ui, s_pg.totalPages, 3, 30, {.valueFormat = "{} pages"}).changed) {
            if (s_pg.currentPage >= keel::as<keel::usize>(s_pg.totalPages)) {
                s_pg.currentPage = keel::as<keel::usize>(s_pg.totalPages - 1);
            }
        }
    }

    if (auto el = guikit::Element(ui, {
        .label = "Sibling Count",
        .description = "Neighbors shown on each side of active page"
    })) {
        guikit::Slider(ui, s_pg.siblingCount, 0, 3, {.valueFormat = "{}"});
    }

    if (auto el = guikit::Element(ui, {
        .label = "Fast-Jump Ellipsis (...)",
        .description = "Off = static separator (MUI/Shadcn); On = fast-jump button (Ant Design)"
    })) {
        guikit::Switch(ui, s_pg.interactiveEllipsis);
    }

    if (auto el = guikit::Element(ui, {.label = "First / Last Buttons (« »)"})) {
        guikit::Switch(ui, s_pg.showFirstLast);
    }
    if (auto el = guikit::Element(ui, {.label = "Prev / Next Buttons (‹ ›)"})) {
        guikit::Switch(ui, s_pg.showPrevNext);
    }
    if (auto el = guikit::Element(ui, {.label = "Page Info Summary"})) {
        guikit::Switch(ui, s_pg.showPageInfo);
    }
    if (auto el = guikit::Element(ui, {.label = "Surface Well Frame"})) {
        guikit::Switch(ui, s_pg.showSurfaceBox);
    }
    if (auto el = guikit::Element(ui, {.label = "Disabled State"})) {
        guikit::Switch(ui, ctx.elemDisabled);
    }
}

void RenderPaginationStage(guikit::Context& ui, ShowroomContext& ctx) {
    const keel::usize totalPages = keel::as<keel::usize>(keel::max(1, s_pg.totalPages));
    if (s_pg.currentPage >= totalPages) {
        s_pg.currentPage = totalPages - 1;
    }

    auto renderPager = [&]() {
        guikit::Pagination(ui, s_pg.currentPage, totalPages, {
            .siblingCount = keel::as<keel::u32>(keel::max(0, s_pg.siblingCount)),
            .showFirstLast = s_pg.showFirstLast,
            .showPrevNext = s_pg.showPrevNext,
            .showPageInfo = s_pg.showPageInfo,
            .interactiveEllipsis = s_pg.interactiveEllipsis,
            .disabled = ctx.elemDisabled,
            .size = ctx.controlsSize,
            .variant = ctx.btnVariant
        });
    };

    if (s_pg.showSurfaceBox) {
        if (auto well = guikit::Box(ui, {
            .padding = guikit::Padding::Symmetric(10.0f, 6.0f),
            .width = guikit::SizeMode::Fit,
            .border = {.width = 1.0f},
            .surface = guikit::SurfaceRole::Flat
        })) {
            renderPager();
        }
    } else {
        renderPager();
    }
}

keel::String GeneratePaginationCode(const ShowroomContext& ctx) {
    const bool hasCustomSize = (ctx.controlsSize != guikit::UiSize::None && ctx.controlsSize != guikit::UiSize::Md);
    const keel::FixedString<64> sizeLineIndented = hasCustomSize
        ? keel::format_fixed<64>("        .size = guikit::UiSize::{},\n", SizeName(ctx.controlsSize))
        : keel::FixedString<64>{};
    const keel::FixedString<64> sizeLineTop = hasCustomSize
        ? keel::format_fixed<64>("    .size = guikit::UiSize::{},\n", SizeName(ctx.controlsSize))
        : keel::FixedString<64>{};
    const keel::FixedString<64> variantCode = keel::format_fixed<64>("guikit::UiVariant::{}", VariantName(ctx.btnVariant));

    if (s_pg.showSurfaceBox) {
        return keel::format(
            "if (auto well = guikit::Box(ui, {{\n"
            "    .width = guikit::SizeMode::Fit,\n"
            "    .padding = guikit::Padding::Symmetric(10.0f, 6.0f),\n"
            "    .border = {{.width = 1.0f}},\n"
            "    .surface = guikit::SurfaceRole::Flat\n"
            "}})) {{\n"
            "    guikit::Pagination(ui, currentPage, {}, {{\n"
            "        .siblingCount = {},\n"
            "        .showFirstLast = {},\n"
            "        .showPrevNext = {},\n"
            "        .showPageInfo = {},\n"
            "        .interactiveEllipsis = {},\n"
            "        .disabled = {},\n"
            "{}"
            "        .variant = {}\n"
            "    }});\n"
            "}}",
            s_pg.totalPages,
            s_pg.siblingCount,
            s_pg.showFirstLast ? "true" : "false",
            s_pg.showPrevNext ? "true" : "false",
            s_pg.showPageInfo ? "true" : "false",
            s_pg.interactiveEllipsis ? "true" : "false",
            ctx.elemDisabled ? "true" : "false",
            sizeLineIndented,
            variantCode
        );
    }

    return keel::format(
        "guikit::Pagination(ui, currentPage, {}, {{\n"
        "    .siblingCount = {},\n"
        "    .showFirstLast = {},\n"
        "    .showPrevNext = {},\n"
        "    .showPageInfo = {},\n"
        "    .interactiveEllipsis = {},\n"
        "    .disabled = {},\n"
        "{}"
        "    .variant = {}\n"
        "}});",
        s_pg.totalPages,
        s_pg.siblingCount,
        s_pg.showFirstLast ? "true" : "false",
        s_pg.showPrevNext ? "true" : "false",
        s_pg.showPageInfo ? "true" : "false",
        s_pg.interactiveEllipsis ? "true" : "false",
        ctx.elemDisabled ? "true" : "false",
        sizeLineTop,
        variantCode
    );
}

} // namespace guikit::showroom
