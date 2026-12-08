list(APPEND CMAKE_MODULE_PATH ${PROJECT_SOURCE_DIR}/external/Catch2/extras)
include(Catch)

# Testes do núcleo: sem JUCE.
add_executable(timbrelab_tests
    core/SmokeTests.cpp
    core/MacroTests.cpp
    core/RandomTests.cpp
    core/InfluenceMapTests.cpp
    core/GraphTests.cpp
    core/OverrideTests.cpp
    core/PresetTests.cpp
    core/ArchitectTests.cpp
    core/GenerationTests.cpp
    core/FamilyTests.cpp
    core/dsp/OscillatorTests.cpp
    core/dsp/SourceTests.cpp
    core/dsp/FilterEnvelopeTests.cpp
    core/dsp/ModulationTests.cpp
    core/dsp/VoiceTests.cpp
    core/dsp/InstrumentChangeTests.cpp
    core/dsp/RealtimeTests.cpp
    core/dsp/CharacteristicSoundTests.cpp
    core/dsp/FamilySoundTests.cpp
    core/dsp/SpectrumTests.cpp
    support/AllocationCounter.cpp)

target_include_directories(timbrelab_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})

target_link_libraries(timbrelab_tests
    PRIVATE
        timbrelab_core
        nlohmann_json::nlohmann_json
        Catch2::Catch2WithMain)

catch_discover_tests(timbrelab_tests TEST_PREFIX "core: ")

# Testes do plugin: ligam o código compartilhado do plugin (JUCE).
if(TIMBRELAB_BUILD_PLUGIN)
    add_executable(timbrelab_plugin_tests
        plugin/PluginStateTests.cpp
        plugin/ProcessorAudioTests.cpp
        plugin/EditorTests.cpp
        plugin/CharacteristicTests.cpp
        plugin/GenerationTests.cpp
        plugin/SpectrumTests.cpp
        support/AllocationCounter.cpp)

    target_include_directories(timbrelab_plugin_tests
        PRIVATE
            ${CMAKE_CURRENT_SOURCE_DIR}
            ${PROJECT_SOURCE_DIR}/src/plugin)

    target_link_libraries(timbrelab_plugin_tests
        PRIVATE
            TimbreLab
            juce::juce_audio_utils
            nlohmann_json::nlohmann_json
            Catch2::Catch2WithMain
            juce::juce_recommended_config_flags)

    # Comparação exata de float é intencional nos testes (ida e volta exata).
    # As flags do JUCE entram depois das do alvo; a opção por arquivo vem por último.
    if(NOT MSVC)
        set_source_files_properties(plugin/PluginStateTests.cpp plugin/ProcessorAudioTests.cpp plugin/EditorTests.cpp plugin/CharacteristicTests.cpp plugin/GenerationTests.cpp plugin/SpectrumTests.cpp
            PROPERTIES COMPILE_OPTIONS -Wno-float-equal)
    endif()

    catch_discover_tests(timbrelab_plugin_tests TEST_PREFIX "plugin: ")
endif()
