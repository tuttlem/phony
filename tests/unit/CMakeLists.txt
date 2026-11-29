add_executable(phony-unit-tests timer_tests.cpp)
target_link_libraries(phony-unit-tests PRIVATE phony::phony)
add_test(NAME phony.unit COMMAND phony-unit-tests)

add_executable(phony-phase1-unit-tests phase1_tests.cpp)
target_link_libraries(phony-phase1-unit-tests PRIVATE phony::phony)
add_test(NAME phony.phase1.unit COMMAND phony-phase1-unit-tests)

add_executable(phony-ui-unit-tests ui_tests.cpp)
target_link_libraries(phony-ui-unit-tests PRIVATE phony::phony)
add_test(NAME phony.ui.unit COMMAND phony-ui-unit-tests)

if(PHONY_ENABLE_SANITIZERS)
    # LeakSanitizer cannot run under this project's sandboxed test harness.
    # AddressSanitizer and UndefinedBehaviorSanitizer remain enabled.
    set_tests_properties(phony.unit phony.phase1.unit phony.ui.unit PROPERTIES ENVIRONMENT "ASAN_OPTIONS=detect_leaks=0")
endif()
