# Unit tests of TargetFilterModel: build and run `tst_targetfiltermodel` (or `ctest`).
add_executable(tst_targetfiltermodel tst_targetfiltermodel.cpp)
target_link_libraries(tst_targetfiltermodel PRIVATE TargetFilterModel Qt6::Gui Qt6::Test)
add_test(NAME tst_targetfiltermodel COMMAND tst_targetfiltermodel)
