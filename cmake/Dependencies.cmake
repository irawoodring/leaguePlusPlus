# L.E.A.G.U.E (Laker Educationally Accessible Game Unraveling Engine)
# File: cmake/Dependencies.cmake
#
# Fetches the libraries that we build on.
#
# Writing everything yourself is a fine way to learn, but it takes years. We use
# four libraries that are made and tested by experts:
# - SDL3:  talks to the operating system
# - Box2D: simulates physics
# - Lua:   runs scripts
# - sol2:  connects Lua to C++
#
# Every library is pinned to an exact version, so the whole class builds the
# same code. They are downloaded once, into the build folder.

# FetchContent is the part of CMake that downloads other projects.
include(FetchContent)
set(FETCHCONTENT_QUIET OFF)

# Settings for SDL. STATIC puts it right inside our programs, so there is no
# extra file to carry around. We also skip its own tests and examples.
#
# --- SDL3: window, input, 2D drawing, audio --------------------------------
set(SDL_SHARED OFF CACHE BOOL "" FORCE)
set(SDL_STATIC ON CACHE BOOL "" FORCE)
set(SDL_TEST_LIBRARY OFF CACHE BOOL "" FORCE)
set(SDL_TESTS OFF CACHE BOOL "" FORCE)
set(SDL_EXAMPLES OFF CACHE BOOL "" FORCE)

# Where to find it, and which version. "Shallow" means without its history,
# which makes the download much smaller. "System" hides warnings that are in the
# library's code, since we cannot fix those.
FetchContent_Declare(SDL3
    GIT_REPOSITORY https://github.com/libsdl-org/SDL.git
    GIT_TAG release-3.4.22 GIT_SHALLOW TRUE SYSTEM)

# --- Box2D: physics --------------------------------------------------------
set(BOX2D_SAMPLES OFF CACHE BOOL "" FORCE)
set(BOX2D_UNIT_TESTS OFF CACHE BOOL "" FORCE)
FetchContent_Declare(box2d
    GIT_REPOSITORY https://github.com/erincatto/box2d.git
    GIT_TAG v3.2.0 GIT_SHALLOW TRUE SYSTEM)

# --- Lua: scripting. Its repository has no CMake file, so we compile it. ----
FetchContent_Declare(lua
    GIT_REPOSITORY https://github.com/lua/lua.git
    GIT_TAG v5.4.9 GIT_SHALLOW TRUE SYSTEM)

# --- sol2: C++ bindings for Lua. Header only. SOURCE_SUBDIR names a folder --
# that does not exist, which means "download it, but do not run its CMake".
FetchContent_Declare(sol2
    GIT_REPOSITORY https://github.com/ThePhD/sol2.git
    GIT_TAG v3.5.0 GIT_SHALLOW TRUE SOURCE_SUBDIR do-not-build)

# Everything so far was only a list. This line does the downloading.
FetchContent_MakeAvailable(SDL3 box2d lua sol2)

# GLOB collects all files whose names fit a pattern. We leave out three that are
# programs or tests of their own, and not part of the library.
file(GLOB LUA_SOURCES ${lua_SOURCE_DIR}/*.c)
list(FILTER LUA_SOURCES EXCLUDE REGEX "/(lua|onelua|ltests)\\.c$")

# Build Lua as a library, and say where its headers are.
add_library(lua_static STATIC ${LUA_SOURCES})
target_include_directories(lua_static SYSTEM PUBLIC ${lua_SOURCE_DIR})

# On macOS and Linux, the mathematical functions are in a library named "m".
if(UNIX)
    target_link_libraries(lua_static PUBLIC m)
endif()

# sol2 has only headers, so there is nothing to compile.
add_library(sol2_headers INTERFACE)
target_include_directories(sol2_headers SYSTEM INTERFACE ${sol2_SOURCE_DIR}/include)
target_link_libraries(sol2_headers INTERFACE lua_static)
# Check every type that crosses between Lua and C++, and report clear errors.
target_compile_definitions(sol2_headers INTERFACE SOL_ALL_SAFETIES_ON=1)
