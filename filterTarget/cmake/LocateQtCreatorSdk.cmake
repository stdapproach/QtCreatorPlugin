# Locates the Qt Creator development package (the folder that contains
# lib/cmake/QtCreator/QtCreatorConfig.cmake) and calls find_package(QtCreator ...).
#
# Search order:
#   1. -DQtCreator_DIR=<...>/lib/cmake/QtCreator
#   2. -DQTC_INSTALL_DIR=<Qt Creator install dir> or environment variable QTC_INSTALL_DIR
#   3. Typical Windows/Linux/macOS install locations.
#
# Usage: include(LocateQtCreatorSdk.cmake) before add_qtc_plugin().

set(QTC_INSTALL_DIR "$ENV{QTC_INSTALL_DIR}" CACHE PATH "Qt Creator install dir (with the plugin development package)")

set(_qtc_candidates
  "${QTC_INSTALL_DIR}"
  "C:/Qt/Tools/Qt Creator 21.0.0-rc1"
  "$ENV{HOME}/Qt/Tools/QtCreator"
  "/opt/Qt/Tools/QtCreator"
  "$ENV{HOME}/Applications/Qt/Qt Creator.app/Contents/Resources"
)

# Newer Qt Creator SDKs (21+) link against Qt6::TaskTree, a module which exists only in Qt 6.12+.
# Skip an SDK whose Qt requirements are not satisfied by the Qt of the current kit.
find_package(Qt6 QUIET COMPONENTS TaskTree)

set(_qtc_sdk_selected FALSE)
set(_qtc_sdk_skipped "")

if(NOT QtCreator_DIR)
  foreach(_dir IN LISTS _qtc_candidates)
    if(_dir AND EXISTS "${_dir}/lib/cmake/QtCreator/QtCreatorConfig.cmake")
      file(READ "${_dir}/lib/cmake/QtCreator/QtCreatorTargets.cmake" _targets)
      if(_targets MATCHES "Qt6::TaskTree" AND NOT Qt6TaskTree_FOUND)
        message(STATUS "Qt Creator SDK skipped (needs Qt6::TaskTree, kit Qt ${Qt6_VERSION} has none): ${_dir}")
        list(APPEND _qtc_sdk_skipped "${_dir}")
        continue()
      endif()
      message(STATUS "Qt Creator SDK found: ${_dir}")
      list(APPEND CMAKE_PREFIX_PATH "${_dir}")
      set(_qtc_sdk_selected TRUE)
      break()
    endif()
  endforeach()
  if(NOT _qtc_sdk_selected AND _qtc_sdk_skipped)
    message(FATAL_ERROR
      "The Qt Creator SDK exists but needs the Qt module Qt6::TaskTree, which the Qt of this kit "
      "(${Qt6_VERSION}) does not provide:\n  ${_qtc_sdk_skipped}\n"
      "Install the module with Qt Maintenance Tool (Qt ${Qt6_VERSION} / 6.12.x -> Additional Libraries -> "
      "Qt TaskTree), or use a Qt 6.12.x MSVC2022 64-bit kit.")
  endif()
endif()

find_package(QtCreator QUIET COMPONENTS Core)

if(NOT QtCreator_FOUND)
  message(FATAL_ERROR
    "Qt Creator development package was not found.\n"
    "Install it with Qt Maintenance Tool: 'Qt Creator X.Y.Z -> Plugin Development'\n"
    "(or use a Qt Creator SDK build), then check that this file exists:\n"
    "    <QtCreator dir>/lib/cmake/QtCreator/QtCreatorConfig.cmake\n"
    "and pass the directory to CMake, e.g.:\n"
    "    -DQTC_INSTALL_DIR=C:/Qt/Tools/QtCreator\n"
    "or -DQtCreator_DIR=C:/Qt/Tools/QtCreator/lib/cmake/QtCreator")
endif()

option(QTC_ALLOW_MINGW "Allow MinGW kit (only if your Qt Creator itself was built with MinGW)" OFF)

if(MINGW AND NOT QTC_ALLOW_MINGW)
  message(FATAL_ERROR
    "MinGW kit detected. Official Qt Creator builds for Windows are built with MSVC, so a "
    "MinGW-built plugin cannot be linked against them (C++ ABI mismatch: undefined reference to "
    "ExtensionSystem::IPlugin, Core::MessageManager, ...).\n"
    "Use the kit 'Desktop Qt 6.x MSVC2022 64-bit'. If your Qt Creator really was built with MinGW, "
    "pass -DQTC_ALLOW_MINGW=ON.")
endif()
