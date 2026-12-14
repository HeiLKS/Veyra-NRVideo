// SPDX-License-Identifier: GPL-3.0-only
// Seeds the "PS5 Stream · Latence + Qualité" preset into a Veyra data
// directory (presets.v1) through the PresetLibrary API, makes it the default
// preset and exports it as an importable file. Leaves every other preset as is.
//   veyra_ps5_preset_seed <data-dir> [export-file]
#include "veyra/engine/PresetLibrary.h"

#include <cstdio>
#include <filesystem>

using namespace veyra::engine;

int wmain(int argc, wchar_t** argv) {
    if (argc < 2) { std::fputs("usage: veyra_ps5_preset_seed <data-dir> [export-file]\n", stderr); return 2; }
    const std::filesystem::path dir = argv[1];

    EnhancementSettings s;
    // PS5 Remote Play 1080p on a 1440p screen: one RTX Video SR pass, Streaming
    // family (cleans compression, Ampere+), straight to QHD. No double SR, no prescale.
    s.sr = true;
    s.srTarget = veyra::pipeline::SrTarget::Qhd;
    s.videoSrQuality = videoSrQualityFor(VideoSrFamily::Streaming, 2);
    s.srPrescale = veyra::pipeline::SrPrescale::Off;
    s.srOutput = veyra::pipeline::SrOutput::Target;
    s.dualSrEnabled = false;
    // Streaming SR already removes the stream's compression artefacts; NR off keeps
    // the pipeline short (lowest latency). Add an NR layer by hand if needed.
    s.nr = false;
    // NVIDIA VFG 2X (30 -> 60 with dedup 60->30), medium quality, 720p flow, NVIDIA optical flow.
    s.multiplier = 2;
    s.frameGenerationBackend = FrameGenerationBackend::Vfg;
    s.vfgQuality = 1;
    s.vfgFlowResolution = 720;
    s.opticalFlowBackend = OpticalFlowBackend::Nvidia;

    PresetEntry e;
    e.name = L"PS5 Stream · Latence + Qualité";
    e.note = L"SR Streaming → 2560×1440 · VFG 2X · flux 720p";
    e.kind = ChainMode::List;
    e.contents = presetContentMask(PresetContent::Chain) | presetContentMask(PresetContent::FrameGeneration);
    e.chain = toChain(s);
    e.globals = ChainGlobalSettings::capture(s);
    e.fg = {s.multiplier, s.frameGenerationBackend, s.vfgQuality};

    PresetLibrary lib(dir / L"presets.v1");
    lib.setIncludeBuiltins(false);
    if (!lib.load()) { std::fwprintf(stderr, L"load: %ls\n", lib.error().c_str()); return 3; }
    if (!lib.put(e, true)) { std::fwprintf(stderr, L"put: %ls\n", lib.error().c_str()); return 4; }
    size_t index = 0;
    for (; index < lib.entries().size(); ++index) if (lib.entries()[index].name == e.name) break;
    if (index == lib.entries().size() || !lib.setDefault(index) || !lib.save()) {
        std::fwprintf(stderr, L"save: %ls\n", lib.error().c_str()); return 5;
    }
    if (argc > 2 && !lib.exportEntry(index, argv[2])) { std::fwprintf(stderr, L"export: %ls\n", lib.error().c_str()); return 6; }
    std::printf("OK presets=%zu default=%zu\n", lib.entries().size(), index);
    return 0;
}
