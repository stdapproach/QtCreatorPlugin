# TargetFilterModel: the filtering logic and the filtering proxy model.
# QtCore only, no Qt Creator dependencies.
add_library(TargetFilterModel STATIC
  include/targetfiltermodel/targetfilter.h
  include/targetfiltermodel/targetfilterproxymodel.h
  src/targetfilter.cpp
  src/targetfilterproxymodel.cpp
)
target_include_directories(TargetFilterModel PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(TargetFilterModel PUBLIC Qt6::Core)
# The static library is linked into the plugin (a shared library).
set_target_properties(TargetFilterModel PROPERTIES POSITION_INDEPENDENT_CODE ON)

if(TARGET_FILTER_BUILD_TESTS)
  add_subdirectory(tests)
endif()
