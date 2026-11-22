# TargetFilter plugin: everything that is coupled with the Qt Creator API / infrastructure -
# plugin class and metadata, and the integration into the target selector popup.
# The filtering model (TargetFilterModel) and the widgets (TargetFilterUi) do not depend on it.

# Finds the Qt Creator development package (see cmake/LocateQtCreatorSdk.cmake).
include(${PROJECT_SOURCE_DIR}/cmake/LocateQtCreatorSdk.cmake)

add_qtc_plugin(TargetFilter
  PLUGIN_DEPENDS
    QtCreator::Core
    QtCreator::ProjectExplorer
  DEPENDS
    Qt::Widgets
    QtCreator::ExtensionSystem
    QtCreator::Utils
    TargetFilterModel
    TargetFilterUi
  SOURCES
    include/targetfilterplugin/deferredcall.h
    include/targetfilterplugin/selectorintegrator.h
    include/targetfilterplugin/targetfilterplugin.h
    src/selectorintegrator.cpp
    src/targetfilterplugin.cpp
)
target_include_directories(TargetFilter PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include)
