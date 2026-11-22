cmake_minimum_required(VERSION 3.20)

project(TargetFilter VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Required for Q_OBJECT / Q_PLUGIN_METADATA (moc).
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

option(TARGET_FILTER_BUILD_TESTS "Build the unit tests" ON)
# Switch off to build the Qt Creator independent modules (and their tests) without the SDK.
option(TARGET_FILTER_BUILD_PLUGIN "Build the Qt Creator plugin (needs the Qt Creator SDK)" ON)

find_package(Qt6 REQUIRED COMPONENTS Core Gui Widgets Test)

if(TARGET_FILTER_BUILD_TESTS)
  enable_testing()
endif()

# Qt Creator independent modules: the filtering model and the UI.
add_subdirectory(filter_model)
add_subdirectory(filter_ui)

if(TARGET_FILTER_BUILD_PLUGIN)
  add_subdirectory(plugin)
endif()
