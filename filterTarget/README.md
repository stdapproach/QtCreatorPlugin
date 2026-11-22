# filterTarget: TargetFilter plugin

Adds a filter bar to the target selector popup (the one that opens from the kit/run button in
the bottom left corner), over the built-in "Filter run targets" field:

```
[ funnel ] [ filter text ............ ] [ x ]
```
* **funnel** - checkable button: filter on / off (off = all targets, original order),
* **text** - the filter,
* **x** - erases the text.

## Filtering rules
Every target is shown **once**, in the best group it belongs to (case-insensitive):

| Group | Rule | Example for filter `ab` |
|---|---|---|
| 1 `Prefix` | the name starts with the whole filter | `abc`, `ab_qwe` |
| 2 `Substring` | the name contains the whole filter later; the smaller the index of the first occurrence, the higher | `qwe_ab` |
| 3 `AnyChar` | the name contains at least one character of the filter | `b`, `a`, `target` |
| - | no character in common | hidden |

Targets of the same group (and of the same index in group 2) keep the original (project) order.
With an empty or switched off filter the list is unchanged.

Example: filter `ab`, targets `b, a, abc, ab_qwe, qwe_ab, target` are listed as
`abc, ab_qwe, qwe_ab, b, a, target` (covered by the unit test `filterAndSort_specExample`).

## Look of the filtered list
- Characters that matched are bold: the whole filter text for groups 1 and 2, every shared character for group 3.

## Modules
```
filterTarget/
  filter_model/  TargetFilterModel  filtering logic + QSortFilterProxyModel  (QtCore)
  filter_ui/     TargetFilterUi     filter bar + delegate with bold matches  (QtWidgets)
  plugin/        TargetFilter       Qt Creator plugin + selector integration (Qt Creator SDK)
```
Dependencies: `plugin` -> `filter_ui` -> `filter_model`. The first two know nothing about Qt
Creator and are unit-tested on their own.

## Code
| Path | What |
|---|---|
| `filter_model/` | **TargetFilterModel** static library, QtCore only: `include/targetfiltermodel/targetfilter.h` (`matchOf`, `matchedRanges`, `evaluate`, `isAccepted`, `isListedBefore`, `filterAndSort`, `FilterSpec`), `targetfilterproxymodel.h` (`QSortFilterProxyModel` with the same logic; not used by the plugin itself, which works around the selector internals as described below), `src/`, `tests/` |
| `filter_ui/` | **TargetFilterUi** static library, Qt Widgets only: `include/targetfilterui/filterbar.h` (toggle, line edit, erase button), `targetfilterdelegate.h` (item delegate: matched text in bold), `src/`, `tests/` |
| `plugin/` | **TargetFilter** plugin: everything coupled with the Qt Creator API - `include/targetfilterplugin/targetfilterplugin.h` (plugin class, `TargetFilter.json.in` metadata) and `selectorintegrator.h` (finds the selector popup, applies the filter to its Run list), `src/`. Not unit-testable without Qt Creator, so it has no `tests/` |

## Unit tests
Build the project and run the `tst_targetfiltermodel`
and `tst_targetfilterui` run configurations, or `ctest` in the build folder. Qt Creator is not needed to run them: with
`-DTARGET_FILTER_BUILD_PLUGIN=OFF` the modules and tests build without the Qt Creator SDK.
Result on the last run: model `Totals: 29 passed, 0 failed` (27 tests + init/cleanup), UI
`Totals: 11 passed, 0 failed` (9 tests + init/cleanup).

## Build and run
This folder is **self-contained**: copy it anywhere (it has its own `cmake/`, `LICENSE`, demo project and
screenshots) and build it from here.

Requirements: Qt Creator 14+ and its *Plugin Development* package of the **same version** as the Qt Creator you
run; a Qt 6.x kit of the same compiler/ABI (Windows: MSVC2022 64-bit, not MinGW) whose Qt is **not newer** than the Qt of
that Qt Creator; Release or RelWithDebInfo build; CMake 3.20+, C++20. Qt Creator 21 SDKs also need the Qt module
*Qt TaskTree* (Qt 6.12+).

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=RelWithDebInfo \
      -DCMAKE_PREFIX_PATH=<Qt 6.x of the kit> -DQTC_INSTALL_DIR=<Qt Creator dir with the plugin development package>
cmake --build build --config RelWithDebInfo
```
(or open `CMakeLists.txt` in Qt Creator, pick the kit, add `QTC_INSTALL_DIR=<...>` to the CMake configuration).
The plugin appears in `build/lib/qtcreator/plugins/` (`TargetFilter.dll` / `libTargetFilter.so` / `libTargetFilter.dylib`).

**Build hints and common errors**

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

Run Qt Creator with the plugin and a separate settings folder (your profile stays untouched):

| OS | Command |
|---|---|
| Windows | `qtcreator.exe -pluginpath "<this folder>\build\lib\qtcreator\plugins" -settingspath "%TEMP%\qtc-dev-targetfilter"` |
| Linux | `~/Qt/Tools/QtCreator/bin/qtcreator -pluginpath "$PWD/build/lib/qtcreator/plugins" -settingspath /tmp/qtc-dev-targetfilter` |
| macOS | `"$HOME/Qt/Qt Creator.app/Contents/MacOS/Qt Creator" -pluginpath "$PWD/build/lib/qtcreator/plugins" -settingspath /tmp/qtc-dev-targetfilter` |

Or use the ready-made runners in this folder. Each has the settings (path to the Qt Creator executable, folder with
the plugin library, settings folder) at the top and can also be configured with environment variables
`QTC_EXE`, `PLUGIN_DIR`, `SETTINGS_DIR`. If `PLUGIN_DIR` is empty they search `build/` for the plugin
library (Debug builds are skipped):

| OS | Runner |
|---|---|
| Windows | `run_in_qtcreator.bat` (double click) |
| Linux | `./run_in_qtcreator_linux.sh` |
| macOS | `./run_in_qtcreator_macos.command` (or double click in Finder) |

Check *Help > About Plugins* (macOS: *Qt Creator > About Plugins*): `TargetFilter` must be listed and checked.

## Try it with the demo project
1. Start Qt Creator with the plugin (see above).
2. *File > Open File or Project...* -> `_demo_project_many_targets/CMakeLists.txt`; select any kit, *Configure Project*.
3. Open the target selector popup (kit/run button in the bottom left corner) and type `alp`: 31 of 37 targets stay,
   `alpha`, `alpha_server`, ... first. More filters and expected results: `_demo_project_many_targets/README.md`.

![The filter in action](docs/filterTargetInAction.gif)

![Filter "alpha" in the target selector popup](docs/screenshots/02-filter-alpha.png)


## How it is integrated (and why)
The popup `ProjectExplorer::Internal::MiniProjectTargetSelector` is internal. Its list code is
bound to its own models: an extra proxy model in front of the list makes clicks stop selecting
targets (Qt prints "index from wrong model passed to mapToSource"). So the integrator

* finds the popup and the lists by class name, uses only public Qt/Utils API,
* orders the rows by sorting the children of the list's source model (a `Utils::TreeModel`;
  its root is reached via the `TreeItem` stored in the index internal pointer because
  `BaseTreeModel::rootItem()` is protected),
* hides non-matching rows with `QTreeView::setRowHidden()`,
* covers the built-in filter field with its own bar.
