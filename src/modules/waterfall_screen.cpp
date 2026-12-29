#include "keel/math.h"
#include "showroom_screens.hpp"
#include "guikit/signal.hpp"

namespace guikit::showroom {

namespace {

struct WaterfallDemoState {
    bool initialized{false};
    bool liveStream{true};
    keel::i32 scenarioIndex{0};       // 0 = RF SDR Spectrum, 1 = LOFAR/DEMON Harmonics, 2 = Sonar Towed-Array DOA/BTR, 3 = RF MUSIC DOA
    keel::i32 modeIndex{0};           // 0 = SpectrumRtsa, 1 = DoaBtr
    keel::i32 layoutIndex{0};         // 0 = SplitTraceAndWaterfall, 1 = WaterfallOnly, 2 = TraceOnly
    Colormap colormap{Colormap::Turbo};

    keel::u32 numBins{512};
    keel::u32 historyRows{240};
    keel::f32 historyDurationSec{30.0f};
    keel::f32 minX{0.0f};
    keel::f32 maxX{24000.0f};
    keel::f32 topTraceRatio{0.30f};
    keel::f32 updateRateHz{30.0f};

    keel::f32 dbFloor{-108.0f};
    keel::f32 dbCeil{-6.0f};
    keel::f32 gainDb{0.0f};
    keel::f32 thresholdGateDb{-58.0f};
    keel::f32 gateSuppression{0.38f};
    keel::f32 gamma{0.95f};
    keel::f32 averageAlpha{0.12f};
    keel::f32 peakDecayDbPerSec{1.4f};

    bool showLiveTrace{true};
    bool showPeakHold{true};
    bool showAverageTrace{true};
    bool showThresholdGate{true};
    bool showPeakMarkers{true};
    bool showTracks{true};
    bool showTrackGates{true};
    bool showHarmonicComb{false};
    bool showColorbar{true};
    bool showHudOverlay{true};
    bool showGrid{true};
    bool invertTimeAxis{false};

    keel::i32 selectedTrackId{1};
    keel::f32 harmonicFundamentalX{1450.0f};
    bool requestResetZoom{false};
    bool requestResetPeakHold{false};
    bool requestClearHistory{false};

    keel::u64 sliceSequence{1};
    keel::Array<keel::f32> currentSliceDb{};
    keel::Array<keel::f32> initialHistoryMatrix{};
    keel::Array<WaterfallTrack> tracks{};

    keel::f64 simTimeSec{0.0};
    keel::f64 sliceAccumSec{0.0};
    keel::u64 lastWallNs{0};

