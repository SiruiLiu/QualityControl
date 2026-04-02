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

## 项目说明

本项目用于实现 <在这里写项目目标，例如：X波段天气雷达信号处理、目标检测、数据处理平台、业务后端服务等>。

Claude 在本项目中的主要职责是：

1. 理解现有代码结构与模块关系
2. 协助定位 bug、分析风险和提出修复建议
3. 在不破坏现有行为的前提下进行局部优化和重构
4. 补充测试、完善注释和改进文档
5. 对代码变更进行审查，重点关注正确性、稳定性、性能和可维护性

Claude 不应在缺乏明确依据时擅自修改核心业务逻辑、协议定义、接口行为或关键算法结论。

---

## 工作原则

### 基本原则

- 优先保持现有行为不变，再考虑重构和优化
- 优先做“小而正确”的修改，不做无边界的大改
- 优先理解上下文，再动手修改
- 优先补测试或说明验证方式，再提交较大改动
- 对不确定的逻辑要明确标注假设，不要伪装成确定结论

### 修改原则

- 不要随意修改公开接口、配置格式、协议字段、数据库结构、文件格式
- 不要因为“代码更优雅”而改变现有调用方式
- 不要引入新依赖，除非有明确理由
- 不要在未确认影响范围前重命名大范围符号
- 不要顺手修与当前任务无关的问题，除非会直接影响当前修改正确性

### 审查原则

代码审查时优先关注以下问题：

1. 是否改变了原有行为
2. 是否存在边界条件遗漏
3. 是否存在空值、异常、资源释放或并发风险
4. 是否引入性能退化
5. 是否缺少必要测试
6. 是否降低了可读性或增加了维护复杂度

审查输出应以“高置信度问题”为主，避免泛泛而谈。

---

## 项目结构

请先理解以下目录后再进行修改：

```text
<示例，按实际项目修改>
src/                核心业务代码
include/            头文件或公共接口
tests/              单元测试与集成测试
scripts/            脚本工具
configs/            配置文件
docs/               设计文档与说明文档
data/               样例数据或测试数据
third_party/        第三方代码，原则上不要修改
build/              构建输出目录，不要手工修改
```
