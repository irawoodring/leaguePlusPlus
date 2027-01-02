# L.E.A.G.U.E (Laker Educationally Accessible Game Unraveling Engine)
# File: CMakeLists.txt
#
# The recipe for building this project.
#
# WHAT IS CMAKE?
# A compiler turns one .cc file into machine code. A project has many files,
# and needs libraries too. CMake reads this recipe, and works out all of the
# commands that are needed, on Windows, macOS or Linux.
#
# It takes two steps:
#   cmake --preset debug            read the recipe, and make a plan
#   cmake --build --preset debug    carry out the plan
#
# After changing a .cc file, you only need the second one. It is clever enough
# to compile only what has changed.

# Older versions do not understand everything that we use below.
cmake_minimum_required(VERSION 3.25)

# The project's name, and the languages in it. SDL, Box2D and Lua are in C.
project(LeaguePlusPlus LANGUAGES C CXX)
if(APPLE)
    enable_language(OBJC)  # SDL needs it on macOS
endif()

# C++ gets a new version every three years. We use the one from 2020, and turn
# off extensions, which only work with some compilers.
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Writes a file that helps editors to find mistakes while you type.
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# A SANITIZER adds extra checks to the program. It is slower, but if you use
# memory in a wrong way, it stops and shows you where. The debug preset turns
# this on.
option(ENGINE_SANITIZE "Find memory errors and undefined behaviour while running" OFF)

# Downloads the libraries. See that file.
include(cmake/Dependencies.cmake)

# An INTERFACE library contains no code. It is only a bundle of settings.
#
# Settings for our own code. The libraries are not compiled with these.
add_library(project_options INTERFACE)

# MSVC is Microsoft's compiler, whose options are written differently. Because
# Microsoft can't do anything the right way and always insists on taking
# perfectly good and working ideas and fucking them.  Usually because they are
# trying to monetize someone else's idea.  Then, after a few decades they give
# up on an idea and try to fuck something else.  Unfortunately, by then they are
# stuck in a maintenance deathloop and dependency nightmares.  But I digress...
# Back to MSVC; in both cases, we ask for plenty of WARNINGS. A warning is the 
# compiler saying "this is allowed, but are you sure?". Read them! They are
# usually right.
if(MSVC)
    target_compile_options(project_options INTERFACE /W4 /permissive- /bigobj)
else()
    target_compile_options(project_options INTERFACE -Wall -Wextra -Wpedantic -Wshadow)
    if(ENGINE_SANITIZE)
        target_compile_options(project_options INTERFACE
            -fsanitize=address,undefined -fno-omit-frame-pointer)
        target_link_options(project_options INTERFACE -fsanitize=address,undefined)
    endif()
endif()

# The engine itself is a LIBRARY: compiled code that other programs can use.
# When you add a new .cc file, *put it on this list*.
add_library(engine STATIC
    engine/platform/log.cc
    engine/platform/window.cc
    engine/services/renderer.cc
    engine/services/input.cc
    engine/services/audio.cc
    engine/services/assets.cc
    engine/world/world.cc
    engine/systems/physics.cc
    engine/systems/sprites.cc
    engine/core/engine.cc
    engine/core/inspector.cc
    engine/script/scripts.cc
    engine/script/bindings.cc
    engine/script/prefab.cc
    engine/script/script_scene.cc)

# Where to look for our headers. Every path starts from the project's own
# folder, so we can write "engine/math/vec2.h" anywhere.
target_include_directories(engine PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

# LINKING joins the pieces of compiled code together. PUBLIC means that games
# get to see this library too. That is needed for every library that our headers
# include. Lua is PRIVATE, so a game cannot use it by accident.
target_link_libraries(engine PUBLIC box2d SDL3::SDL3 PRIVATE sol2_headers PUBLIC project_options)

# An EXECUTABLE is a program that you can run. This is Pong.
add_executable(pong samples/pong/main.cc samples/pong/pong.cc)
target_link_libraries(pong PRIVATE engine)

# Tells the code where the game's files are, as the word GAME_FOLDER.
target_compile_definitions(pong PRIVATE
    GAME_FOLDER="${CMAKE_CURRENT_SOURCE_DIR}/samples/pong")

# And this is the platformer.
add_executable(platformer samples/platformer/main.cc)
target_link_libraries(platformer PRIVATE engine)
# Read Lua and images straight from the source folder, so saving a script
# changes the running game.
target_compile_definitions(platformer PRIVATE
    GAME_FOLDER="${CMAKE_CURRENT_SOURCE_DIR}/samples/platformer")

# The starter is an almost empty game in C++. To make a game of your own, copy
# its folder, copy these lines, and change "starter" to your game's name in all
# of them.
add_executable(starter samples/starter/main.cc)
target_link_libraries(starter PRIVATE engine)
target_compile_definitions(starter PRIVATE
    GAME_FOLDER="${CMAKE_CURRENT_SOURCE_DIR}/samples/starter")

# The same in Lua, for games that are mostly made of scripts.
add_executable(starter_lua samples/starter_lua/main.cc)
target_link_libraries(starter_lua PRIVATE engine)
target_compile_definitions(starter_lua PRIVATE
    GAME_FOLDER="${CMAKE_CURRENT_SOURCE_DIR}/samples/starter_lua")

# The six game loop samples from Week 1. Each draws one bouncing ball, and only
# the loop changes. They use SDL3 directly, without the engine.
foreach(loop_sample
        loop1_variable loop2_clamped loop3_fixed_one
        loop4_accumulator loop5_event_driven loop6_threads)
    add_executable(${loop_sample} samples/game_loops/${loop_sample}.cc)
    target_link_libraries(${loop_sample} PRIVATE SDL3::SDL3 project_options)
endforeach()

# Finally, the tests, which have a recipe of their own.
enable_testing()
add_subdirectory(tests)

# The assignments have tests too, which fail until you have done the work.
add_subdirectory(assignments)
