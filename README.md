# QtCreatorPlugin

An open source playground for improving the open source [Qt Creator](https://www.qt.io/product/development-tools) IDE
with small, focused plugins.

**First step: a plugin that filters the targets in the Qt Creator target selector.**
In projects with dozens of targets, finding the right build/run target in the selector popup is slow.
The `TargetFilter` plugin adds a filter bar to that popup and lists the best matching targets first.

![The filter in action: typing into the filter bar of the target selector popup](filterTarget/docs/filterTargetInAction.gif)

## Contents

| Folder | What is it about |
|---|---|
| `filterTarget` | The **TargetFilter** plugin: line edit, on/off toggle, clear button; ranked matching with bold highlighting; unit tests. **Self-contained**: copy that folder anywhere and it builds and runs on its own. Details: [filterTarget/README.md](filterTarget/README.md). |
| `filterTarget/_demo_project_many_targets` | Not a plugin: a CMake project with 37 targets for manual testing, with a list of expected results. |

## What the filter does

Every target is shown **once**, in the best group it belongs to (case-insensitive):

1. the name **starts with** the filter text,
2. the name **contains** the filter text (the earlier the position, the higher),
3. the name shares **at least one character** with the filter,
4. otherwise the target is hidden.

Inside a group the original order is kept. Matched characters are shown in bold.
The funnel button switches the filter on/off, the `x` button clears the text.

| No filter | Filter `alpha` | Filter `beta` |
|---|---|---|
| ![](filterTarget/docs/screenshots/01-no-filter.png) | ![](filterTarget/docs/screenshots/02-filter-alpha.png) | ![](filterTarget/docs/screenshots/03-filter-beta.png) |

Names that start with the filter come first, then names that contain it; the remaining targets that only share some
characters follow (matched characters are bold). Screenshots: Qt Creator 21.0.0-rc1, `_demo_project_many_targets`.

## Requirements

* Qt Creator 14 or newer.
* The Qt Creator **plugin development package** of exactly the same version as the Qt Creator you run
  (Qt Maintenance Tool -> Qt Creator X.Y.Z -> *Plugin Development*). Check that
  `<QtCreator>/lib/cmake/QtCreator/QtCreatorConfig.cmake` exists.
* A compiler and Qt kit matching your Qt Creator build:
  * Windows: *Desktop Qt 6.x MSVC2022 64-bit* (official builds are MSVC; MinGW kits fail to link).
  * Linux: the GCC kit of the same Qt 6.x.
  * macOS: the Clang kit of the same Qt 6.x.
* The Qt used for the plugin must **not be newer** than the Qt your Qt Creator runs on (Qt refuses to load
  plugins built with a newer minor Qt version). Example: Qt Creator 20.0.2 runs on Qt 6.11.2, so use a
  Qt 6.11.x kit. Qt Creator 21 SDKs additionally need the Qt module *Qt TaskTree* (Qt 6.12+).
* The SDK ships release libraries: build in **Release** or **RelWithDebInfo**.
* CMake 3.20+, a C++20 compiler.

## Build

`filterTarget` is an independent CMake project. Build it:

### Windows / Linux / macOS (command line)

```sh
cmake -S filterTarget -B build/target_filter \
      -DCMAKE_BUILD_TYPE=RelWithDebInfo \
      -DCMAKE_PREFIX_PATH=<path to Qt 6.x of your kit> \
      -DQTC_INSTALL_DIR=<Qt Creator install dir with the plugin development package>
cmake --build build/target_filter --config RelWithDebInfo
```

`QTC_INSTALL_DIR` examples:

| OS | Example |
|---|---|
| Windows | `C:/Qt/Tools/QtCreator` |
| Linux | `~/Qt/Tools/QtCreator` |
| macOS | `~/Qt/Qt Creator.app/Contents/Resources` |

Instead of `QTC_INSTALL_DIR` you can pass `-DQtCreator_DIR=<...>/lib/cmake/QtCreator`.
On Windows run the commands in a *x64 Native Tools Command Prompt for VS 2022* (or use the Qt Creator way below).

The plugin library is created in `build/target_filter/lib/qtcreator/plugins/`
(`TargetFilter.dll` on Windows, `libTargetFilter.so` on Linux, `libTargetFilter.dylib` on macOS).

### Qt Creator way

Open `filterTarget/CMakeLists.txt` in Qt Creator, select the kit described above, add
`QTC_INSTALL_DIR=<...>` to the CMake configuration if the SDK is not found automatically, set the build type to
*RelWithDebInfo*, and build.

### Build hints and common errors

* **`MinGW kit detected. Official Qt Creator builds for Windows are built with MSVC ...`** - the project was opened with a
  MinGW kit. A MinGW-built plugin cannot be linked against the official (MSVC) Qt Creator. In *Projects* enable the kit
  **Desktop Qt 6.x MSVC2022 64bit** and disable the MinGW one (if it is missing, install *MSVC 2022 64-bit* for your Qt
  version with the Qt Maintenance Tool, plus Visual Studio 2022 Build Tools). Delete the build folder of the failed
  MinGW configuration. Use `-DQTC_ALLOW_MINGW=ON` only if your Qt Creator itself was built with MinGW.
* **Debug build does not link** - the SDK ships release libraries; set the build type to *RelWithDebInfo* or *Release*.
* **`Qt Creator development package was not found`** - install *Qt Creator X.Y.Z > Plugin Development* with the Qt
  Maintenance Tool, check that `<QtCreator>/lib/cmake/QtCreator/QtCreatorConfig.cmake` exists and pass
  `QTC_INSTALL_DIR=<QtCreator dir>` (in Qt Creator: *Projects > Build > CMake > Initial Configuration*).
* **`... needs the Qt module Qt6::TaskTree`** - Qt Creator 21 SDKs need Qt 6.12+ with the *Qt TaskTree* module, or use a
  Qt Creator version whose SDK matches your Qt kit.
* **The plugin is not loaded** - look at *Help > About Plugins > Show Details* and the *General Messages* pane. Usual
  reasons: SDK version differs from the Qt Creator you run, or the plugin was built with a newer Qt than the one Qt Creator
  runs on (e.g. Qt Creator 21.0.0-rc1 runs on Qt 6.12.1, so a Qt 6.11.3 kit is fine).
* The plugin library is in `<build dir>/lib/qtcreator/plugins/` (for the Qt Creator default build folder:
  `build/Desktop_Qt_6_11_3_MSVC2022_64bit_RelWithDebInfo/lib/qtcreator/plugins/`).

## Run Qt Creator with the plugin

Start Qt Creator with the plugin folder added to the plugin search path. Use a separate settings folder, so your
normal Qt Creator profile stays untouched.

**Windows** (PowerShell or cmd):
```
"C:\Qt\Tools\QtCreator\bin\qtcreator.exe" ^
  -pluginpath "<repo>\build\target_filter\lib\qtcreator\plugins" ^
  -settingspath "%TEMP%\qtc-dev-targetfilter"
```
The runners `filterTarget/run_in_qtcreator.bat` (Windows), `filterTarget/run_in_qtcreator_linux.sh` and
`filterTarget/run_in_qtcreator_macos.command` do the same: set the path to Qt Creator and to the plugin folder at the top of the
file (or via `QTC_EXE` / `PLUGIN_DIR` environment variables); without `PLUGIN_DIR` they find the plugin in `filterTarget/build`.

**Linux**:
```sh
~/Qt/Tools/QtCreator/bin/qtcreator \
  -pluginpath "$PWD/build/target_filter/lib/qtcreator/plugins" \
  -settingspath /tmp/qtc-dev-targetfilter
```

**macOS**:
```sh
"$HOME/Qt/Qt Creator.app/Contents/MacOS/Qt Creator" \
  -pluginpath "$PWD/build/target_filter/lib/qtcreator/plugins" \
  -settingspath /tmp/qtc-dev-targetfilter
```
(For an official installer build the app may be at `/Applications/Qt Creator.app`.)

Check *Help > About Plugins* (macOS: *Qt Creator > About Plugins*): `TargetFilter` must be listed and checked.
If it is not, look at *Help > About Plugins > Show Details* and the *General Messages* pane - the usual reason is
a Qt Creator/SDK version mismatch or a Qt newer than the one of Qt Creator.

To install the plugin permanently, copy the library into the `lib/qtcreator/plugins` folder of your Qt Creator
installation (`Qt Creator.app/Contents/PlugIns/` on macOS) and restart.

## Test

### Unit tests (no Qt Creator needed)

The matching logic and the widgets do not depend on Qt Creator, so their tests build with plain Qt:

```sh
cmake -S filterTarget -B build/tests \
      -DTARGET_FILTER_BUILD_PLUGIN=OFF \
      -DCMAKE_PREFIX_PATH=<path to Qt 6.x>
cmake --build build/tests
ctest --test-dir build/tests --output-on-failure
```

### Manual test with `_demo_project_many_targets`

1. Start Qt Creator with the plugin as described above.
2. *File > Open File or Project...* and select `filterTarget/_demo_project_many_targets/CMakeLists.txt`.
3. In the *Configure Project* page select any kit (the project needs no Qt) and click *Configure Project*.
4. Wait until CMake finishes: the project has 37 executable targets.
5. Click the kit/run button in the bottom left corner of the window (above the *Run* and *Debug* buttons)
   to open the target selector popup. The filter bar `[funnel] [text] [x]` covers the built-in *Filter run targets* field of the popup.
6. Type `alp`: 31 targets stay, starting with `alpha`, `alpha_server`, `alpha_client`, `alpine_linux`, ...;
   `unit_tests`, `test_runner`, `worker_b`, `worker_c`, `ui_designer` and `xyz` disappear.
7. Try `tool`, `app`, `gam`, `zzz`, switch the funnel off, press `x`; click a filtered target - it must become the
   active run target (*Projects > Run Settings*).

The expected result for each filter is listed in [`filterTarget/_demo_project_many_targets/README.md`](filterTarget/_demo_project_many_targets/README.md).

## License

[MIT](LICENSE).
