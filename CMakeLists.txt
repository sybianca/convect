# SPDX-License-Identifier: AGPL-3.0-only
cmake_minimum_required(VERSION 3.24)
project(Convect VERSION 0.1.0 LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
add_library(convect-engine INTERFACE)
target_include_directories(convect-engine INTERFACE engine)
include(CTest)
if(BUILD_TESTING)
  file(GLOB cases CONFIGURE_DEPENDS tests/*Test.cpp)
  foreach(source IN LISTS cases)
    get_filename_component(name "${source}" NAME_WE)
    add_executable(${name} "${source}")
    target_link_libraries(${name} PRIVATE convect-engine)
    add_test(NAME ${name} COMMAND ${name})
  endforeach()
  add_test(NAME spdx_headers COMMAND ${CMAKE_COMMAND} -DROOT=${CMAKE_SOURCE_DIR} -P ${CMAKE_SOURCE_DIR}/tests/check_spdx.cmake)
endif()
option(CONVECT_BUILD_PLUGIN "Build JUCE formats" OFF)
if(CONVECT_BUILD_PLUGIN)
  set(CONVECT_OVERSAMPLING "2" CACHE STRING "Fixed wet oversampling factor (1, 2 or 4)")
  set_property(CACHE CONVECT_OVERSAMPLING PROPERTY STRINGS 1 2 4)
  if(NOT CONVECT_OVERSAMPLING MATCHES "^(1|2|4)$")
    message(FATAL_ERROR "CONVECT_OVERSAMPLING must be 1, 2 or 4")
  endif()
  add_subdirectory(libs/JUCE)
  add_subdirectory(libs/clap-juce-extensions)
  set(formats VST3)
  if(APPLE)
    list(APPEND formats AU)
  endif()
  juce_add_plugin(Convect PRODUCT_NAME Convect COMPANY_NAME "Confine Project"
    BUNDLE_ID org.convect.audio.modulation PLUGIN_MANUFACTURER_CODE Cnfp
    PLUGIN_CODE Cvct FORMATS ${formats} VST3_CATEGORIES Fx Modulation
    COPY_PLUGIN_AFTER_BUILD FALSE VST3_AUTO_MANIFEST FALSE)
  juce_add_binary_data(convect-fonts HEADER_NAME ConvectFonts.h NAMESPACE convectfonts
    SOURCES ui/fonts/IBMPlexSans-Regular.ttf ui/fonts/IBMPlexSans-SemiBold.ttf)
  set_target_properties(convect-fonts PROPERTIES POSITION_INDEPENDENT_CODE ON)
  target_include_directories(Convect PRIVATE ui)
  target_sources(Convect PRIVATE plugin/Processor.cpp)
  target_link_libraries(Convect PRIVATE convect-fonts)
  if(BUILD_TESTING)
    add_executable(convect-editor-test tests/plugin/EditorTest.cpp)
    target_include_directories(convect-editor-test PRIVATE libs/JUCE/modules ui)
    target_compile_definitions(convect-editor-test PRIVATE JUCE_GLOBAL_MODULE_SETTINGS_INCLUDED=1
      JUCE_MODULE_AVAILABLE_juce_audio_utils=1)
    target_link_libraries(convect-editor-test PRIVATE Convect convect-engine convect-fonts)
    add_test(NAME EditorTest COMMAND convect-editor-test)
  endif()
  set_property(SOURCE plugin/Processor.cpp APPEND PROPERTY COMPILE_DEFINITIONS CONVECT_OVERSAMPLING=${CONVECT_OVERSAMPLING})
  target_compile_definitions(Convect PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)
  target_link_libraries(Convect PRIVATE convect-engine clap_juce_extensions juce::juce_audio_utils PUBLIC juce::juce_recommended_config_flags)
  clap_juce_extensions_plugin(TARGET Convect CLAP_ID org.convect.audio.modulation CLAP_FEATURES audio-effect chorus flanger phaser stereo)
endif()

add_executable(convect-bench tools/Bench.cpp)
target_link_libraries(convect-bench PRIVATE convect-engine)

# Local development bundles only. Release signing requires a separate identity.
if(APPLE AND CONVECT_BUILD_PLUGIN)
  foreach(format AU CLAP VST3)
    add_custom_command(TARGET Convect_${format} POST_BUILD
      COMMAND /usr/bin/codesign --force --sign - "$<TARGET_BUNDLE_DIR:Convect_${format}>"
      COMMAND /usr/bin/codesign --verify "$<TARGET_BUNDLE_DIR:Convect_${format}>"
      VERBATIM)
  endforeach()
endif()

add_executable(convect-render tools/Render.cpp)
target_link_libraries(convect-render PRIVATE convect-engine)

if(APPLE AND CONVECT_BUILD_PLUGIN AND BUILD_TESTING)
  add_executable(convect-latency tools/HostLatency.cpp)
  target_include_directories(convect-latency PRIVATE
    libs/clap-juce-extensions/clap-libs/clap/include
    libs/JUCE/modules/juce_audio_processors_headless/format_types/VST3_SDK)
  target_link_libraries(convect-latency PRIVATE "-framework AudioToolbox" "-framework CoreFoundation")
  set(latency_1 0)
  set(latency_2 48)
  set(latency_4 72)
  foreach(format AU CLAP VST3)
    add_test(NAME HostLatency_${format} COMMAND convect-latency ${format}
      "$<TARGET_BUNDLE_DIR:Convect_${format}>" ${latency_${CONVECT_OVERSAMPLING}})
  endforeach()
endif()
