cmake_minimum_required(VERSION 3.16)
project(main LANGUAGES C CXX)

# Output directories
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/$<CONFIGURATION>")
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/$<CONFIGURATION>")

# SDL3
add_subdirectory(vendored/SDL EXCLUDE_FROM_ALL)

# GLAD (OpenGL loader)
add_library(glad STATIC
    vendored/glad/src/glad.c
)

target_include_directories(glad PUBLIC
    vendored/glad/include
)

# Find OpenGL (system library)
find_package(OpenGL REQUIRED)

# tinyobjloader
add_library(tinyobjloader STATIC
    vendored/tinyobjloader/tiny_obj_loader.cc
)

target_include_directories(tinyobjloader PUBLIC
    vendored/tinyobjloader
)

# Your executable
file(GLOB_RECURSE SOURCES "src/*.cpp")
add_executable(main ${SOURCES})

# Include paths for your executable
target_include_directories(main PRIVATE
    vendored/glad/include
    vendored/glm
)

# Link everything together (after executable exists!)
target_link_libraries(main PRIVATE
    SDL3::SDL3
    glad
    OpenGL::GL
    tinyobjloader
)
