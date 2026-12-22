# AGENTS.md

This file provides guidance to AI agents when working with code in this repository.

## Project Overview
- `woss-ns3` v3.0.0: ns-3 integration of WOSS/Bellhop, providing an underwater acoustic channel inside ns-3 UAN simulations.
- WOSS dependency: is the API source of truth - woss-ns3 consumes it and does NOT modify it.
- ns-3 root: `../../`; ns-3-wide conventions/build wrapper: see `../../AGENTS.md`.

## Build System
ns-3 wrapper commands (generic, from README.md / doc/woss.rst):
```bash
CXXFLAGS="-Wno-unused-variable" ./ns3 configure --enable-examples --enable-tests -- \
  -DNS3_WITH_WOSS_SOURCE=<woss_source_path> \
  -DNS3_WITH_WOSS_LIBRARY=<woss_lib_path> \
  -DNS3_WITH_NETCDF4_INSTALL=<netcdf4_and_hdf5_installed_path>
./ns3 build
```
- Module skipped if WOSS not found (`Skipping contrib/woss-ns3`); every source guarded by `#ifdef NS3_WOSS_SUPPORT`.
- Module defines: `NS3_WOSS_SUPPORT`, `WOSS_MULTITHREAD` (+ `WOSS_NETCDF_SUPPORT`/`WOSS_NETCDF4_SUPPORT` when NetCDF found).
- `build_lib(LIBNAME woss-ns3 ...)` -> `libns3-woss-ns3`; links `${libnetwork} ${libmobility} ${libuan} ${woss_libraries} ${netcdf_libraries}` (+ declared `${libenergy} ${libnetanim}` unused); NO `propagation` module dependency.
- Tests: `TEST_SOURCES test/woss-test.cc` -> `ns3woss-ns3-test` runner, suite `devices-woss`.
- Example: `examples/CMakeLists.txt` -> `woss-aloha-example`.

## Architecture
- `WossHelper` (`helper/woss-helper.{h,cc}`, `ns3::Object`): composition root; owns `BellhopCreator`, `WossController`, `WossDbManager`, `WossManagerSimple<WossManagerResDb[MT]>`, custom-data prototypes; 82 attributes (`Woss*` names, defaults via `WH_*` macros); per-location methods keyed by `Ptr<MobilityModel>`; `Initialize(Ptr<WossPropModel>)` wires creator and starts controller.
- `WossPropModel` (`model/woss-prop-model.{h,cc}`): extends `UanPropModelThorp`; PDP contract `GetPdp`/`GetPdpVector`/`GetDelay`; converts `woss::TimeArr` -> `UanPdp`; manager API identical in 2D/3D so WossPropModel unchanged by 3D port.
- `WossChannel` (`model/woss-channel.{h,cc}`): extends `UanChannel`; `TxPacket` derives delay from first PDP tap below channel threshold; Thorp path-loss diagnostic only when debug logging enabled.
- Wrappers (`model/definitions/`): `WossLocation : woss::Location`, `WossTimeReference : woss::TimeReference`, `WossRandomGenerator : woss::RandomGenerator`.
- Mobility extensions: `WossWaypointMobilityModel : WaypointMobilityModel`; 6 `PositionAllocator` subclasses (`WossList/Grid/RandomRectangle/RandomBox/RandomDisc/UniformDiscPositionAllocator`).
- Geometry helpers (WGS84, `helper/woss-helper.cc`): `CreateVectorFromCoords`, `CreateVectorFromCoordZ`, `CreateCoordZFromVector`, `CreateCoordFromVector`.
- 3D features: `WossBellhopModel` (`0`=2D default, `1`=true 3D, `2`=N2D); 10 geometry attributes (theta-rx, beta-tx, box X/Y, Y-range/steps); TX X/Y offsets; circle-symmetric cave world map keyed at `txCoordZ` with all-bearings sentinel `-190.0`.

