cmake_minimum_required(VERSION 3.22)

project(TimbreLab VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

option(TIMBRELAB_BUILD_PLUGIN "Build the JUCE plugin (Standalone + VST3)" ON)
option(TIMBRELAB_BUILD_TESTS "Build the unit tests" ON)

set(JSON_Install OFF CACHE INTERNAL "")
add_subdirectory(external/json EXCLUDE_FROM_ALL)

# Núcleo: C++ puro, sem JUCE, testável sem host.
add_subdirectory(src/core)

if(TIMBRELAB_BUILD_PLUGIN)
    add_subdirectory(external/JUCE EXCLUDE_FROM_ALL)
    add_subdirectory(src/plugin)
endif()

if(TIMBRELAB_BUILD_TESTS)
    enable_testing()
    add_subdirectory(external/Catch2 EXCLUDE_FROM_ALL)
    add_subdirectory(tests)
endif()
