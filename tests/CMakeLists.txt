# L.E.A.G.U.E (Laker Educationally Accessible Game Unraveling Engine)
# File: tests/CMakeLists.txt
#
# Builds the test program, and tells CTest how to run it.
#
# CTest comes with CMake. It runs a list of programs, and checks that each of
# them returns 0. Use it like this:  ctest --preset debug

# If you write a new file full of tests, add its name to this list. The tests in
# it are then found automatically.
#
# One program that contains all of the tests. Pong's scenes are compiled in as
# well, so that the tests can play the game.
add_executable(engine_tests
    main.cc
    test_math.cc
    test_world.cc
    test_physics.cc
    test_engine.cc
    test_scripts.cc
    test_platformer.cc
    test_pong.cc
    temporary_folder.cc
    ${PROJECT_SOURCE_DIR}/samples/pong/pong.cc)

# The tests use the engine, just as a game does.
target_link_libraries(engine_tests PRIVATE engine)

# So that #include "pong.h" works.
target_include_directories(engine_tests PRIVATE ${PROJECT_SOURCE_DIR}/samples/pong)

# Tell the tests where to find the games' files.
target_compile_definitions(engine_tests PRIVATE
    PLATFORMER_FOLDER="${PROJECT_SOURCE_DIR}/samples/platformer"
    PONG_FOLDER="${PROJECT_SOURCE_DIR}/samples/pong"
    STARTER_LUA_FOLDER="${PROJECT_SOURCE_DIR}/samples/starter_lua"
    TEMPORARY_FOLDER="${CMAKE_BINARY_DIR}/temporary")

# A new group of tests needs its name in this list too. Then it shows up as a
# line of its own when you run CTest, and runs at the same time as the others.
#
# "foreach" repeats the lines below for each word in the list.
#
# One CTest entry for each suite, so they can run at the same time.
foreach(suite Math World Physics Engine Scripts Platformer Pong)
    add_test(NAME ${suite} COMMAND engine_tests ${suite})

    # Stop any test that takes longer than a minute.
    set_tests_properties(${suite} PROPERTIES TIMEOUT 60)
endforeach()

# These start the finished games, run them for 120 steps (two seconds of
# play) without a window, and stop. That catches problems in main(), which the
# other tests do not use.
#
# Run the real programs too, without a window.
add_test(NAME run_pong COMMAND pong --headless --frames 120)
add_test(NAME run_platformer COMMAND platformer --headless --frames 120)
add_test(NAME run_starter COMMAND starter --headless --frames 120)
add_test(NAME run_starter_lua COMMAND starter_lua --headless --frames 120)

# Even if these programs return 0, an error in their output is a failure.
set_tests_properties(run_pong run_platformer run_starter run_starter_lua PROPERTIES
    TIMEOUT 60 FAIL_REGULAR_EXPRESSION "\\[error\\]")
