add_executable(test_core test_core.cpp)
target_link_libraries(test_core PRIVATE fireworks_core Qt6::Test)
add_test(NAME core_rules COMMAND test_core)

add_executable(test_persistence test_persistence.cpp)
target_link_libraries(test_persistence PRIVATE fireworks_persistence Qt6::Test)
add_test(NAME progress_save COMMAND test_persistence)

add_executable(test_ui test_ui.cpp)
target_link_libraries(test_ui PRIVATE fireworks_ui Qt6::Test)
file(MAKE_DIRECTORY ${CMAKE_BINARY_DIR}/screenshots)
add_test(NAME ui_walkthrough COMMAND test_ui)
set_tests_properties(ui_walkthrough PROPERTIES
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen;FIREWORKS_SCREENSHOTS=${CMAKE_BINARY_DIR}/screenshots"
)
