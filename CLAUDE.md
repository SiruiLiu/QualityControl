# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## Build

This is a Windows C++17 project using CMake + Ninja. Build output goes to `build/`.

```bash
# Configure (from repo root)
cmake -S . -B build -G Ninja

# Build
cmake --build build

# Output binary
build/ReadOutParameter.exe
```

Third-party libraries are vendored under `libs/` (opencv 4.1.2, spdlog, 7zip/bit7z, zlib, tcmalloc). No package manager — all deps are pre-built and checked in.

## Running

The executable accepts named CLI arguments:

```
ReadOutParameter.exe \
  -inPath <radar_file.bin|.zip|.bz2> \
  -HardWareJsonPath <RadarHardWareConfig_*.json> \
  -QcJsonPath <RadarQcConfig_*.json> \
  [-OutCanPath <output.can>] \
  [-OutRawPath <output.raw>] \
  [-TimelogPath <log.txt>]
```

Alternatively, `-settingPath <dir>` auto-discovers config files by prefix (`RadarHardWareConfig*`, `RadarQcConfig*`) in the same directory.

During development, the `#if 0 / #else` block in `main.cpp` hardcodes paths for local testing — flip the `#if 0` to `#if 1` to use CLI args.

## Architecture

The pipeline in `main.cpp → DataProcessing_Meteorology()` follows this sequence:

1. **Parse config** — `ReadOutParameter` reads two JSON configs:
   - `RadarHardWareConfig_*.json`: hardware parameters (scan type, polarization, write options)
   - `RadarQcConfig_*.json`: QC algorithm switches and thresholds

2. **Decompress** (`ReadWriteRadarData/FileCompress/`) — handles `.zip` / `.bz2` input files

3. **Read radar data** (`ReadWriteRadarData/ReadRadarData/`) — `ImplRadarAnalysisFunc()` dispatches by file type (`.bin`, etc.) and populates `RadarData` singleton

4. **Write raw output** (`ReadWriteRadarData/WriteRadarData/`) — `ImplWriteRawDataFunc()` writes `.raw` before QC if configured

5. **DPPS preprocessing** (`DataDPPS/RadarDPPS`) — digital pulse pair processing / SNR estimation; controlled by `QcJson["QCSwitch"]["isRadarDpps"]`

6. **QC pipeline** (`QCProcedure/QcProcedure/`) — `QcProcedure()` applies algorithms sequentially based on JSON switches

7. **Write CAN output** (`ReadWriteRadarData/WriteRadarData/`) — `ImplWriteCanDataFunc()` writes `.can` after QC

### Key data structures

- **`SVariableData`** (`ReadWriteRadarData/ReadWriteCommonModule/Config/CommonStruct.h`) — central 3D array container for all radar moments: `arrDbz`, `arrVel`, `arrWid`, `arrCc`, `arrZdr`, `arrDp`, `arrKdp`, `arrSnr`, `arrDbt`, plus V-channel variants. Indexed `[elevation][azimuth][range]`.

- **`RadarData`** (`ReadWriteRadarData/ReadWriteCommonModule/Src/RadarData.h`) — static singleton holding radar scan geometry (`_elList`, `_el_azList`, `_el_rangeList`, `_iEl`, `_iAz`, `_iRange`, `_timeStamp`) and the `SVariableData` payload.

- **`GlobalParam`** namespace (`GlobalVariable/RadarSingleton.h`) — global radar hardware parameters populated from HardWareJson: mode, polarization, resolution, noise/calibration lists, PRT values.

### QC algorithms (`QCAlgorithum/`)

Each algorithm lives in its own subdirectory with `Src/` (implementation) and `Config/` (parameter struct). Algorithms are enabled/disabled via switches in `RadarQcConfig_*.json["QCSwitch"]`. Key algorithms:

| Algorithm | Purpose |
|-----------|---------|
| `NoiseRemove` | Noise floor removal |
| `GroundClutterSuppression` / `BayesGrobRemove` | Ground clutter / AP clutter |
| `VelocityDealiasing` / `DoublePRTVelDealiasing` | Velocity unfolding |
| `PhidpAndKdp` | Phase processing |
| `ZdrQc` | Differential reflectivity QC |
| `CcQc` | Cross-correlation coefficient QC |
| `AttenuationCorrection` | Attenuation correction |
| `DiscretePointRemove` | Speckle/isolated point removal |
| `BurrRemove` / `BadThreeWayRemove` | Artifact removal |
| `SeaClutter` / `ShipFilter` | Sea/ship clutter |
| `RingEchoRemove` | Ring artifact removal |
| `SuperResolution` / `Resolution` | Resolution change |
| `RadarSmooth` / `StripeSmooth` | Smoothing |
| `FillHole` | Gap filling |
| `BeamCorrect` | Beam correction |
| `LightningArrester` | Lightning artifact removal |
| `IntensityCalibrate` | Reflectivity calibration |

### Logging

Uses spdlog with two sinks: `console` (stdout) and `logger` (file at `-TimelogPath`). Use macros `LOGINFO(...)` and `LOGERROR(...)` from `Tools/UtilSpdlog.h`.

### OpenMP

Parallelism via OpenMP (`#pragma omp parallel for`) on per-elevation or per-ray loops. Thread count can be set via `omp_set_num_threads()` or CPU affinity via `BindToCores()`.

### NaN sentinel

Invalid/missing data uses `NanValue` (defined in `ReadWriteRadarData/ReadWriteCommonModule/Config/CommonDefine.h`). Check with `== NanValue` rather than `isnan()`.
