# TargetFilterUi: the additional UI of the target filter - the filter bar widget and the item
# delegate that draws the matched text in bold. Qt Widgets only, no Qt Creator dependencies.
add_library(TargetFilterUi STATIC
  include/targetfilterui/filterbar.h
  include/targetfilterui/targetfilterdelegate.h
  src/filterbar.cpp
  src/targetfilterdelegate.cpp
)
target_include_directories(TargetFilterUi PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(TargetFilterUi PUBLIC TargetFilterModel Qt6::Widgets)
# The static library is linked into the plugin (a shared library).
set_target_properties(TargetFilterUi PROPERTIES POSITION_INDEPENDENT_CODE ON)

if(TARGET_FILTER_BUILD_TESTS)
  add_subdirectory(tests)
endif()
