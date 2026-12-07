juce_add_plugin(TimbreLab
    COMPANY_NAME "TimbreLab"
    PLUGIN_MANUFACTURER_CODE Tblb
    PLUGIN_CODE Tlab
    FORMATS Standalone VST3
    PRODUCT_NAME "Timbre Lab"
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    VST3_CATEGORIES Instrument Synth
    COPY_PLUGIN_AFTER_BUILD TRUE
    NEEDS_WEB_BROWSER FALSE
    NEEDS_CURL FALSE)

target_sources(TimbreLab
    PRIVATE
        PluginEditor.cpp
        PluginProcessor.cpp)

target_compile_definitions(TimbreLab
    PUBLIC
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0)

target_link_libraries(TimbreLab
    PRIVATE
        juce::juce_audio_utils
    PUBLIC
        timbrelab_core
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)
