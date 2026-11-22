# Unit tests of TargetFilterUi: build and run `tst_targetfilterui` (or `ctest`).
add_executable(tst_targetfilterui tst_targetfilterui.cpp)
target_link_libraries(tst_targetfilterui PRIVATE TargetFilterUi Qt6::Widgets Qt6::Test)
add_test(NAME tst_targetfilterui COMMAND tst_targetfilterui)
# No display needed when run through ctest.
set_tests_properties(tst_targetfilterui PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
