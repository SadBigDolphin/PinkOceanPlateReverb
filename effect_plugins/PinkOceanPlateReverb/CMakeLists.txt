juce_add_plugin(PinkOceanPlateReverb
    VERSION 0.1.0
    COMPANY_NAME "Melancholy Dolphin"
    BUNDLE_ID com.melancholydolphin.pinkoceanplate
    PLUGIN_MANUFACTURER_CODE Mdph
    PLUGIN_CODE PoPr
    PRODUCT_NAME "Pink Ocean Plate Reverb"
    FORMATS VST3
    VST3_CATEGORIES Fx Reverb
    COPY_PLUGIN_AFTER_BUILD FALSE)

target_sources(PinkOceanPlateReverb PRIVATE Source/Processor.cpp Source/Editor.cpp
    Source/Processor.h Source/Plate.h Source/Ocean.h)
target_compile_features(PinkOceanPlateReverb PRIVATE cxx_std_20)
target_compile_definitions(PinkOceanPlateReverb PUBLIC
    JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)
target_link_libraries(PinkOceanPlateReverb PRIVATE juce::juce_audio_processors
    PUBLIC juce::juce_recommended_config_flags)

option(PINK_OCEAN_TESTS "Build offline VST3 checks and editor preview" OFF)
if(PINK_OCEAN_TESTS)
    add_executable(PinkOceanPreview Tests/Preview.cpp)
    target_compile_features(PinkOceanPreview PRIVATE cxx_std_20)
    target_link_libraries(PinkOceanPreview PRIVATE PinkOceanPlateReverb)
    target_include_directories(PinkOceanPreview PRIVATE $<TARGET_PROPERTY:PinkOceanPlateReverb,INCLUDE_DIRECTORIES>)
    target_compile_definitions(PinkOceanPreview PRIVATE $<TARGET_PROPERTY:PinkOceanPlateReverb,COMPILE_DEFINITIONS>)
    juce_add_console_app(PinkOceanChecks VERSION 0.1.0 PRODUCT_NAME "PinkOceanChecks")
    target_sources(PinkOceanChecks PRIVATE Tests/Host.cpp)
    target_compile_features(PinkOceanChecks PRIVATE cxx_std_20)
    target_compile_definitions(PinkOceanChecks PRIVATE JUCE_PLUGINHOST_VST3=1
        JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)
    target_link_libraries(PinkOceanChecks PRIVATE juce::juce_audio_processors juce::juce_audio_formats
        juce::juce_recommended_config_flags)
endif()
if(MSVC)
    foreach(t PinkOceanPlateReverb PinkOceanChecks PinkOceanPreview)
        if(TARGET ${t})
            target_compile_options(${t} PRIVATE /MP6 /utf-8)
        endif()
    endforeach()
endif()
