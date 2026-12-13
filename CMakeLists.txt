cmake_minimum_required(VERSION 3.22)
project(OdigoWavesArt VERSION 0.2.0)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

include(FetchContent)
FetchContent_Declare(
    JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 8.0.6
    GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(JUCE)

juce_add_gui_app(OdigoWavesArt
    PRODUCT_NAME "Odigo Waves Art"
    COMPANY_NAME "Odigo Waves Art"
    BUNDLE_ID "com.odigo.wavesart"
)


juce_generate_juce_header(OdigoWavesArt)
target_sources(OdigoWavesArt PRIVATE
    Source/Main.cpp
    Source/MainComponent.cpp
    Source/MainComponent.h
)

target_compile_definitions(OdigoWavesArt PRIVATE
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_PLUGINHOST_VST3=1
    JUCE_APPLICATION_NAME_STRING="$<TARGET_PROPERTY:OdigoWavesArt,JUCE_PRODUCT_NAME>"
    JUCE_APPLICATION_VERSION_STRING="${PROJECT_VERSION}"
)

target_sources(OdigoWavesArt PRIVATE
    Source/StudioPanels.cpp
)

target_link_libraries(OdigoWavesArt PRIVATE
    juce::juce_audio_processors
    juce::juce_audio_utils
    juce::juce_audio_formats
    juce::juce_dsp
    juce::juce_gui_extra
    PUBLIC
    juce::juce_recommended_config_flags
    juce::juce_recommended_lto_flags
    juce::juce_recommended_warning_flags
)


if(MSVC)
    target_compile_options(OdigoWavesArt PRIVATE /utf-8)
endif()
