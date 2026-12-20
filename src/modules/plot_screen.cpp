#include "guikit/plot.hpp"
#include "keel/math.h"
#include "showroom_screens.hpp"

namespace guikit::showroom {

namespace {

struct PlotDemoState {
    bool initialized = false;
    keel::usize modeIdx = 0u; // 0 = Immediate 2x2 Figure, 1 = Figures Explorer Album
    keel::usize cmapIdx = 0u;
    bool showGrid = true;
    bool showLegend = true;
    bool showColorbar = true;

    // Raw buffers owned by demo state (passed zero-copy to Immediate-Mode Figure)
    keel::Array<keel::f64> tBig{};
    keel::Array<keel::f64> yBig{};
    keel::Array<keel::f64> barX{};
    keel::Array<keel::f64> barY1{};
    keel::Array<keel::f64> barY2{};
    keel::Array<keel::f64> theta{};
    keel::Array<keel::f64> rhoMain{};
    keel::Array<keel::f64> rhoSide{};
    keel::Array<keel::f64> surfX{};
    keel::Array<keel::f64> surfY{};
    keel::Array<keel::f64> surfZ{};

    // Level 3 Album Host & Explorer
    guikit::plot::InMemoryFigureHost host{};
    guikit::plot::FiguresExplorer explorer{};

    void EnsureInit() {
        if (initialized) return;
        initialized = true;

        // 1. 1,000,000-point chirp signal (live client-side LOD decimation!)
        const keel::usize nBig = 100000u;
        tBig.resize(nBig, 0.0);
        yBig.resize(nBig, 0.0);
        for (keel::usize i = 0u; i < nBig; ++i) {
            const keel::f64 t = keel::as<keel::f64>(i) / keel::as<keel::f64>(nBig) * 10.0;
            tBig[i] = t;
            const keel::f64 env = 0.25 + 0.75 * keel::sin(t * 0.314159);
            yBig[i] = env * keel::sin(t * (2.0 + t * 3.5));
        }

        // 2. Grouped bar series
        for (keel::i32 i = 1; i <= 6; ++i) {
            barX.push_back(keel::as<keel::f64>(i));
            barY1.push_back(2.0 + keel::sin(keel::as<keel::f64>(i) * 0.9) * 1.4);
            barY2.push_back(1.5 + keel::cos(keel::as<keel::f64>(i) * 0.7) * 1.2);
        }

        // 3. Polar antenna beam pattern
        const keel::usize nPol = 240u;
        theta.resize(nPol, 0.0);
        rhoMain.resize(nPol, 0.0);
        rhoSide.resize(nPol, 0.0);
        for (keel::usize i = 0u; i < nPol; ++i) {
            const keel::f64 th = (keel::as<keel::f64>(i) / keel::as<keel::f64>(nPol - 1u)) * 6.28318530718;
            theta[i] = th;
            rhoMain[i] = keel::abs(keel::cos(2.0 * th)) * 0.85 + 0.15;
            rhoSide[i] = keel::abs(keel::sin(3.0 * th)) * 0.55 + 0.1;
        }

        // 4. 3D sinc(r) surface
        const keel::u32 gridN = 28u;
        surfX.resize(gridN, 0.0);
        surfY.resize(gridN, 0.0);
        surfZ.resize(keel::as<keel::usize>(gridN) * keel::as<keel::usize>(gridN), 0.0);
        for (keel::u32 i = 0u; i < gridN; ++i) {
            const keel::f64 v = -8.0 + (16.0 * keel::as<keel::f64>(i)) / keel::as<keel::f64>(gridN - 1u);
            surfX[i] = v;
            surfY[i] = v;
        }
        for (keel::u32 c = 0u; c < gridN; ++c) {
            for (keel::u32 r = 0u; r < gridN; ++r) {
                const keel::f64 dx = surfX[c];
                const keel::f64 dy = surfY[r];
                const keel::f64 dist = keel::sqrt(dx * dx + dy * dy) + 1e-6;
                surfZ[keel::as<keel::usize>(c) * gridN + r] = keel::sin(dist) / dist;
            }
        }

        // Populate InMemoryFigureHost for Level 3 Explorer demo
        host.ClearAll();
        auto& f1 = host.AddFigure("Chirp & Surface");
        f1.superTitle = keel::String::from("Telemetry Overview");
        auto& f1a = f1.AddSubplot(1, 2, 1, "Chirp (100k pts)");
        f1a.xGrid = true; f1a.yGrid = true; f1a.legendVisible = true;
        f1a.AddLine("Chirp", tBig.as_ref(), yBig.as_ref());
        auto& f1b = f1.AddSubplot(1, 2, 2, "Sinc Surface");
        f1b.colorbarVisible = true;
        f1b.AddSurface(surfX.as_ref(), surfY.as_ref(), surfZ.as_ref(), gridN, gridN);

        auto& f2 = host.AddFigure("Antenna Beam");
        auto& f2a = f2.AddAxes("Radiation Pattern");
        f2a.legendVisible = true;
        f2a.AddPolarLine("Main Lobe", theta.as_ref(), rhoMain.as_ref());
        f2a.AddPolarLine("Side Lobe", theta.as_ref(), rhoSide.as_ref());

        auto& f3 = host.AddFigure("Field Heatmap");
        auto& f3a = f3.AddAxes("2D Intensity");
        f3a.colorbarVisible = true;
        f3a.AddHeatmap(surfZ.as_ref(), gridN, gridN);

        explorer.OpenOverview();
    }

