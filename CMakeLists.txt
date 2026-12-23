cmake_minimum_required(VERSION 3.22)
project(BattleboxChip VERSION 0.2.0)

include(FetchContent)
FetchContent_Declare(JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG d6181bde38d858c283c3b7bf699ce6340c050b5d
    GIT_SHALLOW FALSE)
FetchContent_MakeAvailable(JUCE)

set(BATTLEBOX_FORMATS VST3)
if(APPLE)
    list(APPEND BATTLEBOX_FORMATS AU)
endif()
juce_add_plugin(BattleboxChip COMPANY_NAME "Battlebox" PLUGIN_MANUFACTURER_CODE BtBx PLUGIN_CODE Bc01 FORMATS ${BATTLEBOX_FORMATS} PRODUCT_NAME "Battlebox Chip" IS_SYNTH TRUE NEEDS_MIDI_INPUT TRUE NEEDS_MIDI_OUTPUT FALSE COPY_PLUGIN_AFTER_BUILD FALSE)
target_sources(BattleboxChip PRIVATE src/Plugin.cpp)
target_compile_features(BattleboxChip PRIVATE cxx_std_17)
target_compile_definitions(BattleboxChip PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)
target_link_libraries(BattleboxChip PRIVATE juce::juce_audio_utils juce::juce_audio_processors)

add_executable(BattleboxChipTest)
target_sources(BattleboxChipTest PRIVATE tests/test_plugin.cpp)
target_compile_features(BattleboxChipTest PRIVATE cxx_std_17)
target_compile_definitions(BattleboxChipTest PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0)
target_link_libraries(BattleboxChipTest PRIVATE BattleboxChip juce::juce_audio_utils juce::juce_audio_processors)
