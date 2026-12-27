cmake_minimum_required(VERSION 3.22)
project(TD3MO_Synth VERSION 4.1.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(WIN32 AND MINGW)
    include_directories("${CMAKE_CURRENT_SOURCE_DIR}/win_compat")
    add_compile_definitions(UNICODE _UNICODE JUCE_USE_WINDOWS_MEDIA_FORMAT=0)
    add_compile_options(-include "${CMAKE_CURRENT_SOURCE_DIR}/win_compat/win_mingw_compat.h")
endif()

include(FetchContent)

# Reuse already downloaded JUCE if available
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/build/_deps/juce-src")
    set(FETCHCONTENT_SOURCE_DIR_JUCE "${CMAKE_CURRENT_SOURCE_DIR}/build/_deps/juce-src")
endif()

set(JUCE_URL "https://github.com/juce-framework/JUCE.git")
FetchContent_Declare(
    JUCE
    GIT_REPOSITORY ${JUCE_URL}
    GIT_TAG 8.0.4
)
FetchContent_MakeAvailable(JUCE)

set(CLAP_URL "https://github.com/free-audio/clap-juce-extensions.git")
FetchContent_Declare(
    clap-juce-extensions
    GIT_REPOSITORY ${CLAP_URL}
    GIT_TAG main
)
FetchContent_MakeAvailable(clap-juce-extensions)

juce_add_binary_data(TD3MO_Assets SOURCES
    assets/14.jpg
    assets/IMG_20130106_152525.jpg
    assets/LSD.jpg
    assets/Marusha.jpg
    assets/PHOTO_20141201_170206.jpg
    assets/purple-lemonade-auto-2fast4budz-feminizowane.jpg
)

if(CMAKE_CROSSCOMPILING)
    set(DO_COPY_PLUGIN FALSE)
else()
    set(DO_COPY_PLUGIN TRUE)
endif()

juce_add_plugin(TD3MO_Synth
    COPY_PLUGIN_AFTER_BUILD ${DO_COPY_PLUGIN}
    COMPANY_NAME "sCRAM"
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT TRUE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    PLUGIN_MANUFACTURER_CODE Scrm
    PLUGIN_CODE Td3m
    FORMATS VST3 Standalone
    VST3_AUTO_MANIFEST FALSE
    PRODUCT_NAME "Dream ACiD"
)

clap_juce_extensions_plugin(TARGET TD3MO_Synth
    CLAP_ID "com.scram.td3mo"
    CLAP_FEATURES instrument synthesizer
)

target_sources(TD3MO_Synth
    PRIVATE
        src/PluginProcessor.cpp
        src/PluginProcessor.h
        src/PluginEditor.cpp
        src/PluginEditor.h
        src/TD3MODSP.hpp
        src/MPEBridge.h
)

target_include_directories(TD3MO_Synth PRIVATE src)

target_compile_definitions(TD3MO_Synth
    PUBLIC
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_USE_XSHM=0
        JUCE_VST3_CAN_REPLACE_MIDI_CHANNELS=1
)

target_link_libraries(TD3MO_Synth
    PRIVATE
        TD3MO_Assets
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_warning_flags
)

if(WIN32 AND MINGW)
    target_link_libraries(TD3MO_Synth PRIVATE
        imm32 comctl32 dwmapi dxgi d3d11 d2d1 dcomp dwrite
        wininet ws2_32 dbghelp winmm shlwapi version uuid
        ole32 oleaut32 gdi32 user32 shell32 advapi32 ksguid ksuser
        -static-libgcc -static-libstdc++ -Wl,-Bstatic -l:libwinpthread.a -Wl,-Bdynamic
    )
endif()
