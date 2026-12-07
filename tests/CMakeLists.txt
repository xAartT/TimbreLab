add_executable(timbrelab_tests
    SmokeTests.cpp)

target_link_libraries(timbrelab_tests
    PRIVATE
        timbrelab_core
        Catch2::Catch2WithMain)

list(APPEND CMAKE_MODULE_PATH ${PROJECT_SOURCE_DIR}/external/Catch2/extras)
include(Catch)
catch_discover_tests(timbrelab_tests)
