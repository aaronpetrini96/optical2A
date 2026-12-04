cmake_minimum_required(VERSION 3.22)
project(optical2A VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_subdirectory(libs/JUCE)

set(BUILD_TESTS     OFF CACHE BOOL "" FORCE)
set(BUILD_EXAMPLES     OFF CACHE BOOL "" FORCE)
set(BUILD_BENCH     OFF CACHE BOOL "" FORCE)

add_subdirectory(libs/RTNeural)

enable_testing()

add_executable(parity_test tests/parity_test.cpp)
target_include_directories(parity_test PRIVATE libs/RTNeural)
target_link_libraries(parity_test PRIVATE RTNeural)
target_compile_definitions(parity_test PRIVATE REPO_ROOT="${CMAKE_SOURCE_DIR}")
add_test(NAME parity COMMAND parity_test)

juce_add_plugin(optical2A
    COMPANY_NAME "AP Audio"
    BUNDLE_ID com.apdsp.optical2A
    PLUGIN_MANUFACTURER_CODE Aapt
    PLUGIN_CODE Op2a
    FORMATS AU VST3 Standalone
    COPY_PLUGIN_AFTER_BUILD TRUE
    PRODUCT_NAME "optical2A")

file(GLOB_RECURSE OPTICAL2A_RESOURCE_FILES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/Resources/*")
list(FILTER OPTICAL2A_RESOURCE_FILES EXCLUDE REGEX "/\\.DS_Store$")

juce_add_binary_data(optical2AData SOURCES models/compressor.json ${OPTICAL2A_RESOURCE_FILES})

target_sources(optical2A PRIVATE
    source/PluginProcessor.cpp
    source/PluginEditor.cpp
    source/GUI/Panels/PanelLA2A.cpp)
target_include_directories(optical2A PRIVATE libs/RTNeural)
target_compile_definitions(optical2A PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)
target_link_libraries(optical2A
    PRIVATE optical2AData RTNeural juce::juce_audio_utils juce::juce_dsp
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags juce::juce_recommended_warning_flags)