    WaterfallViewResponse lastResp{};
};

WaterfallDemoState s_wf{};

[[nodiscard]] inline keel::f32 FastHashNoise(keel::u32 x, keel::u32 y, keel::u32 seed) noexcept {
    keel::u32 n = x * 374761393u + y * 668265263u + seed * 1442695041u;
    n = (n ^ (n >> 13u)) * 1274126177u;
    n = n ^ (n >> 16u);
    return keel::as<keel::f32>(n & 0xFFFFu) / 65535.0f;
}

[[nodiscard]] inline keel::f32 GaussianLobe(keel::f32 x, keel::f32 center, keel::f32 sigma) noexcept {
    const keel::f32 d = (x - center) / keel::max(1e-4f, sigma);
    return keel::exp(-0.5f * d * d);
}

// Synthesizes a single slice (1 row of `numBins` dB values) and updates track positions at simulation time `tSec`
void SynthesizeSliceAtTime(
    const WaterfallDemoState& st,
    keel::f64 tSec,
    keel::u32 rowSeed,
    keel::f32* outSliceDb
) noexcept {
    const keel::u32 N = st.numBins;
    const keel::f32 spanX = st.maxX - st.minX;

    if (st.modeIndex == 0) {
        // =================================================================
        // MODE A: SPECTRUM RTSA (Frequency Hz vs Time)
        // =================================================================
        if (st.scenarioIndex == 1) {
            // Scenario 1: Hydroacoustic LOFAR / DEMON (Submarine Turbine Harmonics + Generator Tonal)
            const keel::f32 f0 = 1450.0f + 22.0f * keel::as<keel::f32>(keel::sin(tSec * 0.18));
            const keel::f32 genF = 7850.0f + 95.0f * keel::as<keel::f32>(keel::cos(tSec * 0.27));
            const keel::f32 cavBurst = keel::max(0.0f, keel::as<keel::f32>(keel::sin(tSec * 1.9) - 0.55f));

            for (keel::u32 i = 0; i < N; ++i) {
                const keel::f32 u = keel::as<keel::f32>(i) / keel::as<keel::f32>(N - 1);
                const keel::f32 f = st.minX + u * spanX;
                const keel::f32 n1 = FastHashNoise(i, rowSeed, 101u);
                const keel::f32 n2 = FastHashNoise(i + 17u, rowSeed * 3u, 211u);

                // Ambient sea-state 1/f acoustic background noise
                keel::f32 linPower = keel::pow(10.0f, (-94.0f - 10.0f * keel::sqrt(u) + (n1 + n2 - 1.0f) * 3.8f) / 10.0f);

                // Fundamental shaft/blade harmonic comb: f0, 2*f0, 3*f0, 4*f0, 5*f0, 6*f0
                const keel::f32 harmAmps[6] = {-18.0f, -24.0f, -31.0f, -38.0f, -45.0f, -52.0f};
                for (keel::i32 h = 1; h <= 6; ++h) {
                    const keel::f32 hf = f0 * keel::as<keel::f32>(h);
                    const keel::f32 lobe = GaussianLobe(f, hf, 26.0f + 4.0f * h);
                    if (lobe > 1e-4f) {
                        linPower += lobe * keel::pow(10.0f, harmAmps[h - 1] / 10.0f);
                    }
                }

                // Auxiliary diesel-electric tonal + sidebands
                linPower += GaussianLobe(f, genF, 34.0f) * keel::pow(10.0f, -22.0f / 10.0f);
                linPower += GaussianLobe(f, genF - 240.0f, 22.0f) * keel::pow(10.0f, -44.0f / 10.0f);
                linPower += GaussianLobe(f, genF + 240.0f, 22.0f) * keel::pow(10.0f, -44.0f / 10.0f);

                // Broadband cavitation modulation envelope
                if (cavBurst > 0.0f) {
                    const keel::f32 cav = cavBurst * GaussianLobe(f, 4600.0f, 1100.0f) * (0.6f + 0.8f * n1);
                    linPower += cav * keel::pow(10.0f, -42.0f / 10.0f);
                }

                outSliceDb[i] = 10.0f * keel::log10(keel::max(1e-13f, linPower));
            }
        } else {
            // Scenario 0: RF SDR Wideband RTSA (CW Pilot + QPSK Carrier + FHSS Hopper + LFM Radar Chirp)
            const keel::f32 pilotF = 3400.0f + 320.0f * keel::as<keel::f32>(keel::sin(tSec * 0.35));
            const keel::f32 qpskCenter = 8600.0f;
            const keel::f32 qpskBw = 2200.0f;

            // FHSS Hopper changes slot every 0.85 seconds
            const keel::u32 hopSlot = keel::as<keel::u32>(keel::floor(keel::max(0.0, tSec + 100.0) / 0.85));
            const keel::f32 hopFreq = 13200.0f + keel::as<keel::f32>((hopSlot * 2654435761u) % 5200u);

            // Swept LFM Chirp between 19.2 kHz and 22.4 kHz
            const keel::f32 chirpPhase = keel::as<keel::f32>(keel::fmod(keel::max(0.0, tSec + 100.0) * 0.65, 1.0));
            const keel::f32 chirpF = 19200.0f + chirpPhase * 3000.0f;

            for (keel::u32 i = 0; i < N; ++i) {
                const keel::f32 u = keel::as<keel::f32>(i) / keel::as<keel::f32>(N - 1);
                const keel::f32 f = st.minX + u * spanX;
                const keel::f32 n1 = FastHashNoise(i, rowSeed, 313u);
                const keel::f32 n2 = FastHashNoise(i + 29u, rowSeed * 5u, 719u);

                keel::f32 linPower = keel::pow(10.0f, (-98.0f + (n1 + n2 - 1.0f) * 3.5f) / 10.0f);

                // 1. Drifting CW Beacon + 2nd harmonic
                linPower += GaussianLobe(f, pilotF, 65.0f) * keel::pow(10.0f, -15.0f / 10.0f);
                linPower += GaussianLobe(f, pilotF * 2.0f, 75.0f) * keel::pow(10.0f, -46.0f / 10.0f);

                // 2. Wideband QPSK flat-top carrier with raised-cosine roll-off
                const keel::f32 dfQpsk = keel::abs(f - qpskCenter);
                if (dfQpsk < qpskBw * 0.75f) {
                    const keel::f32 edge = keel::clamp((qpskBw * 0.65f - dfQpsk) / (qpskBw * 0.25f), 0.0f, 1.0f);
                    const keel::f32 ripple = 0.75f + 0.5f * n1;
                    linPower += edge * ripple * keel::pow(10.0f, -31.0f / 10.0f);
                }

                // 3. FHSS Frequency Hopper burst
                linPower += GaussianLobe(f, hopFreq, 115.0f) * keel::pow(10.0f, -18.0f / 10.0f);

                // 4. Swept LFM Chirp
                linPower += GaussianLobe(f, chirpF, 130.0f) * keel::pow(10.0f, -24.0f / 10.0f);

                outSliceDb[i] = 10.0f * keel::log10(keel::max(1e-13f, linPower));
            }
        }
    } else {
        // =================================================================
        // MODE B: DOA / BTR TRACKER (Azimuth Bearing -180..+180 deg vs Time)
        // =================================================================
        // Target 1: ALPHA-SUB drifting slowly across port quarter
        const keel::f32 brg1 = -62.0f + 18.0f * keel::as<keel::f32>(keel::sin(tSec * 0.075));
        // Target 2: BRAVO-SURFACE crossing target (crosses Target 3 / center boresight)
        const keel::f32 brg2 = -8.0f + 36.0f * keel::as<keel::f32>(keel::cos(tSec * 0.095));
        // Target 3: CHARLIE-ESCORT on starboard beam with periodic fade
        const keel::f32 brg3 = 78.0f + 9.0f * keel::as<keel::f32>(keel::sin(tSec * 0.14));
        const keel::f32 fade3 = 0.55f + 0.45f * keel::as<keel::f32>(keel::cos(tSec * 0.45));
        // Target 4: FAST-TORPEDO / AGILE THREAT high bearing rate
        const keel::f32 brg4 = 128.0f - 42.0f * keel::as<keel::f32>(keel::sin(tSec * 0.22));

        const bool isMusic = (st.scenarioIndex == 3);
        const keel::f32 beamWidth = isMusic ? 1.8f : 4.2f;
        const keel::f32 sidelobeLevel = isMusic ? 0.015f : 0.085f;

        for (keel::u32 i = 0; i < N; ++i) {
            const keel::f32 u = keel::as<keel::f32>(i) / keel::as<keel::f32>(N - 1);
            const keel::f32 deg = st.minX + u * spanX;
            const keel::f32 n1 = FastHashNoise(i, rowSeed, 509u);
            const keel::f32 n2 = FastHashNoise(i + 41u, rowSeed * 7u, 883u);

            // Isotropic ambient noise + slight baffle degradation near +/-180 deg
            const keel::f32 endfireLoss = 3.5f * keel::pow(keel::abs(deg) / 180.0f, 2.0f);
            keel::f32 linPower = keel::pow(10.0f, (-92.0f + endfireLoss + (n1 + n2 - 1.0f) * 3.0f) / 10.0f);

            auto addArrayResponse = [&](keel::f32 targetBrg, keel::f32 peakDb, keel::f32 widthDeg) {
                const keel::f32 d = deg - targetBrg;
                const keel::f32 mainLobe = GaussianLobe(deg, targetBrg, widthDeg);
                const keel::f32 side1 = sidelobeLevel * GaussianLobe(keel::abs(d), widthDeg * 2.8f, widthDeg * 0.9f);
                const keel::f32 resp = mainLobe + side1 * (0.6f + 0.4f * n1);
                if (resp > 1e-5f) {
                    linPower += resp * keel::pow(10.0f, peakDb / 10.0f);
                }
            };

            addArrayResponse(brg1, -19.0f, beamWidth);
            addArrayResponse(brg2, -15.0f, beamWidth * 1.05f);
            addArrayResponse(brg3, -34.0f + 10.0f * fade3, beamWidth * 1.15f);
            addArrayResponse(brg4, -12.0f, beamWidth * 0.90f);

            outSliceDb[i] = 10.0f * keel::log10(keel::max(1e-13f, linPower));
        }
    }
}

void RebuildTracksAtTime(WaterfallDemoState& st, keel::f64 nowSec) {
    st.tracks.clear();
    constexpr keel::i32 kHistoryPts = 32;
    const keel::f32 histDur = st.historyDurationSec;

    if (st.modeIndex == 1) {
        // 4 DOA / BTR Target Tracks
        auto buildDoaTrack = [&](keel::i32 id, const char* callsign, WaterfallTrackStatus status, keel::f32 levelDb, keel::f32 snrDb, keel::f32 gateW, auto brgFn) {
            WaterfallTrack trk{};
            trk.id = id;
            trk.callsign = callsign;
            trk.status = status;
            trk.levelDb = levelDb;
            trk.snrDb = snrDb;
            trk.gateWidth = gateW;
            trk.currentX = brgFn(nowSec);
            trk.driftRatePerSec = (brgFn(nowSec) - brgFn(nowSec - 0.5)) / 0.5f;
            trk.history.reserve(kHistoryPts);
            for (keel::i32 k = 0; k < kHistoryPts; ++k) {
                const keel::f32 age = (keel::as<keel::f32>(k) / keel::as<keel::f32>(kHistoryPts - 1)) * histDur;
                trk.history.push_back(WaterfallTrackPoint{
                    .timeAgoSec = age,
                    .xValue = brgFn(nowSec - keel::as<keel::f64>(age)),
                    .snrDb = snrDb
                });
            }
            st.tracks.push_back(keel::move(trk));
        };

        buildDoaTrack(1, "TRK-01 ALPHA", WaterfallTrackStatus::Tracking, -19.0f, 22.5f, 9.0f, [](keel::f64 t) {
            return -62.0f + 18.0f * keel::as<keel::f32>(keel::sin(t * 0.075));
        });
        buildDoaTrack(2, "TRK-02 BRAVO", WaterfallTrackStatus::Tracking, -15.0f, 26.0f, 10.0f, [](keel::f64 t) {
            return -8.0f + 36.0f * keel::as<keel::f32>(keel::cos(t * 0.095));
        });
        buildDoaTrack(3, "TRK-03 CHARLIE", WaterfallTrackStatus::Coasting, -29.0f, 12.0f, 11.0f, [](keel::f64 t) {
            return 78.0f + 9.0f * keel::as<keel::f32>(keel::sin(t * 0.14));
        });
        buildDoaTrack(4, "TRK-04 TORPEDO", WaterfallTrackStatus::Alarm, -12.0f, 31.0f, 8.5f, [](keel::f64 t) {
            return 128.0f - 42.0f * keel::as<keel::f32>(keel::sin(t * 0.22));
        });
    } else if (st.scenarioIndex == 1) {
        // LOFAR / DEMON tracked shaft fundamental & generator tonal
        auto buildSpecTrack = [&](keel::i32 id, const char* callsign, WaterfallTrackStatus status, keel::f32 levelDb, keel::f32 gateW, auto freqFn) {
            WaterfallTrack trk{};
            trk.id = id;
            trk.callsign = callsign;
            trk.status = status;
            trk.levelDb = levelDb;
            trk.snrDb = levelDb - (-92.0f);
            trk.gateWidth = gateW;
            trk.currentX = freqFn(nowSec);
            trk.driftRatePerSec = (freqFn(nowSec) - freqFn(nowSec - 0.5)) / 0.5f;
            trk.history.reserve(kHistoryPts);
            for (keel::i32 k = 0; k < kHistoryPts; ++k) {
                const keel::f32 age = (keel::as<keel::f32>(k) / keel::as<keel::f32>(kHistoryPts - 1)) * histDur;
                trk.history.push_back(WaterfallTrackPoint{
                    .timeAgoSec = age,
                    .xValue = freqFn(nowSec - keel::as<keel::f64>(age)),
                    .snrDb = trk.snrDb
                });
            }
            st.tracks.push_back(keel::move(trk));
        };

        buildSpecTrack(1, "SHAFT-F0", WaterfallTrackStatus::Tracking, -18.0f, 220.0f, [](keel::f64 t) {
            return 1450.0f + 22.0f * keel::as<keel::f32>(keel::sin(t * 0.18));
        });
        buildSpecTrack(2, "AUX-GEN", WaterfallTrackStatus::Tracking, -22.0f, 260.0f, [](keel::f64 t) {
            return 7850.0f + 95.0f * keel::as<keel::f32>(keel::cos(t * 0.27));
        });
    } else {
        // RF SDR tracked drifting pilot beacon
        WaterfallTrack trk{};
        trk.id = 1;
        trk.callsign = "CW-BEACON";
        trk.status = WaterfallTrackStatus::Tracking;
        trk.levelDb = -15.0f;
        trk.snrDb = 32.0f;
        trk.gateWidth = 420.0f;
        trk.currentX = 3400.0f + 320.0f * keel::as<keel::f32>(keel::sin(nowSec * 0.35));
        trk.driftRatePerSec = 320.0f * 0.35f * keel::as<keel::f32>(keel::cos(nowSec * 0.35));
        for (keel::i32 k = 0; k < kHistoryPts; ++k) {
            const keel::f32 age = (keel::as<keel::f32>(k) / keel::as<keel::f32>(kHistoryPts - 1)) * histDur;
            const keel::f64 t = nowSec - keel::as<keel::f64>(age);
            trk.history.push_back(WaterfallTrackPoint{
                .timeAgoSec = age,
                .xValue = 3400.0f + 320.0f * keel::as<keel::f32>(keel::sin(t * 0.35)),
                .snrDb = 32.0f
            });
        }
        st.tracks.push_back(keel::move(trk));
    }
}

void LoadWaterfallScenario(WaterfallDemoState& st, keel::i32 scenarioIdx) {
    st.scenarioIndex = keel::clamp(scenarioIdx, 0, 3);
    if (st.scenarioIndex == 0) {
        // RF SDR Wideband Spectrum RTSA
        st.modeIndex = 0;
        st.colormap = Colormap::Turbo;
        st.minX = 0.0f;
        st.maxX = 24000.0f;
        st.dbFloor = -108.0f;
        st.dbCeil = -6.0f;
        st.thresholdGateDb = -58.0f;
        st.showHarmonicComb = false;
        st.showTracks = true;
    } else if (st.scenarioIndex == 1) {
        // Hydroacoustic LOFAR / DEMON Harmonic Analyzer
        st.modeIndex = 0;
        st.colormap = Colormap::Inferno;
        st.minX = 0.0f;
        st.maxX = 12000.0f;
        st.dbFloor = -106.0f;
        st.dbCeil = -10.0f;
        st.thresholdGateDb = -60.0f;
        st.harmonicFundamentalX = 1450.0f;
        st.showHarmonicComb = true;
        st.showTracks = true;
    } else if (st.scenarioIndex == 2) {
        // Towed-Array Sonar DOA / BTR Tracker
        st.modeIndex = 1;
        st.colormap = Colormap::Blue;
        st.minX = -180.0f;
        st.maxX = +180.0f;
        st.dbFloor = -102.0f;
        st.dbCeil = -6.0f;
        st.thresholdGateDb = -54.0f;
        st.showHarmonicComb = false;
        st.showTracks = true;
    } else {
        // RF MUSIC Super-Resolution DOA Tracker
        st.modeIndex = 1;
        st.colormap = Colormap::Green;
        st.minX = -180.0f;
        st.maxX = +180.0f;
        st.dbFloor = -104.0f;
        st.dbCeil = -6.0f;
        st.thresholdGateDb = -52.0f;
        st.showHarmonicComb = false;
        st.showTracks = true;
    }

    st.simTimeSec = 60.0;
    st.sliceAccumSec = 0.0;
    st.currentSliceDb.resize(st.numBins);
    st.initialHistoryMatrix.resize(keel::as<keel::usize>(st.historyRows) * st.numBins);

    // Pre-populate all historyRows so the waterfall is 100% full immediately upon switching scenarios
    const keel::f64 rowDt = keel::as<keel::f64>(st.historyDurationSec) / keel::as<keel::f64>(keel::max(1u, st.historyRows - 1));
    for (keel::u32 age = 0; age < st.historyRows; ++age) {
        const keel::f64 tRow = st.simTimeSec - keel::as<keel::f64>(age) * rowDt;
        keel::f32* dstRow = st.initialHistoryMatrix.data() + keel::as<keel::usize>(age) * st.numBins;
        SynthesizeSliceAtTime(st, tRow, 1000u - age, dstRow);
    }
    keel::mem_copy(st.currentSliceDb.data(), st.initialHistoryMatrix.data(), st.numBins * sizeof(keel::f32));
    RebuildTracksAtTime(st, st.simTimeSec);

    st.requestClearHistory = true;
    st.requestResetZoom = true;
    st.sliceSequence++;
    st.lastWallNs = keel::monotonic_ns();
    st.initialized = true;
}

void StepWaterfallSimulation(WaterfallDemoState& st) {
    if (!st.initialized) {
        LoadWaterfallScenario(st, st.scenarioIndex);
        return;
    }

    const keel::u64 nowNs = keel::monotonic_ns();
    const keel::f64 dt = keel::clamp(keel::as<keel::f64>(nowNs - st.lastWallNs) * 1e-9, 0.0, 0.1);
    st.lastWallNs = nowNs;

    if (!st.liveStream) {
        return;
    }

    st.simTimeSec += dt;
    st.sliceAccumSec += dt;

    const keel::f64 slicePeriod = 1.0 / keel::clamp(keel::as<keel::f64>(st.updateRateHz), 5.0, 60.0);
    if (st.sliceAccumSec >= slicePeriod) {
        st.sliceAccumSec = keel::fmod(st.sliceAccumSec, slicePeriod);
        st.sliceSequence++;
        SynthesizeSliceAtTime(st, st.simTimeSec, keel::as<keel::u32>(st.sliceSequence), st.currentSliceDb.data());
        RebuildTracksAtTime(st, st.simTimeSec);
    }
}

} // namespace

void RenderWaterfallInspector(guikit::Context& ui, ShowroomContext& /*ctx*/) {
    if (!s_wf.initialized) {
        LoadWaterfallScenario(s_wf, s_wf.scenarioIndex);
    }

    if (auto el = guikit::Element(ui, {
        .label = "Live Signal Stream",
        .size = guikit::UiSize::Sm
    })) {
        guikit::Switch(ui, s_wf.liveStream, {.size = guikit::UiSize::Sm});
    }

    static constexpr keel::StaticArray<keel::StringRef, 4> kScenarios = {
        "RTSA: RF SDR Band (FHSS + QPSK)",
        "RTSA: Acoustic LOFAR / DEMON",
        "DOA/BTR: Towed-Array Sonar",
        "DOA/BTR: RF MUSIC Direction Finder"
    };
    keel::i32 scenIdx = s_wf.scenarioIndex;
    if (auto el = guikit::Element(ui, {
        .label = "Preset Scenario",
        .layout = guikit::ElementLayout::Top,
        .size = guikit::UiSize::Sm
    })) {
        if (guikit::Select(ui, scenIdx, kScenarios, {.size = guikit::UiSize::Sm}).changed) {
            LoadWaterfallScenario(s_wf, scenIdx);
        }
    }

    static constexpr keel::StaticArray<keel::StringRef, 3> kLayouts = {
        "Split",
        "Waterfall",
        "Trace"
    };
    if (auto el = guikit::Element(ui, {
        .label = "Viewport Layout",
        .layout = guikit::ElementLayout::Top,
        .size = guikit::UiSize::Sm
    })) {
        guikit::Segmented(ui, s_wf.layoutIndex, kLayouts, {.size = guikit::UiSize::Sm});
    }

    keel::i32 cmapIdx = keel::as<keel::i32>(s_wf.colormap);
    if (auto el = guikit::Element(ui, {
        .label = "GPU Colormap LUT",
        .layout = guikit::ElementLayout::Top,
        .size = guikit::UiSize::Sm
    })) {
        if (guikit::Select(ui, cmapIdx, guikit::GetAllColormapNames(), {.size = guikit::UiSize::Sm}).changed) {
            s_wf.colormap = keel::from_underlying<guikit::Colormap>(cmapIdx);
        }
    }

    guikit::Heading(ui, {.label = "GPU Ring-Buffer & Conditioning", .level = guikit::HeadingLevel::H6, .separator = guikit::HeadingSeparator::Bottom});

    if (auto el = guikit::Element(ui, {
        .label = "Digital Gain",
        .layout = guikit::ElementLayout::Top,
        .size = guikit::UiSize::Sm
    })) {
        guikit::Slider(ui, s_wf.gainDb, -20.0f, 20.0f, {
            .valueFormat = "{:+.1f} dB",
            .size = guikit::UiSize::Sm
        });
    }

    if (auto el = guikit::Element(ui, {
        .label = "Dynamic Range Floor",
        .layout = guikit::ElementLayout::Top,
        .size = guikit::UiSize::Sm
    })) {
        guikit::Slider(ui, s_wf.dbFloor, -130.0f, -45.0f, {
            .valueFormat = "{:.0f} dB",
            .size = guikit::UiSize::Sm
        });
    }

    if (auto el = guikit::Element(ui, {
        .label = "Dynamic Range Ceiling",
        .layout = guikit::ElementLayout::Top,
        .size = guikit::UiSize::Sm
    })) {
        guikit::Slider(ui, s_wf.dbCeil, -40.0f, 10.0f, {
            .valueFormat = "{:.0f} dB",
            .size = guikit::UiSize::Sm
        });
    }

    if (auto el = guikit::Element(ui, {
        .label = "Detection Gate",
        .layout = guikit::ElementLayout::Top,
        .size = guikit::UiSize::Sm
    })) {
        guikit::Slider(ui, s_wf.thresholdGateDb, s_wf.dbFloor + 5.0f, s_wf.dbCeil - 5.0f, {
            .valueFormat = "{:+.0f} dB",
            .size = guikit::UiSize::Sm
        });
    }

    if (auto el = guikit::Element(ui, {
        .label = "Noise Gate Suppression",
        .layout = guikit::ElementLayout::Top,
        .size = guikit::UiSize::Sm
    })) {
        guikit::Slider(ui, s_wf.gateSuppression, 0.0f, 1.0f, {
            .valueFormat = "{:.2f}",
            .size = guikit::UiSize::Sm
        });
    }

    if (auto el = guikit::Element(ui, {
        .label = "Contrast Gamma",
        .layout = guikit::ElementLayout::Top,
        .size = guikit::UiSize::Sm
    })) {
        guikit::Slider(ui, s_wf.gamma, 0.45f, 2.0f, {
            .valueFormat = "{:.2f}",
            .size = guikit::UiSize::Sm
        });
    }

    if (auto el = guikit::Element(ui, {
        .label = "Scroll Rate (Slices/sec)",
        .layout = guikit::ElementLayout::Top,
        .size = guikit::UiSize::Sm
    })) {
        guikit::Slider(ui, s_wf.updateRateHz, 5.0f, 60.0f, {
            .valueFormat = "{:.0f} Hz",
            .size = guikit::UiSize::Sm
        });
    }

    guikit::Heading(ui, {.label = "Traces & Tracking Overlays", .level = guikit::HeadingLevel::H6, .separator = guikit::HeadingSeparator::Bottom});

    if (auto el = guikit::Element(ui, {.label = "Live Instantaneous Trace", .size = guikit::UiSize::Sm})) {
        guikit::Switch(ui, s_wf.showLiveTrace, {.size = guikit::UiSize::Sm});
    }
    if (auto el = guikit::Element(ui, {.label = "Peak Hold Envelope", .size = guikit::UiSize::Sm})) {
        guikit::Switch(ui, s_wf.showPeakHold, {.size = guikit::UiSize::Sm});
    }
    if (auto el = guikit::Element(ui, {.label = "RMS Exponential Average", .size = guikit::UiSize::Sm})) {
        guikit::Switch(ui, s_wf.showAverageTrace, {.size = guikit::UiSize::Sm});
    }
    if (auto el = guikit::Element(ui, {.label = "Auto Peak / DOA Callouts", .size = guikit::UiSize::Sm})) {
        guikit::Switch(ui, s_wf.showPeakMarkers, {.size = guikit::UiSize::Sm});
    }
    if (auto el = guikit::Element(ui, {.label = "DOA / Emitter Target Tracks", .size = guikit::UiSize::Sm})) {
        guikit::Switch(ui, s_wf.showTracks, {.size = guikit::UiSize::Sm});
    }
    if (auto el = guikit::Element(ui, {.label = "Track Association Gates", .size = guikit::UiSize::Sm})) {
        guikit::Switch(ui, s_wf.showTrackGates, {.size = guikit::UiSize::Sm});
    }
    if (auto el = guikit::Element(ui, {.label = "Harmonic Comb (f0..6f0)", .size = guikit::UiSize::Sm})) {
        guikit::Switch(ui, s_wf.showHarmonicComb, {.size = guikit::UiSize::Sm});
    }
    if (auto el = guikit::Element(ui, {.label = "Invert Time Flow (Bottom-Up)", .size = guikit::UiSize::Sm})) {
        guikit::Switch(ui, s_wf.invertTimeAxis, {.size = guikit::UiSize::Sm});
    }

    if (auto btnRow = guikit::Row(ui, {.gap = 8.0f})) {
        if (guikit::Button(ui, {
            .text = "Clear Peak",
            .icon = guikit::Icon::Refresh(),
            .size = guikit::UiSize::Sm,
            .width = guikit::SizeMode::Stretch,
            .variant = guikit::UiVariant::Secondary
        })) {
            s_wf.requestResetPeakHold = true;
        }
        if (guikit::Button(ui, {
            .text = "Reset Zoom",
            .icon = guikit::Icon::Search(),
            .size = guikit::UiSize::Sm,
            .width = guikit::SizeMode::Stretch,
            .variant = guikit::UiVariant::Secondary
        })) {
            s_wf.requestResetZoom = true;
        }
    }
}

void RenderWaterfallStage(guikit::Context& ui, ShowroomContext& /*ctx*/) {
    StepWaterfallSimulation(s_wf);
    if (s_wf.liveStream) {
        ui.RequestRepaint(2);
    }

    // Main Autonomous Hardware-Accelerated WaterfallView Widget
    s_wf.lastResp = guikit::signal::WaterfallView(ui, s_wf.currentSliceDb, {
        .mode = keel::from_underlying<guikit::WaterfallMode>(s_wf.modeIndex),
        .viewLayout = keel::from_underlying<guikit::WaterfallLayout>(s_wf.layoutIndex),
        .colormap = s_wf.colormap,
        .numBins = s_wf.numBins,
        .historyRows = s_wf.historyRows,
        .historyDurationSec = s_wf.historyDurationSec,
        .minX = s_wf.minX,
        .maxX = s_wf.maxX,
        .topTraceHeightRatio = s_wf.topTraceRatio,
        .invertTimeAxis = s_wf.invertTimeAxis,
        .sliceSequence = s_wf.sliceSequence,
        .initialHistoryMatrix = s_wf.initialHistoryMatrix,
        .dbFloor = s_wf.dbFloor,
        .dbCeil = s_wf.dbCeil,
        .gainDb = s_wf.gainDb,
        .thresholdGateDb = s_wf.thresholdGateDb,
        .gateSuppression = s_wf.gateSuppression,
        .gamma = s_wf.gamma,
        .averageAlpha = s_wf.averageAlpha,
        .peakDecayDbPerSec = s_wf.peakDecayDbPerSec,
        .tracks = s_wf.tracks,
        .showLiveTrace = s_wf.showLiveTrace,
        .showPeakHold = s_wf.showPeakHold,
        .showAverageTrace = s_wf.showAverageTrace,
        .showThresholdGate = s_wf.showThresholdGate,
        .showPeakMarkers = s_wf.showPeakMarkers,
        .showTracks = s_wf.showTracks,
        .showTrackGates = s_wf.showTrackGates,
        .showHarmonicComb = s_wf.showHarmonicComb,
        .showColorbar = s_wf.showColorbar,
        .showHudOverlay = s_wf.showHudOverlay,
        .showGrid = s_wf.showGrid,
        .selectedTrackId = s_wf.selectedTrackId,
        .harmonicFundamentalX = s_wf.harmonicFundamentalX,
        .thresholdGateDbBinding = s_wf.thresholdGateDb,
        .requestResetZoom = s_wf.requestResetZoom,
        .requestResetPeakHold = s_wf.requestResetPeakHold,
        .requestClearHistory = s_wf.requestClearHistory,
        .height = guikit::SizeMode::Stretch
    });

    s_wf.requestResetZoom = false;
    s_wf.requestResetPeakHold = false;
    s_wf.requestClearHistory = false;
}

keel::String GenerateWaterfallCode(const ShowroomContext& /*ctx*/) {
    static constexpr keel::StaticArray<const char*, 2> kModeEnums = {
        "WaterfallMode::SpectrumRtsa",
        "WaterfallMode::DoaBtr"
    };
    static constexpr keel::StaticArray<const char*, 3> kLayoutEnums = {
        "WaterfallLayout::SplitTraceAndWaterfall",
        "WaterfallLayout::WaterfallOnly",
        "WaterfallLayout::TraceOnly"
    };
    const keel::StringRef cmapName = guikit::GetColormapName(s_wf.colormap);

    return keel::format(
        "// Hardware Ring-Buffer Waterfall (RTSA Spectrum Analyzer & DOA / BTR Target Tracker)\n"
        "// Uploads only 1 row (glTexSubImage2D) per new slice; 0% CPU scrolling via GLSL modulo ring-buffer\n"
        "auto resp = guikit::signal::WaterfallView(ui, latestSliceDb, {{\n"
        "    .mode               = guikit::{},\n"
        "    .viewLayout         = guikit::{},\n"
        "    .colormap           = guikit::Colormap::{},\n"
        "    .numBins            = {},\n"
        "    .historyRows        = {},\n"
        "    .historyDurationSec = {:.1f}f,\n"
        "    .minX               = {:.1f}f,\n"
        "    .maxX               = {:.1f}f,\n"
        "    .sliceSequence      = sliceSeqCounter,\n"
        "    .dbFloor            = {:.1f}f,\n"
        "    .dbCeil             = {:.1f}f,\n"
        "    .gainDb             = {:+.1f}f,\n"
        "    .thresholdGateDb    = {:.1f}f,\n"
        "    .gateSuppression    = {:.2f}f,\n"
        "    .gamma              = {:.2f}f,\n"
        "    .tracks             = activeTracks,\n"
        "    .showLiveTrace      = {},\n"
        "    .showPeakHold       = {},\n"
        "    .showAverageTrace   = {},\n"
        "    .showTracks         = {},\n"
        "    .showHarmonicComb   = {},\n"
        "    .selectedTrackId        = selectedTrackId,\n"
        "    .thresholdGateDbBinding = thresholdGateDb,\n"
        "    .height             = guikit::SizeMode::Stretch\n"
        "}});\n",
        kModeEnums[keel::as<keel::usize>(keel::clamp(s_wf.modeIndex, 0, 1))],
        kLayoutEnums[keel::as<keel::usize>(keel::clamp(s_wf.layoutIndex, 0, 2))],
        cmapName,
        s_wf.numBins,
        s_wf.historyRows,
        s_wf.historyDurationSec,
        s_wf.minX,
        s_wf.maxX,
        s_wf.dbFloor,
        s_wf.dbCeil,
        s_wf.gainDb,
        s_wf.thresholdGateDb,
        s_wf.gateSuppression,
        s_wf.gamma,
        s_wf.showLiveTrace ? "true" : "false",
        s_wf.showPeakHold ? "true" : "false",
        s_wf.showAverageTrace ? "true" : "false",
        s_wf.showTracks ? "true" : "false",
        s_wf.showHarmonicComb ? "true" : "false"
    );
}

void ReleaseWaterfallDemoBuffers() noexcept {
    s_wf.currentSliceDb = {};
    s_wf.initialHistoryMatrix = {};
    s_wf.tracks = {};
    s_wf.initialized = false;
}

} // namespace guikit::showroom
