add_library(timbrelab_core STATIC
    Architect.cpp
    BuildInfo.cpp
    Generation.cpp
    Graph.cpp
    InfluenceMap.cpp
    Macros.cpp
    Overrides.cpp
    Preset.cpp
    Random.cpp
    TimbreDna.cpp
    dsp/Engine.cpp
    dsp/Modulation.cpp
    dsp/Spectrum.cpp)

target_include_directories(timbrelab_core PUBLIC include)

target_link_libraries(timbrelab_core PRIVATE nlohmann_json::nlohmann_json)

target_compile_definitions(timbrelab_core
    PRIVATE TIMBRELAB_VERSION="${PROJECT_VERSION}")

if(MSVC)
    target_compile_options(timbrelab_core PRIVATE /W4 /fp:precise)
else()
    # Sem -ffast-math: o determinismo da geração depende de ponto flutuante estrito.
    target_compile_options(timbrelab_core PRIVATE -Wall -Wextra -Wpedantic -Wconversion)
endif()

set_target_properties(timbrelab_core PROPERTIES POSITION_INDEPENDENT_CODE ON)
