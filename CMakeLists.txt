cmake_minimum_required(VERSION 3.22)

project(PolarSignal VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

find_package(JUCE CONFIG QUIET)

if (NOT JUCE_FOUND)
    if (EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/JUCE/CMakeLists.txt")
        add_subdirectory(JUCE)
    elseif (EXISTS "/Users/md/JUCE/CMakeLists.txt")
        add_subdirectory("/Users/md/JUCE" JUCE)
    else()
        message(FATAL_ERROR "JUCE not found. Add JUCE to this folder or set JUCE_DIR.")
    endif()
endif()

juce_add_gui_app(PolarSignal
    PRODUCT_NAME "Polar Signal"
)

target_sources(PolarSignal PRIVATE
    Source/Main.cpp
    Source/MainComponent.cpp
    Source/MainComponent.h
)

target_compile_definitions(PolarSignal PRIVATE
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_USE_MP3AUDIOFORMAT=1
)

target_link_libraries(PolarSignal PRIVATE
    juce::juce_gui_extra
    juce::juce_audio_utils
)

juce_generate_juce_header(PolarSignal)

add_custom_command(TARGET PolarSignal POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_CURRENT_SOURCE_DIR}/Assets"
        "$<TARGET_FILE_DIR:PolarSignal>/../Resources/Assets"
)
