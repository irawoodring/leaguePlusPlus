# L.E.A.G.U.E (Laker Educationally Accessible Game Unraveling Engine)
# File: assignments/CMakeLists.txt
#
# Builds the tests for the assignments.
#
# These tests FAIL until you have done the assignment. That is their job. So we
# do not give them to CTest, which should only ever show real problems.

# One program for all of the assignments. It borrows main.cpp and check.hpp from
# the engine's own tests, and Pong's scenes from the sample.
add_executable(assignment_tests
    ${PROJECT_SOURCE_DIR}/tests/main.cpp
    tests/test_assignment1.cpp
    tests/test_assignment2.cpp
    tests/test_assignment3.cpp
    ${PROJECT_SOURCE_DIR}/samples/pong/pong.cpp)
target_link_libraries(assignment_tests PRIVATE engine)
target_include_directories(assignment_tests PRIVATE
    ${PROJECT_SOURCE_DIR}/tests
    ${PROJECT_SOURCE_DIR}/samples/pong)
target_compile_definitions(assignment_tests PRIVATE
    PLATFORMER_FOLDER="${PROJECT_SOURCE_DIR}/samples/platformer"
    PONG_FOLDER="${PROJECT_SOURCE_DIR}/samples/pong")

# A CUSTOM TARGET is a command with a name. It builds whatever it needs first.
# So this one line builds your code, and then tests it:
#
#     cmake --build --preset debug --target assignment1
foreach(number 1 2 3)
    add_custom_target(assignment${number}
        COMMAND assignment_tests assignment${number}
        USES_TERMINAL)
endforeach()
