option(FIREWORKS_TEST_REPORTS "Write a separate QtTest log for each suite" OFF)

function(add_fireworks_test name target)
    if(FIREWORKS_TEST_REPORTS)
        file(MAKE_DIRECTORY "${CMAKE_BINARY_DIR}/test-reports")
        add_test(NAME ${name} COMMAND ${target}
            -o -,txt -o "${CMAKE_BINARY_DIR}/test-reports/${name}.txt,txt")
    else()
        add_test(NAME ${name} COMMAND ${target})
    endif()
endfunction()

add_executable(test_core test_core.cpp)
target_link_libraries(test_core PRIVATE fireworks_core Qt6::Test)
add_fireworks_test(core_rules test_core)

add_executable(test_persistence test_persistence.cpp)
target_link_libraries(test_persistence PRIVATE fireworks_persistence Qt6::Test)
add_fireworks_test(progress_save test_persistence)

add_executable(test_ui test_ui.cpp)
target_link_libraries(test_ui PRIVATE fireworks_ui Qt6::Test)
file(MAKE_DIRECTORY ${CMAKE_BINARY_DIR}/screenshots)
add_fireworks_test(ui_walkthrough test_ui)
set_tests_properties(ui_walkthrough PROPERTIES
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen;FIREWORKS_SCREENSHOTS=${CMAKE_BINARY_DIR}/screenshots"
)
