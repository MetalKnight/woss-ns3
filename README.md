![WOSS — World Ocean Simulation System](doc/imgs/woss_readme_banner.png)

# WOSS ns-3 Integration Framework (woss-ns3)

***Author: Federico Guerra - `WOSS@guerra-tlc.com`***

***Version: 3.0.0***

woss-ns3 integrates WOSS and the Bellhop ray-tracing program into ns-3, providing a realistic
underwater acoustic channel inside ns-3 UAN simulations. The user only has to specify the location
(latitude, longitude, depth) and the simulated date/time of every node involved; WOSS drives Bellhop
with real ocean data — sound speed profiles from the World Ocean Atlas (TEOS-10), bathymetry from
GEBCO and sediments from DECK41 — and handles the environment and propagation automatically. It is
a C++17, multi-threaded integration supporting 2D, N×2D and full 3D propagation.

'woss-ns3' relies on the following libraries:
- WOSS
- Acoustic Toolbox
- NetCDF 4 with HDF5 or NetCDF legacy (optional)
- For 3D / N×2D Bellhop modes (WOSS >= 3.0.0): the `bellhop3d.exe` binary on `$PATH` (its name is forced by WOSS in those modes)

## Highlights

- ns-3 UAN integration: `WossPropModel` (extends `UanPropModelThorp`) and `WossChannel` (extends `UanChannel`).
- `WossHelper` composition root with 82 `Woss*` attributes.
- Bellhop 2D, N×2D and true 3D propagation with transmitter/receiver bearing fans.
- Waypoint mobility model and 6 position-allocator subclasses.
- `woss-aloha-example` (3D by default).
- Test suite `devices-woss` (2D/3D/N2D end-to-end regressions + geometry).
- Optional NetCDF4 + HDF5 support (NetCDF legacy also supported).

## Quick start

How to install 'woss-ns3' with *cmake* (go-forward):

- download and install the recommended Acoustic Toolbox library
- with optional NetCDF support, download and install the recommended HDF5, NetCDF libraries, with NetCDF4 format support
- download and install the latest WOSS library with optional NetCDF4 and HDF5 support
- clone this repository in the `<ns3-dir>/src` path and then run one of the following configure commands, *pay attention to the CXXFLAGS inline redefinition due to a unresolved NetCDF-C++4 API warning*

With NetCDF4 and HDF5 support:

```bash
CXXFLAGS="-Wno-unused-variable" ./ns3 configure --enable-examples --enable-tests -- -DNS3_WITH_WOSS_SOURCE=<woss_source_path> -DNS3_WITH_WOSS_LIBRARY=<woss_lib_path> -DNS3_WITH_NETCDF4_INSTALL=<netcdf4_and_hdf5_installed_path>
```

With no NetCDF support:

```bash
CXXFLAGS="-Wno-unused-variable" ./ns3 configure --enable-examples --enable-tests -- -DNS3_WITH_WOSS_SOURCE=/<woss_source_path> -DNS3_WITH_WOSS_LIBRARY=<woss_lib_path>
```

- finally run `./ns3 build`

## Legacy build with waf (obsolete)

How to install 'woss-ns3' with *waf* (**OBSOLETE**):

- download and install the recommended Acoustic Toolbox library
- with optional NetCDF support, download and install the recommended HDF5, NetCDF libraries, with NetCDF4 format support
- download and install the latest WOSS library with optional NetCDF4 and HDF5 support
- clone this repository in the `<ns3-dir>/src` path and then run one of the following configure commands, *pay attention to the CXXFLAGS inline redefinition due to a unresolved NetCDF-C++4 API warning*

With NetCDF4 and HDF5 support:

```bash
./waf configure --with-woss-source=<woss_source_path> --with-woss-library=<woss_lib_path> --with-netcdf4-install=<netcdf4_and_hdf5_installed_path> CXXFLAGS="-Wall -Werror -Wno-unused-variable"
```

With no NetCDF support:

```bash
./waf configure --with-woss-source=<woss_source_path> --with-woss-library=<woss_lib_path>
```

- finally run `./waf build`

For info on how to install all the required libraries with the suggested paths, please check https://woss.dei.unipd.it/ 's installation guidelines.

## Repository layout

| Path | Role |
|------|------|
| `model/` | channel and propagation models (`WossChannel`, `WossPropModel`, mobility model, position allocators) + WOSS wrappers (`definitions/`) |
| `helper/` | `WossHelper` — the composition root (82 `Woss*` attributes) |
| `examples/` | `woss-aloha-example` (3D by default) |
| `test/` | test suite `devices-woss` (2D/3D/N2D end-to-end + geometry) |
| `doc/` | module documentation (`woss.rst`), doxygen group (`woss.h`), images (`imgs/`) |
| `wscript` | obsolete waf build script |
| `CMakeLists.txt` | ns-3 module build definition |

## Documentation

- [doc/woss.rst](doc/woss.rst) — full module documentation (model description, 3D Bellhop support, helper attributes, multithreading, tracing, logging, caveats)
- [examples/woss-aloha-example.cc](examples/woss-aloha-example.cc) — example (3D by default; `BellhopModel` CLI param `0`=2D, `2`=N2D)
- WOSS website: https://woss.dei.unipd.it — dependencies, installation guidelines, latest source code

---

*Any issue should be reported via github Issue tracker or via e-mail to WOSS@guerra-tlc.com*.

woss-ns3 is released under the GNU General Public License v2.
