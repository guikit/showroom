#include "showroom_screens.hpp"
#include "showroom_window.hpp"
#if defined(GUIKIT_SHOWROOM_USE_NATIVE) && GUIKIT_SHOWROOM_USE_NATIVE
#include "guikit/native.hpp"
#elif defined(GUIKIT_HAS_BACKEND_SDL3) && GUIKIT_HAS_BACKEND_SDL3
#include "guikit/sdl.hpp"
#endif

namespace guikit::showroom {
void RegisterShowroomEmbeddedAssets() noexcept;
} // namespace guikit::showroom

int main(int argc, char* argv[]) {
    guikit::showroom::RegisterShowroomEmbeddedAssets();

    bool customHeader = false;
    for (keel::i32 i = 1; i < argc; ++i) {
        if (argv[i] == nullptr) {
            continue;
        }
        const keel::StringRef arg(argv[i]);
        if (arg == "--custom-header") {
            customHeader = true;
        } else if (arg == "--system-header" || arg == "--no-custom-header") {
            customHeader = false;
        }
    }
    guikit::showroom::ShowroomWindow showroom(customHeader);

    showroom.RegisterExtension({
        .navLabel = "GIS",
        .title = "GIS Map — ENC Nautical & OSM Tile Engine",
        .icon = guikit::Icon::Search(),
        .isGpuScene = false,
        .renderInspector = &guikit::showroom::RenderOsmMapInspector,
        .renderStage = &guikit::showroom::RenderOsmMapStage,
        .generateCode = &guikit::showroom::GenerateOsmMapCode,
        .releaseBuffers = &guikit::showroom::ReleaseOsmMapDemoBuffers
    });

    showroom.RegisterExtension({
        .navLabel = "Signal View",
        .title = "Signal View — DSP Waveform & Spectrogram",
        .icon = guikit::Icon::Play(),
        .isGpuScene = true,
        .renderInspector = &guikit::showroom::RenderSignalInspector,
        .renderStage = &guikit::showroom::RenderSignalStage,
        .generateCode = &guikit::showroom::GenerateSignalCode,
        .releaseBuffers = &guikit::showroom::ReleaseSignalDemoBuffers
    });

    showroom.RegisterExtension({
        .navLabel = "Sonar Radar",
        .title = "Sonar Radar — DDS Polar Heatmap & Tracker",
        .icon = guikit::Icon::Search(),
        .isGpuScene = true,
        .renderInspector = &guikit::showroom::RenderSonarInspector,
        .renderStage = &guikit::showroom::RenderSonarStage,
        .generateCode = &guikit::showroom::GenerateSonarCode,
        .releaseBuffers = &guikit::showroom::ReleaseSonarDemoBuffers
    });

    showroom.RegisterExtension({
        .navLabel = "Waterfall",
        .title = "Waterfall — DOA Bearing-Timegram",
        .icon = guikit::Icon::Play(),
        .isGpuScene = true,
        .renderInspector = &guikit::showroom::RenderWaterfallInspector,
        .renderStage = &guikit::showroom::RenderWaterfallStage,
        .generateCode = &guikit::showroom::GenerateWaterfallCode,
        .releaseBuffers = &guikit::showroom::ReleaseWaterfallDemoBuffers
    });

    showroom.RegisterExtension({
        .navLabel = "Attitude PFD",
        .title = "Attitude PFD — Primary Flight Display",
        .icon = guikit::Icon::Play(),
        .isGpuScene = false,
        .renderInspector = &guikit::showroom::RenderAttitudeInspector,
        .renderStage = &guikit::showroom::RenderAttitudeStage,
        .generateCode = &guikit::showroom::GenerateAttitudeCode,
        .releaseBuffers = nullptr
    });

    showroom.RegisterExtension({
        .navLabel = "Car Cluster",
        .title = "Car Cluster — Digital Cockpit Instrument",
        .icon = guikit::Icon::Play(),
        .isGpuScene = false,
        .renderInspector = &guikit::showroom::RenderCarDashboardInspector,
        .renderStage = &guikit::showroom::RenderCarDashboardStage,
        .generateCode = &guikit::showroom::GenerateCarDashboardCode,
        .releaseBuffers = nullptr
    });

    showroom.RegisterExtension({
        .navLabel = "BPMN Modeler",
        .title = "BPMN 2.0 Modeler — Workflow Diagram Editor",
        .icon = guikit::Icon::Edit(),
        .isGpuScene = false,
        .renderInspector = &guikit::showroom::RenderBpmnInspector,
        .renderStage = &guikit::showroom::RenderBpmnStage,
        .generateCode = &guikit::showroom::GenerateBpmnCode,
        .releaseBuffers = nullptr
    });

    showroom.RegisterExtension({
        .navLabel = "Scientific Plot",
        .title = "Scientific Plot — 2D/3D/Polar Figures & Client LOD",
        .icon = guikit::Icon::LineChart(),
        .isGpuScene = false,
        .renderInspector = &guikit::showroom::RenderPlotInspector,
        .renderStage = &guikit::showroom::RenderPlotStage,
        .generateCode = &guikit::showroom::GeneratePlotCode,
        .releaseBuffers = &guikit::showroom::ReleasePlotDemoBuffers
    });

    showroom.RegisterExtension({
        .navLabel = "Data Inspector",
        .title = "Data Inspector — MAT / HDF5 / Signal / Image / DICOM",
        .icon = guikit::Icon::Table(),
        .isGpuScene = false,
        .renderInspector = &guikit::showroom::RenderDataInspectorInspector,
        .renderStage = &guikit::showroom::RenderDataInspectorStage,
        .generateCode = &guikit::showroom::GenerateDataInspectorCode,
        .releaseBuffers = &guikit::showroom::ReleaseDataInspectorDemoBuffers
    });

    return showroom.Run();
}