## Conventions (new code)
- ns-3 style guide: `doc/contributing/source/coding-style.rst`, `.clang-format`; no Unicode symbols/arrows in comments or Doxygen (use ASCII equivalents); judicious comments; NS_LOG_* logging conventions (`doc/manual/source/logging-asserts.rst`).
- Doxygen: `@` tags (`@param`, `@return`, `@brief`, `@see`, `@defgroup`, `@ingroup tests`); C-style `/** ... */`; `///<` for inline members.
- Legacy note: existing woss-ns3 headers use `\` tags (`\ingroup`, `\class`, `\brief`, `\param`, `\return`) - do not mass-convert; new code uses `@`.
- Attributes: named `Woss*`, description single lower-case sentence no trailing period, defaults via `WH_*` macros in `woss-helper.cc`.
- Error convention: `NS_LOG_ERROR` + return value (no exceptions); `NS_FATAL_ERROR` for unrecoverable state.
- Commit rules (ns-3): present tense imperative; module list (`woss-ns3: ...`); 72-char first line; `(fixes #issue)` after module list; avoid body unless needed.

## Testing
- Run: `./ns3 run test-runner -- --suite=devices-woss`.
- Suite cases: `WossTest` (2D regression), `Woss3DTest` (3D end-to-end), `WossN2DTest` (N2D end-to-end), `WossGridPositionAllocatorTest` (pure geometry).
- ns-3 framework: `TestCase`/`TestSuite`, `AddTestCase(new X, Duration::QUICK)`, `NS_TEST_ASSERT_MSG_*`.
- Custom-data path when DB path empty (cave world); work dirs `./woss-3d-test-output/...`, `./woss-n2d-test-output/...`.
- Example: `woss-aloha-example` (defaults to 3D; `BellhopModel` CLI param `0`=2D, `2`=N2D).

## Pitfalls / Invariants
- `Initialize(Ptr<WossPropModel>)` must be called before `DoInitialize`; `DoInitialize` fails fast with `NS_FATAL_ERROR` otherwise.
- 3D/N2D: WOSS forces `bellhop3d.exe`; `WossBellhopBinName` ignored; binary must be on `$PATH`.
- 3D required writer params: `WossBellhopMode "A"`, `WossBellhopBathyType "LL"`, `WossBathyWriteMethod "R"` (2D `"D"`), `WossBellhopAltimType "RL"` (2D `"LL"` in example) - leaving 2D defaults in 3D aborts.
- 3D geometry `-1.0` = automatic (`BoxX` 1.1 x tx-rx distance, `BoxY` y-range/2, `YRange` beam-spread driven); even step counts rounded up to odd.
- 3D per-location methods: both-or-neither (`SetXxx3D(value)` or `(value, tx, rx)`; single-sided `NS_LOG_ERROR` + `false`); `SetAngles` stores (F1 fix), `EraseAngles` ALL_LOCATIONS.
- Thorpe attenuation hardcoded `true`; `ResDbUsePressure` absent (vs WOSS harness).
- `WossSimTime`: 12 `|`-separated ints (start day|month|year|hour|minute|second|end ...); malformed rejected with failbit and no assignment.
- Sediment layers via trailing defaulted `woss::SedimentReqType` (`SEDIMENT_REQ_TYPE_BOTTOM` default / `_TOP`).
- `WossManagerSimple` no eviction; space sampling non-transitive.

## Key Files / Docs
- `README.md`, `doc/woss.rst` (full module documentation).
- `CMakeLists.txt`, `examples/CMakeLists.txt`, `wscript` (obsolete waf).
- `helper/woss-helper.{h,cc}`, `model/woss-prop-model.{h,cc}`, `model/woss-channel.{h,cc}`, `model/woss-position-allocator.{h,cc}`, `model/woss-waypoint-mobility-model.{h,cc}`, `model/definitions/*`.
- `test/woss-test.cc`, `examples/woss-aloha-example.{h,cc}`.
- Parent ns-3 conventions/build wrapper: `../../AGENTS.md`.
