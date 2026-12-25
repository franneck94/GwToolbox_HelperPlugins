cmake_minimum_required(VERSION 3.21)

set(CMAKE_GENERATOR_PLATFORM win32)

project(
  "GWToolbox_HelperPlugins"
  VERSION 2.0.0
  LANGUAGES C CXX)
set_property(GLOBAL PROPERTY USE_FOLDERS ON)

if(NOT(CMAKE_SIZEOF_VOID_P EQUAL 4))
    message(FATAL_ERROR "You are configuring a non 32-bit build, this is not supported. Run cmake with `-A Win32`")
endif()

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED OFF)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${PROJECT_SOURCE_DIR}/bin/")

add_compile_options(/MP /permissive-)
list(APPEND CMAKE_MODULE_PATH "${PROJECT_SOURCE_DIR}/cmake")

add_compile_definitions(
  NOMINMAX
  WIN32_LEAN_AND_MEAN
  # The float writer of glaze uses x64 only intrinsics, same define as in GWToolbox
  ZMIJ_USE_SIMD=0)

# GWToolbox compiles ImGui with /O2 in debug builds, which is incompatible with /RTC1 (plugins are using /RTCs instead)
string(REPLACE "/RTC1" "" CMAKE_CXX_FLAGS_DEBUG "${CMAKE_CXX_FLAGS_DEBUG}")
string(REPLACE "/RTC1" "" CMAKE_C_FLAGS_DEBUG "${CMAKE_C_FLAGS_DEBUG}")

# Third Party Libs
include(gwtoolboxpp)

# First Party Libs
file(GLOB UTIL_SOURCES "src/lib/**/*.cpp" "src/lib/**/*.cc"
     "src/lib/**/*.hpp" "src/lib/**/*.h")
add_library(helper_utils STATIC ${UTIL_SOURCES})
target_include_directories(helper_utils PUBLIC "src/lib")
target_include_directories(helper_utils PUBLIC "src/lib/Actions")
target_include_directories(helper_utils PUBLIC "src/lib/Data")
target_include_directories(helper_utils PUBLIC "src/lib/Helper")
target_include_directories(helper_utils PUBLIC "src/lib/Utils")
target_include_directories(helper_utils PUBLIC "src/")
target_link_libraries(helper_utils PUBLIC gwca imgui)
target_compile_options(
  helper_utils
  PRIVATE /Wall
          /wd5246
          /wd4626
          /wd4627
          /wd4626
          /wd5045
          /wd4820
          /wd5027
          /wd5259
          /wd4625
          /wd5026
          /wd5219
          /wd4623
          /wd4668
          /wd4464
          /wd4514
          /wd4201
          /wd4505
          /wd4061
          /wd4710)

include(gwtoolboxdll_plugins)

set(PLUGINS
    HeroWIndow
    SmartBip
    SmartDagger
    SmartHexAndCondRemove
    SmartHonor
    SmartSkillRupts
    SmartSoS
    SmartSplinter
    SmartST
    SmartVigSpirit
    UwDhuumBitch
    UwEmo
    UwMesmer
    UwRanger
    SmartCommands)

foreach(PLUGIN ${PLUGINS})
  add_tb_plugin(${PLUGIN})
endforeach()

# Copy plugins to GWToolboxpp directory
set(GWTOOLBOX_PLUGIN_DIR "C:/Users/schaf.JANPC/Documents/GWToolboxpp/JANPC/plugins"
    CACHE PATH "Plugin folder of the installed GWToolbox")
add_custom_target(copy_plugins ALL
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${PROJECT_SOURCE_DIR}/bin/$<CONFIG>"
        "${GWTOOLBOX_PLUGIN_DIR}"
    DEPENDS ${PLUGINS}
    COMMENT "Copying plugin files to GWToolboxpp directory"
)
