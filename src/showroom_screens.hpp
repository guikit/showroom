#pragma once

#include "showroom_context.hpp"

namespace guikit::showroom {

void RenderOsmMapInspector(guikit::Context& ui, ShowroomContext& ctx);
void RenderOsmMapStage(guikit::Context& ui, ShowroomContext& ctx);
keel::String GenerateOsmMapCode(const ShowroomContext& ctx);
void ReleaseOsmMapDemoBuffers() noexcept;

void RenderSignalInspector(guikit::Context& ui, ShowroomContext& ctx);
void RenderSignalStage(guikit::Context& ui, ShowroomContext& ctx);
keel::String GenerateSignalCode(const ShowroomContext& ctx);
void ReleaseSignalDemoBuffers() noexcept;

void RenderSonarInspector(guikit::Context& ui, ShowroomContext& ctx);
void RenderSonarStage(guikit::Context& ui, ShowroomContext& ctx);
keel::String GenerateSonarCode(const ShowroomContext& ctx);
void ReleaseSonarDemoBuffers() noexcept;

void RenderWaterfallInspector(guikit::Context& ui, ShowroomContext& ctx);
void RenderWaterfallStage(guikit::Context& ui, ShowroomContext& ctx);
keel::String GenerateWaterfallCode(const ShowroomContext& ctx);
void ReleaseWaterfallDemoBuffers() noexcept;

void RenderAttitudeInspector(guikit::Context& ui, ShowroomContext& ctx);
void RenderAttitudeStage(guikit::Context& ui, ShowroomContext& ctx);
keel::String GenerateAttitudeCode(const ShowroomContext& ctx);

void RenderCarDashboardInspector(guikit::Context& ui, ShowroomContext& ctx);
void RenderCarDashboardStage(guikit::Context& ui, ShowroomContext& ctx);
keel::String GenerateCarDashboardCode(const ShowroomContext& ctx);

void RenderBpmnInspector(guikit::Context& ui, ShowroomContext& ctx);
void RenderBpmnStage(guikit::Context& ui, ShowroomContext& ctx);
keel::String GenerateBpmnCode(const ShowroomContext& ctx);

void RenderPlotInspector(guikit::Context& ui, ShowroomContext& ctx);
void RenderPlotStage(guikit::Context& ui, ShowroomContext& ctx);
keel::String GeneratePlotCode(const ShowroomContext& ctx);
void ReleasePlotDemoBuffers() noexcept;

void RenderDataInspectorInspector(guikit::Context& ui, ShowroomContext& ctx);
void RenderDataInspectorStage(guikit::Context& ui, ShowroomContext& ctx);
keel::String GenerateDataInspectorCode(const ShowroomContext& ctx);
void ReleaseDataInspectorDemoBuffers() noexcept;

} // namespace guikit::showroom
