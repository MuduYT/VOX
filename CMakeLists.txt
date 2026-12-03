cmake_minimum_required(VERSION 3.22)

project(VoxCraftPlugins VERSION 3.2.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

enable_testing()

add_subdirectory(external/JUCE)

# ============================================================================
# PLUGIN 1: Compact Vox76-660 Master Strip (Preserved intact!)
# ============================================================================
juce_add_plugin(Vox76660MasterStrip
    COMPANY_NAME "VoxCraft Audio"
    BUNDLE_ID "com.voxcraft.vox76660"
    COMPANY_WEBSITE "https://voxcraft.audio"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    PLUGIN_MANUFACTURER_CODE VxCr
    PLUGIN_CODE Vx76
    FORMATS VST3 Standalone
    PRODUCT_NAME "Vox76-660 Master Strip"
)

target_sources(Vox76660MasterStrip PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginProcessor.h
    Source/PluginEditor.cpp
    Source/PluginEditor.h
)

target_compile_definitions(Vox76660MasterStrip PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
)

target_link_libraries(Vox76660MasterStrip
    PRIVATE juce::juce_audio_utils juce::juce_dsp
    PUBLIC  juce::juce_recommended_config_flags juce::juce_recommended_lto_flags juce::juce_recommended_warning_flags
)

# Automated Vox76-660 Master Strip DSP & GUI Verification Suite
add_executable(Vox76660Tests
    Tests/DSPTests.cpp
)

target_include_directories(Vox76660Tests PRIVATE Source)

target_link_libraries(Vox76660Tests
    PRIVATE
        Vox76660MasterStrip
        juce::juce_audio_utils
        juce::juce_dsp
        juce::juce_recommended_config_flags
)

add_test(NAME Vox76660Tests COMMAND Vox76660Tests)

# ============================================================================
# PLUGIN 2: Flagship All-in-One "VoxCraft Apex Vocal Suite"
# ============================================================================
juce_add_plugin(VoxCraftApexSuite
    COMPANY_NAME "VoxCraft Audio"
    BUNDLE_ID "com.voxcraft.apexvocalsuite"
    COMPANY_WEBSITE "https://voxcraft.audio"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    PLUGIN_MANUFACTURER_CODE VxCr
    PLUGIN_CODE VxAp
    FORMATS VST3 Standalone
    PRODUCT_NAME "VoxCraft Apex Vocal Suite"
)

target_sources(VoxCraftApexSuite PRIVATE
    SuiteSource/ApexProcessor.cpp
    SuiteSource/ApexProcessor.h
    SuiteSource/ApexEditor.cpp
    SuiteSource/ApexEditor.h
    SuiteSource/GUI/ProEQ4Component.h
    SuiteSource/GUI/MultibandCompComponent.h
    SuiteSource/GUI/DeEsserScopeComponent.h
    SuiteSource/GUI/StageTelemetryScopes.h
    SuiteSource/GUI/SimpleVocalViewComponent.h
    SuiteSource/GUI/PresetBrowserComponent.h
    SuiteSource/GUI/ModulePresetMenuButton.h
    SuiteSource/DSP/VocalNoiseGate.h
    SuiteSource/DSP/SpectrumAnalyzerFIFO.h
    SuiteSource/DSP/DynamicProEQ.h
    SuiteSource/DSP/MultiPreamp.h
    SuiteSource/DSP/AutoVocalAnalyzer.h
    SuiteSource/DSP/MultiFetCompressor.h
    SuiteSource/DSP/MultiSlowCompressor.h
    SuiteSource/DSP/MultibandCompressor.h
    SuiteSource/DSP/ParallelModulationFX.h
    SuiteSource/DSP/ParallelDuckingSpaceFX.h
    SuiteSource/DSP/AirExciterLimiter.h
    PitchProSource/DSP/VoxPitchProEngine.h
    PitchProSource/PitchProParameters.h
    PitchProSource/GUI/PitchProComponent.h
)

target_compile_definitions(VoxCraftApexSuite PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
)

target_link_libraries(VoxCraftApexSuite
    PRIVATE juce::juce_audio_utils juce::juce_dsp
    PUBLIC  juce::juce_recommended_config_flags juce::juce_recommended_lto_flags juce::juce_recommended_warning_flags
)

# Automated Flagship DSP & Multi-Tab GUI Snapshot Verification Suite
add_executable(ApexSuiteTests
    Tests/ApexSuiteTests.cpp
)

target_include_directories(ApexSuiteTests PRIVATE SuiteSource Source PitchProSource)

target_link_libraries(ApexSuiteTests
    PRIVATE
        VoxCraftApexSuite
        juce::juce_audio_utils
        juce::juce_dsp
        juce::juce_recommended_config_flags
)

add_test(NAME ApexSuiteTests COMMAND ApexSuiteTests)

# ============================================================================
# PLUGIN 3: Dedicated Real-Time Vocal Tuner "VoxCraft Pitch Pro"
# ============================================================================
juce_add_plugin(VoxCraftPitchPro
    COMPANY_NAME "VoxCraft Audio"
    BUNDLE_ID "com.voxcraft.pitchpro"
    COMPANY_WEBSITE "https://voxcraft.audio"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    COPY_PLUGIN_AFTER_BUILD FALSE
    PLUGIN_MANUFACTURER_CODE VxCr
    PLUGIN_CODE VxPt
    FORMATS VST3 Standalone
    PRODUCT_NAME "VoxCraft Pitch Pro"
)

target_sources(VoxCraftPitchPro PRIVATE
    PitchProSource/PitchProProcessor.cpp
    PitchProSource/PitchProProcessor.h
    PitchProSource/PitchProEditor.cpp
    PitchProSource/PitchProEditor.h
    PitchProSource/PitchProParameters.h
    PitchProSource/DSP/VoxPitchProEngine.h
    PitchProSource/GUI/PitchProComponent.h
)

target_compile_definitions(VoxCraftPitchPro PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
)

target_link_libraries(VoxCraftPitchPro
    PRIVATE juce::juce_audio_utils juce::juce_dsp
    PUBLIC  juce::juce_recommended_config_flags juce::juce_recommended_lto_flags juce::juce_recommended_warning_flags
)

# Automated Pitch Pro DSP & GUI Snapshot Verification Suite
add_executable(PitchProTests
    Tests/PitchProTests.cpp
)

target_include_directories(PitchProTests PRIVATE PitchProSource Source)

target_link_libraries(PitchProTests
    PRIVATE
        VoxCraftPitchPro
        juce::juce_audio_utils
        juce::juce_dsp
        juce::juce_recommended_config_flags
)

add_test(NAME PitchProTests COMMAND PitchProTests)
