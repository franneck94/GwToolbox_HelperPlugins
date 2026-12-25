include_guard()
include(FetchContent)

# The plugins have to be built against the exact GWToolbox release they are loaded by: The plugin interface, the ImGui
# version and the GWCA structs change between releases, and a mismatch crashes the game.
set(GWTOOLBOX_TAG "8.34_Release" CACHE STRING "GWToolbox release tag to build the plugins for")

# Only the sources are needed, the invalid SOURCE_SUBDIR prevents building GWToolbox itself
FetchContent_Declare(
  gwtoolboxpp
  GIT_REPOSITORY https://github.com/gwdevhub/gwtoolboxpp
  GIT_TAG ${GWTOOLBOX_TAG}
  GIT_SHALLOW TRUE
  SOURCE_SUBDIR do_not_add_subdirectory
)
FetchContent_MakeAvailable(gwtoolboxpp)

# Use the same versions of GWCA, ImGui and the icon fonts as GWToolbox
include("${gwtoolboxpp_SOURCE_DIR}/cmake/gwca.cmake")
include("${gwtoolboxpp_SOURCE_DIR}/cmake/imgui.cmake")
include("${gwtoolboxpp_SOURCE_DIR}/cmake/imgui_fonts.cmake")

find_package(glaze CONFIG REQUIRED)

# Plugin base of GWToolbox: Built once, but its objects are linked into each plugin dll
add_library(tb_plugin_base OBJECT
    "${gwtoolboxpp_SOURCE_DIR}/plugins/Base/dllmain.cpp"
    "${gwtoolboxpp_SOURCE_DIR}/plugins/Base/PluginUtils.cpp"
    "${gwtoolboxpp_SOURCE_DIR}/plugins/Base/ToolboxPlugin.cpp"
    "${gwtoolboxpp_SOURCE_DIR}/plugins/Base/ToolboxUIPlugin.cpp"
    "${gwtoolboxpp_SOURCE_DIR}/GWToolboxdll/ToolboxIni.cpp"
    "${gwtoolboxpp_SOURCE_DIR}/GWToolboxdll/Utils/SettingsDoc.cpp")
target_include_directories(tb_plugin_base SYSTEM PUBLIC
    "${gwtoolboxpp_SOURCE_DIR}/plugins/Base"
    "${gwtoolboxpp_SOURCE_DIR}/GWToolboxdll")
target_link_libraries(tb_plugin_base PUBLIC imgui gwca glaze::glaze IconFontCppHeaders)
target_compile_definitions(tb_plugin_base PUBLIC BUILD_DLL)
target_compile_options(tb_plugin_base PRIVATE /bigobj)
set_target_properties(tb_plugin_base PROPERTIES FOLDER "Dependencies")