    void Release() noexcept {
        tBig = {};
        yBig = {};
        barX = {};
        barY1 = {};
        barY2 = {};
        theta = {};
        rhoMain = {};
        rhoSide = {};
        surfX = {};
        surfY = {};
        surfZ = {};
        host.ClearAll();
        explorer.Clear();
        initialized = false;
    }
};

PlotDemoState& GetState() noexcept {
    static PlotDemoState st;
    return st;
}

} // namespace

void RenderPlotInspector(guikit::Context& ui, ShowroomContext& /*ctx*/) {
    PlotDemoState& st = GetState();
    st.EnsureInit();

    static constexpr keel::StringRef kModes[2] = {
        "Immediate 2x2 Figure",
        "Figures Explorer Album"
    };
    guikit::Text(ui, "View Mode", {.role = guikit::TextRole::LabelSmall, .variant = guikit::UiVariant::Muted});
    keel::discard(guikit::Select(ui, st.modeIdx, keel::ArrayRef<keel::StringRef>(kModes, 2u), {
        .size = guikit::UiSize::Sm,
        .width = guikit::SizeMode::Stretch
    }));

    const auto cmaps = guikit::plot::ListBuiltinColormapNames();
    guikit::Text(ui, "Colormap", {.role = guikit::TextRole::LabelSmall, .variant = guikit::UiVariant::Muted});
    if (guikit::Select(ui, st.cmapIdx, cmaps, {
        .size = guikit::UiSize::Sm,
        .width = guikit::SizeMode::Stretch
    })) {
        if (st.cmapIdx < cmaps.size()) {
            st.host.SetFigureColormap(1, -1, cmaps[st.cmapIdx]);
            st.host.SetFigureColormap(3, -1, cmaps[st.cmapIdx]);
        }
    }

    guikit::Checkbox(ui, "Show Grid", st.showGrid);
    guikit::Checkbox(ui, "Show Legend", st.showLegend);
    guikit::Checkbox(ui, "Show Colorbar", st.showColorbar);
}

void RenderPlotStage(guikit::Context& ui, ShowroomContext& /*ctx*/) {
    PlotDemoState& st = GetState();
    st.EnsureInit();

    const auto cmaps = guikit::plot::ListBuiltinColormapNames();
    const keel::StringRef cmapName = (st.cmapIdx < cmaps.size()) ? cmaps[st.cmapIdx] : keel::StringRef("parula");

    if (st.modeIdx == 1u) {
        st.explorer.Render(ui, st.host, {
            .activeBadgeText = "active",
            .width = guikit::SizeMode::Stretch,
            .height = guikit::SizeMode::Stretch,
        });
        return;
    }

    if (auto fig = guikit::plot::Figure(ui, "showroom_plot_fig", {
        .superTitle = "guikit::plot — 2D / Statistical / Polar / 3D Surface",
        .showToolbar = true,
        .width = guikit::SizeMode::Stretch,
        .height = guikit::SizeMode::Stretch,
    })) {
        if (auto ax = fig.Subplot(2, 2, 1, {
            .title = "100k-Point Chirp (Client LOD)",
            .xLabel = "Time (s)",
            .yLabel = "Amplitude",
            .grid = st.showGrid,
            .legend = st.showLegend,
        })) {
            ax.Line("Chirp", st.tBig.as_ref(), st.yBig.as_ref());
        }
        if (auto ax = fig.Subplot(2, 2, 2, {
            .title = "Grouped Bar Chart",
            .xLabel = "Channel",
            .yLabel = "Gain",
            .grid = st.showGrid,
            .legend = st.showLegend,
        })) {
            ax.Bar("Series A", st.barX.as_ref(), st.barY1.as_ref());
            ax.Bar("Series B", st.barX.as_ref(), st.barY2.as_ref());
        }
        if (auto ax = fig.PolarSubplot(2, 2, 3, {
            .title = "Polar Beam Pattern",
            .grid = st.showGrid,
            .legend = st.showLegend,
        })) {
            ax.PolarLine("Main Lobe", st.theta.as_ref(), st.rhoMain.as_ref());
            ax.PolarLine("Side Lobe", st.theta.as_ref(), st.rhoSide.as_ref());
        }
        if (auto ax = fig.Subplot3D(2, 2, 4, {
            .title = "3D Sinc Surface (Drag to Orbit)",
            .xLabel = "X",
            .yLabel = "Y",
            .zLabel = "Z",
            .grid = st.showGrid,
            .colorbar = st.showColorbar,
            .colormapName = cmapName,
        })) {
            ax.Surface(st.surfX.as_ref(), st.surfY.as_ref(), st.surfZ.as_ref(), 28u, 28u);
        }
    }
}

keel::String GeneratePlotCode(const ShowroomContext& /*ctx*/) {
    return keel::String::from(
        "#include \"guikit/plot.hpp\"\n\n"
        "if (auto fig = guikit::plot::Figure(ui, \"telemetry\", {\n"
        "    .superTitle = \"Sensor Telemetry\",\n"
        "    .showToolbar = true,\n"
        "})) {\n"
        "    if (auto ax = fig.Subplot(2, 2, 1, {.title = \"Chirp\", .grid = true})) {\n"
        "        ax.Line(\"Signal\", t.as_ref(), y.as_ref());\n"
        "    }\n"
        "    if (auto ax = fig.Subplot3D(2, 2, 4, {.title = \"Surface\", .colorbar = true})) {\n"
        "        ax.Surface(x.as_ref(), y.as_ref(), z.as_ref(), 28u, 28u);\n"
        "    }\n"
        "}\n"
    );
}

void ReleasePlotDemoBuffers() noexcept {
    GetState().Release();
}

} // namespace guikit::showroom
