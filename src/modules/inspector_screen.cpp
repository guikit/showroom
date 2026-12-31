#include "showroom_screens.hpp"

#include "guikit/inspector.hpp"
#include "keel/format.h"
#include "keel/math.h"

namespace guikit::showroom {

namespace {

using namespace guikit::inspector;

struct DataInspectorDemoState {
    bool initialized = false;
    keel::usize presetIdx = 0u;
    bool showTitleBar = true;
    bool usingDiskFile = false;
    keel::String diskFilePath{};

    InMemoryInspectSource memSource{};
    FileInspectSource fileSource{true};
    InspectorView stageView{};
    InspectorModal modalView{};

    static constexpr keel::StaticArray<keel::StringRef, 5> presetNames = {
        "1. Scientific Container (HDF5 / MAT Hierarchy)",
        "2. 3D Numeric Tensor (24x16x4 Wavefield + Heatmap)",
        "3. Stereo Audio Stream (48 kHz Waveform + STFT)",
        "4. Multi-Page Optical Image (3-Page RGB Interferogram)",
        "5. 3D Clinical CT DICOM Phantom (12 Axial Slices, HU + Tags)"
    };

    static constexpr keel::StaticArray<keel::StringRef, 5> presetUris = {
        "demo://experiment_042.h5",
        "demo://wavefield_3d",
        "demo://stereo_chirp.wav",
        "demo://interferogram.tiff",
        "demo://thorax_phantom.dcm"
    };
};

DataInspectorDemoState s_insp{};

void PopulateSyntheticShowcase(InMemoryInspectSource& src) {
    src.Clear();

    // -------------------------------------------------------------------------
    // 1. 3D Wavefield Tensor (24 x 16 x 4, writable)
    // -------------------------------------------------------------------------
    const keel::u64 cubeDims[3] = {24u, 16u, 4u};
    keel::Array<keel::f64> cubeVals{};
    cubeVals.resize(24u * 16u * 4u);
    for (keel::u32 p = 0u; p < 4u; ++p) {
        const keel::f64 phase = keel::as<keel::f64>(p) * 0.65;
        for (keel::u32 c = 0u; c < 16u; ++c) {
            for (keel::u32 r = 0u; r < 24u; ++r) {
                const keel::f64 nx = (keel::as<keel::f64>(c) - 7.5) / 4.2;
                const keel::f64 ny = (keel::as<keel::f64>(r) - 11.5) / 5.5;
                const keel::f64 rad = keel::sqrt(nx * nx + ny * ny);
                const keel::f64 val = keel::cos(rad * 2.8 - phase) * keel::exp(-0.22 * rad * rad) * 100.0;
                cubeVals[(keel::as<keel::usize>(p) * 16u + c) * 24u + r] = val;
            }
        }
    }
    InspectAttribute tensorAttrs[2]{};
    tensorAttrs[0].key = keel::String::from("Units");
    tensorAttrs[0].vrText = keel::String::from("string");
    tensorAttrs[0].valueText = keel::String::from("mV/m");
    tensorAttrs[1].key = keel::String::from("GridSpacingMm");
    tensorAttrs[1].vrText = keel::String::from("float64[3]");
    tensorAttrs[1].valueText = keel::String::from("[0.5, 0.5, 1.0]");
    src.PutTensorF64(
        "demo://wavefield_3d",
        {},
        "wavefield_3d",
        keel::ArrayRef<keel::u64>(cubeDims, 3u),
        cubeVals.as_ref(),
        true,
        keel::ArrayRef<InspectAttribute>(tensorAttrs, 2u)
    );

    // -------------------------------------------------------------------------
    // 2. Stereo Audio Signal (48 kHz, 1.5 s = 72,000 frames)
    // -------------------------------------------------------------------------
    constexpr keel::u64 kAudioFrames = 72000u;
    constexpr keel::f64 kAudioSr = 48000.0;
    keel::Array<keel::f32> planarAudio{};
    planarAudio.resize(2u * kAudioFrames);
    for (keel::u64 i = 0u; i < kAudioFrames; ++i) {
        const keel::f32 t = keel::as<keel::f32>(i) / 48000.0f;
        const keel::f32 env = 0.55f + 0.40f * keel::sin(keel::kTauF * 1.4f * t);
        const keel::f32 f0 = 320.0f + 2400.0f * (t / 1.5f);
        const keel::f32 chL = env * (0.55f * keel::sin(keel::kTauF * f0 * t) +
                                     0.28f * keel::sin(keel::kTauF * 2.0f * f0 * t));
        const keel::f32 chR = env * (0.50f * keel::cos(keel::kTauF * (440.0f + 1600.0f * keel::sin(2.1f * t)) * t) +
                                     0.22f * keel::sin(keel::kTauF * 3200.0f * t));
        planarAudio[keel::as<keel::usize>(i)] = keel::clamp(chL, -0.98f, 0.98f);
        planarAudio[keel::as<keel::usize>(kAudioFrames + i)] = keel::clamp(chR, -0.98f, 0.98f);
    }
    InspectAttribute wavAttrs[3]{};
    wavAttrs[0].key = keel::String::from("Container");
    wavAttrs[0].valueText = keel::String::from("RIFF WAVE (IEEE Float 32-bit)");
    wavAttrs[1].key = keel::String::from("SampleRate");
    wavAttrs[1].valueText = keel::String::from("48000 Hz");
    wavAttrs[2].key = keel::String::from("Device");
    wavAttrs[2].valueText = keel::String::from("Hydrophone Array Ch 1-2");
    src.PutSignalF32(
        "demo://stereo_chirp.wav",
        {},
        "stereo_chirp.wav",
        kAudioSr,
        2u,
        kAudioFrames,
        planarAudio.as_ref(),
        "WAV",
        keel::ArrayRef<InspectAttribute>(wavAttrs, 3u)
    );

    // -------------------------------------------------------------------------
    // 3. Multi-Page Optical RGB Image (3 pages x 192 x 192 x 3)
    // -------------------------------------------------------------------------
    constexpr keel::u32 kImgW = 192u;
    constexpr keel::u32 kImgH = 192u;
    constexpr keel::u32 kImgPages = 3u;
    keel::Array<keel::u8> imgBytes{};
    imgBytes.resize(kImgPages * kImgW * kImgH * 3u);
    for (keel::u32 pg = 0u; pg < kImgPages; ++pg) {
        for (keel::u32 y = 0u; y < kImgH; ++y) {
            for (keel::u32 x = 0u; x < kImgW; ++x) {
                const keel::f32 fx = (keel::as<keel::f32>(x) - 96.0f) / 96.0f;
                const keel::f32 fy = (keel::as<keel::f32>(y) - 96.0f) / 96.0f;
                const keel::f32 r2 = fx * fx + fy * fy;
                const keel::f32 k = 18.0f + keel::as<keel::f32>(pg) * 9.0f;
                const keel::f32 fringe = 0.5f + 0.5f * keel::cos(k * r2 + 3.0f * fx);
                const keel::f32 env = keel::exp(-1.45f * r2);
                const keel::usize base = ((keel::as<keel::usize>(pg) * kImgH + y) * kImgW + x) * 3u;
                imgBytes[base + 0u] = keel::as<keel::u8>(keel::clamp(fringe * env * 255.0f, 0.0f, 255.0f));
                imgBytes[base + 1u] = keel::as<keel::u8>(keel::clamp((0.35f + 0.65f * (1.0f - fringe)) * env * 240.0f, 0.0f, 255.0f));
                imgBytes[base + 2u] = keel::as<keel::u8>(keel::clamp((0.25f + 0.75f * fringe) * 255.0f * (1.0f - 0.5f * r2), 0.0f, 255.0f));
            }
        }
    }
    src.PutImageU8(
        "demo://interferogram.tiff",
        {},
        "interferogram.tiff",
        kImgW,
        kImgH,
        3u,
        kImgPages,
        imgBytes.as_ref(),
        "TIFF"
    );

    // -------------------------------------------------------------------------
    // 4. 3D Clinical CT DICOM Volume (12 slices x 128 x 128 calibrated in HU)
    // -------------------------------------------------------------------------
    constexpr keel::u32 kCtW = 128u;
    constexpr keel::u32 kCtH = 128u;
    constexpr keel::u32 kCtSlices = 12u;
    keel::Array<keel::f32> ctHu{};
    ctHu.resize(kCtSlices * kCtW * kCtH);
    for (keel::u32 s = 0u; s < kCtSlices; ++s) {
        const keel::f32 zNorm = (keel::as<keel::f32>(s) - 5.5f) / 6.0f;
        const keel::f32 bodyScale = 1.0f - 0.14f * zNorm * zNorm;
        for (keel::u32 y = 0u; y < kCtH; ++y) {
            for (keel::u32 x = 0u; x < kCtW; ++x) {
                const keel::f32 nx = (keel::as<keel::f32>(x) - 63.5f) / (52.0f * bodyScale);
                const keel::f32 ny = (keel::as<keel::f32>(y) - 63.5f) / (38.0f * bodyScale);
                keel::f32 hu = -1000.0f; // Surrounding air
                if (nx * nx + ny * ny <= 1.0f) {
                    hu = 42.0f; // Soft tissue / mediastinum (+42 HU)
                    // Left & right lung parenchyma (-680 HU)
                    const keel::f32 lx = (nx + 0.44f) / 0.36f;
                    const keel::f32 rx = (nx - 0.44f) / 0.36f;
                    const keel::f32 ly = (ny + 0.04f) / 0.58f;
                    if (lx * lx + ly * ly <= 1.0f || rx * rx + ly * ly <= 1.0f) {
                        hu = -680.0f + 75.0f * keel::sin(14.0f * nx) * keel::cos(14.0f * ny);
                    }
                    // Contrast aorta (+240 HU)
                    const keel::f32 ax = (nx + 0.06f) / 0.11f;
                    const keel::f32 ay = (ny - 0.10f) / 0.14f;
                    if (ax * ax + ay * ay <= 1.0f) {
                        hu = 240.0f;
                    }
                    // Vertebral spine cortical bone (+1120 HU)
                    const keel::f32 sx = nx / 0.16f;
                    const keel::f32 sy = (ny - 0.56f) / 0.18f;
                    if (sx * sx + sy * sy <= 1.0f) {
                        hu = (sx * sx + sy * sy > 0.45f) ? 1120.0f : 310.0f;
                    }
                }
                ctHu[(keel::as<keel::usize>(s) * kCtH + y) * kCtW + x] = hu;
            }
        }
    }

    InspectImageMeta dcmMeta{};
    dcmMeta.width = kCtW;
    dcmMeta.height = kCtH;
    dcmMeta.channels = 1u;
    dcmMeta.pageCount = kCtSlices;
    dcmMeta.bitsPerSample = 16u;
    dcmMeta.sampleFormat = guikit::ImageSampleFormat::Float32;
    dcmMeta.formatLabel = keel::String::from("DICOM");
    dcmMeta.colorSpaceLabel = keel::String::from("MONOCHROME2");
    dcmMeta.unitLabel = keel::String::from("HU");
    dcmMeta.isDicom = true;
    dcmMeta.modality = keel::String::from("CT");
    dcmMeta.patientName = keel::String::from("PHANTOM^THORAX");
    dcmMeta.patientId = keel::String::from("AGY-CT-2026");
    dcmMeta.studyDescription = keel::String::from("Contrast Thorax Helical CT");
    dcmMeta.seriesDescription = keel::String::from("Thorax 1.5mm Axial HU");
    dcmMeta.pixelSpacingRowMm = 0.72;
    dcmMeta.pixelSpacingColMm = 0.72;
    dcmMeta.sliceThicknessMm = 1.50;
    dcmMeta.hasRescale = true;
    dcmMeta.rescaleSlope = 1.0;
    dcmMeta.rescaleIntercept = -1024.0;
    dcmMeta.hasDefaultWindow = true;
    dcmMeta.defaultWindowWidth = 400.0f;
    dcmMeta.defaultWindowCenter = 40.0f;

    auto addPreset = [&](keel::StringRef lbl, keel::f32 ww, keel::f32 wc) {
        InspectWindowPreset p{};
        p.label = keel::String::from(lbl);
        p.windowWidth = ww;
        p.windowCenter = wc;
        dcmMeta.presets.push_back(keel::move(p));
    };
    addPreset("Soft Tissue", 400.0f, 40.0f);
    addPreset("Lung", 1500.0f, -600.0f);
    addPreset("Bone", 2000.0f, 400.0f);
    addPreset("Angio", 600.0f, 180.0f);

    InspectAttribute dcmTags[11]{};
    auto setTag = [&](keel::usize idx, keel::StringRef tag, keel::StringRef kw, keel::StringRef vr, keel::StringRef val) {
        dcmTags[idx].tagText = keel::String::from(tag);
        dcmTags[idx].key = keel::String::from(kw);
        dcmTags[idx].vrText = keel::String::from(vr);
        dcmTags[idx].valueText = keel::String::from(val);
    };
    setTag(0u,  "(0008,0060)", "Modality",                  "CS", "CT");
    setTag(1u,  "(0008,1030)", "StudyDescription",          "LO", "Contrast Thorax Helical CT");
    setTag(2u,  "(0008,103E)", "SeriesDescription",         "LO", "Thorax 1.5mm Axial HU");
    setTag(3u,  "(0010,0010)", "PatientName",               "PN", "PHANTOM^THORAX");
    setTag(4u,  "(0010,0020)", "PatientID",                 "LO", "AGY-CT-2026");
    setTag(5u,  "(0018,0050)", "SliceThickness",            "DS", "1.50");
    setTag(6u,  "(0028,0010)", "Rows",                      "US", "128");
    setTag(7u,  "(0028,0011)", "Columns",                   "US", "128");
    setTag(8u,  "(0028,0030)", "PixelSpacing",              "DS", "0.72\\0.72");
    setTag(9u,  "(0028,1050)", "WindowCenter",              "DS", "40");
    setTag(10u, "(0028,1051)", "WindowWidth",               "DS", "400");

    src.PutDicomVolumeF32(
        "demo://thorax_phantom.dcm",
        {},
        dcmMeta,
        ctHu.as_ref(),
        keel::ArrayRef<InspectAttribute>(dcmTags, 11u)
    );

    // -------------------------------------------------------------------------
    // 5. Hierarchical Scientific Container (HDF5 / MAT Root with nested items)
    // -------------------------------------------------------------------------
    const keel::StringRef h5Uri = "demo://experiment_042.h5";
    InspectStep stepWave[1]{};
    stepWave[0].name = keel::String::from("wavefield_3d");
    src.PutTensorF64(
        h5Uri,
        keel::ArrayRef<InspectStep>(stepWave, 1u),
        "wavefield_3d",
        keel::ArrayRef<keel::u64>(cubeDims, 3u),
        cubeVals.as_ref(),
        true,
        keel::ArrayRef<InspectAttribute>(tensorAttrs, 2u)
    );

    InspectStep stepAudio[1]{};
    stepAudio[0].name = keel::String::from("hydrophone_burst");
    src.PutSignalF32(
        h5Uri,
        keel::ArrayRef<InspectStep>(stepAudio, 1u),
        "hydrophone_burst",
        kAudioSr,
        2u,
        kAudioFrames,
        planarAudio.as_ref(),
        "HDF5 Signal",
        keel::ArrayRef<InspectAttribute>(wavAttrs, 3u)
    );

    InspectStep stepTable[1]{};
    stepTable[0].name = keel::String::from("calibration_log");
    InspectTableColumn tCols[4]{};
    tCols[0].name = keel::String::from("SensorID");
    tCols[0].typeLabel = keel::String::from("string");
    tCols[1].name = keel::String::from("GainDb");
    tCols[1].typeLabel = keel::String::from("float64");
    tCols[2].name = keel::String::from("TempC");
    tCols[2].typeLabel = keel::String::from("float64");
    tCols[3].name = keel::String::from("Status");
    tCols[3].typeLabel = keel::String::from("string");
    keel::Array<keel::String> tCells{};
    const char* rawRows[4][4] = {
        {"HYD-01", "+3.20", "21.4", "OK"},
        {"HYD-02", "+3.18", "21.6", "OK"},
        {"ACC-01", "-0.45", "24.1", "WARN"},
        {"OPT-01", "+0.00", "19.8", "OK"}
    };
    for (keel::usize r = 0u; r < 4u; ++r) {
        for (keel::usize c = 0u; c < 4u; ++c) {
            tCells.push_back(keel::String::from(rawRows[r][c]));
        }
    }
    src.PutTable(
        h5Uri,
        keel::ArrayRef<InspectStep>(stepTable, 1u),
        "calibration_log",
        keel::ArrayRef<InspectTableColumn>(tCols, 4u),
        4u,
        tCells.as_ref()
    );

    InspectChildItem rootItems[3]{};
    rootItems[0].name = keel::String::from("wavefield_3d");
    rootItems[0].step = stepWave[0].Clone();
    rootItems[0].kind = InspectNodeKind::Tensor;
    rootItems[0].dtype = InspectDType::Float64;
    rootItems[0].typeLabel = keel::String::from("float64");
    rootItems[0].dimsLabel = keel::String::from("24x16x4");
    rootItems[0].byteSize = 24ULL * 16ULL * 4ULL * 8ULL;
    rootItems[0].preview = keel::String::from("3D electromagnetic wavefield cube (editable)");

    rootItems[1].name = keel::String::from("hydrophone_burst");
    rootItems[1].step = stepAudio[0].Clone();
    rootItems[1].kind = InspectNodeKind::Signal;
    rootItems[1].dtype = InspectDType::Float32;
    rootItems[1].typeLabel = keel::String::from("signal (48 kHz)");
    rootItems[1].dimsLabel = keel::String::from("72000x2");
    rootItems[1].byteSize = 72000ULL * 2ULL * 4ULL;
    rootItems[1].preview = keel::String::from("Stereo 1.5s acoustic chirp + harmonics");

    rootItems[2].name = keel::String::from("calibration_log");
    rootItems[2].step = stepTable[0].Clone();
    rootItems[2].kind = InspectNodeKind::Table;
    rootItems[2].dtype = InspectDType::Table;
    rootItems[2].typeLabel = keel::String::from("table");
    rootItems[2].dimsLabel = keel::String::from("4x4");
    rootItems[2].byteSize = 512ULL;
    rootItems[2].preview = keel::String::from("SensorID, GainDb, TempC, Status");

    InspectAttribute rootAttrs[3]{};
    rootAttrs[0].key = keel::String::from("ExperimentID");
    rootAttrs[0].vrText = keel::String::from("string");
    rootAttrs[0].valueText = keel::String::from("EXP-2026-042");
    rootAttrs[1].key = keel::String::from("Facility");
    rootAttrs[1].vrText = keel::String::from("string");
    rootAttrs[1].valueText = keel::String::from("Acoustic & Tomography Lab");
    rootAttrs[2].key = keel::String::from("SchemaVersion");
    rootAttrs[2].vrText = keel::String::from("uint32");
    rootAttrs[2].valueText = keel::String::from("2");

    src.PutContainer(
        h5Uri,
        {},
        "experiment_042.h5",
        "HDF5",
        keel::ArrayRef<InspectChildItem>(rootItems, 3u),
        keel::ArrayRef<InspectAttribute>(rootAttrs, 3u)
    );
}

void EnsureDataInspectorInitialized() {
    if (s_insp.initialized) {
        return;
    }
    s_insp.initialized = true;
    PopulateSyntheticShowcase(s_insp.memSource);
    s_insp.stageView.OpenTarget(DataInspectorDemoState::presetUris[s_insp.presetIdx]);
}

IInspectSource& ActiveSource() noexcept {
    if (s_insp.usingDiskFile) {
        return s_insp.fileSource;
    }
    return s_insp.memSource;
}

} // namespace

void RenderDataInspectorInspector(guikit::Context& ui, ShowroomContext&) {
    EnsureDataInspectorInitialized();

    if (auto el = guikit::Element(ui, {
            .label = "Synthetic Dataset Preset",
            .description = "Zero-I/O InMemoryInspectSource showcase datasets"
        })) {
        if (guikit::Select(ui, s_insp.presetIdx, DataInspectorDemoState::presetNames, {
                .prefix = guikit::Icon::Table()
            }).changed) {
            s_insp.usingDiskFile = false;
            s_insp.stageView.OpenTarget(DataInspectorDemoState::presetUris[s_insp.presetIdx]);
        }
    }

    if (auto el = guikit::Element(ui, {
            .label = "Inspect Local File (keelcpp/*)",
            .description = "Open real .mat, .h5, .wav, .flac, .png, .tiff, .dcm, .csv, .xlsx"
        })) {
        if (guikit::Button(ui, "Open Disk File...", {
                .icon = guikit::Icon::Folder(),
                .width = guikit::SizeMode::Stretch,
                .style = guikit::ButtonStyle::Soft,
                .variant = guikit::UiVariant::Primary
            }).clicked) {
            guikit::FileDialogFilter filters[1] = {
                {.name = "Inspectable Data & Media", .pattern = "*.mat;*.h5;*.hdf5;*.nde;*.wav;*.flac;*.mp3;*.aiff;*.caf;*.png;*.jpg;*.jpeg;*.webp;*.tif;*.tiff;*.bmp;*.dcm;*.dicom;*.csv;*.tsv;*.xls;*.xlsx"}
            };
            guikit::FileDialogOptions dlg{};
            dlg.kind = guikit::FileDialogKind::OpenFile;
            dlg.title = "Inspect File with guikit::inspector";
            dlg.filters = keel::ArrayRef<guikit::FileDialogFilter>(filters, 1u);
            guikit::ShowFileDialogAsync(ui, dlg, [](guikit::FileDialogResult res) {
                if (res.accepted && !res.paths.empty()) {
                    s_insp.diskFilePath = res.paths[0].clone();
                    s_insp.usingDiskFile = true;
                    s_insp.stageView.OpenTarget(s_insp.diskFilePath.as_ref());
                }
            });
        }
    }

    if (auto el = guikit::Element(ui, {
            .label = "Show Inspector Title Bar",
            .description = "Format badge, title, dimensions & host actions header"
        })) {
        guikit::Switch(ui, s_insp.showTitleBar);
    }

    if (auto el = guikit::Element(ui, {
            .label = "Modal Overlay Preview",
            .description = "Launch InspectorModal (ModalRole::Window, 82% <-> 100%)"
        })) {
        if (guikit::Button(ui, "Open in InspectorModal", {
                .icon = guikit::Icon::Expand(),
                .width = guikit::SizeMode::Stretch
            }).clicked) {
            const keel::StringRef target = s_insp.usingDiskFile
                ? s_insp.diskFilePath.as_ref()
                : DataInspectorDemoState::presetUris[s_insp.presetIdx];
            s_insp.modalView.Open(target);
        }
    }
}

void RenderDataInspectorStage(guikit::Context& ui, ShowroomContext&) {
    EnsureDataInspectorInitialized();

    InspectorViewOptions opts{};
    opts.showTitleBar = s_insp.showTitleBar;
    opts.width = guikit::SizeMode::Stretch;
    opts.height = guikit::SizeMode::Stretch;

    s_insp.stageView.Render(ui, ActiveSource(), opts);
    s_insp.modalView.Render(ui, ActiveSource());
}

keel::String GenerateDataInspectorCode(const ShowroomContext&) {
    const keel::StringRef target = s_insp.usingDiskFile
        ? s_insp.diskFilePath.as_ref()
        : DataInspectorDemoState::presetUris[s_insp.presetIdx];

    if (s_insp.usingDiskFile) {
        return keel::format(
            "#include \"guikit/inspector.hpp\"\n\n"
            "// Async non-blocking keelcpp-backed file inspector (.mat/.h5/.wav/.png/.tiff/.dcm/.csv/.xlsx)\n"
            "guikit::inspector::FileInspectSource fileSource(/*asyncWorker=*/true);\n"
            "guikit::inspector::InspectorView inspector;\n"
            "inspector.OpenTarget(\"{}\");\n\n"
            "// Inside OnRender(guikit::Context& ui):\n"
            "inspector.Render(ui, fileSource, {{\n"
            "    .showTitleBar = {},\n"
            "    .width = guikit::SizeMode::Stretch,\n"
            "    .height = guikit::SizeMode::Stretch\n"
            "}});\n",
            target,
            s_insp.showTitleBar ? "true" : "false"
        );
    }

    return keel::format(
        "#include \"guikit/inspector.hpp\"\n\n"
        "// Zero-I/O in-memory or custom IInspectSource inspector\n"
        "guikit::inspector::InMemoryInspectSource memSource;\n"
        "guikit::inspector::InspectorView inspector;\n"
        "inspector.OpenTarget(\"{}\");\n\n"
        "// Inside OnRender(guikit::Context& ui):\n"
        "inspector.Render(ui, memSource, {{\n"
        "    .showTitleBar = {},\n"
        "    .width = guikit::SizeMode::Stretch,\n"
        "    .height = guikit::SizeMode::Stretch\n"
        "}});\n",
        target,
        s_insp.showTitleBar ? "true" : "false"
    );
}

void ReleaseDataInspectorDemoBuffers() noexcept {
    s_insp.stageView.Clear();
    s_insp.modalView.Close();
    s_insp.memSource.Clear();
    s_insp.fileSource.InvalidateAll();
    s_insp.initialized = false;
}

} // namespace guikit::showroom
