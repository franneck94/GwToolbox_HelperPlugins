macro(add_tb_plugin PLUGIN)
  add_library(${PLUGIN} SHARED)

  file(GLOB SOURCES CONFIGURE_DEPENDS
       "src/plugins/${PLUGIN}/*.h"
       "src/plugins/${PLUGIN}/*.cpp")
  list(APPEND SOURCES "src/plugins/HelperPlugin.h")

  target_include_directories(${PLUGIN} PRIVATE "src/plugins")
  target_link_libraries(${PLUGIN} PRIVATE
    helper_utils
    tb_plugin_base)
    target_compile_options(
        ${PLUGIN} PRIVATE
        /Wall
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
        /wd4623
        /wd4668
        /wd4464
        /wd4514
        /wd4201
        /wd4505
        /wd5219
        /wd4061
        /wd4710)

	target_link_options(${PLUGIN} PRIVATE
		"$<$<CONFIG:DEBUG>:/NODEFAULTLIB:LIBCMT>"
    )
	source_group(TREE "${CMAKE_CURRENT_SOURCE_DIR}" FILES ${SOURCES})
	target_sources(${PLUGIN} PRIVATE ${SOURCES})
	target_compile_definitions(${PLUGIN} PRIVATE
		"_WIN32_WINNT=_WIN32_WINNT_WIN7"
		"VC_EXTRALEAN"
    )
  target_compile_options(${PLUGIN} PRIVATE /Gy)
  target_compile_options(${PLUGIN} PRIVATE $<$<NOT:$<CONFIG:Debug>>:/GL>)
  target_compile_options(${PLUGIN} PRIVATE $<$<CONFIG:Debug>:/ZI /Od /RTCs>)
  target_compile_options(${PLUGIN} PRIVATE $<$<CONFIG:RelWithDebInfo>:/Zi>)

  set_target_properties(
    ${PLUGIN}
    PROPERTIES VS_GLOBAL_RunCodeAnalysis false
               VS_GLOBAL_EnableMicrosoftCodeAnalysis true
               VS_GLOBAL_EnableClangTidyCodeAnalysis false)
  set_target_properties(${PLUGIN} PROPERTIES FOLDER "src")

  target_link_options(
    ${PLUGIN}
    PRIVATE
    /WX
    /OPT:REF
    /OPT:ICF
    /SAFESEH:NO
    $<$<NOT:$<CONFIG:Debug>>:/INCREMENTAL:NO>
    $<$<CONFIG:Debug>:/IGNORE:4098
    /OPT:NOREF
    /OPT:NOICF>
    $<$<CONFIG:RelWithDebInfo>:/OPT:NOICF>
    $<$<CONFIG:DEBUG>:/NODEFAULTLIB:LIBCMT>
    /IGNORE:4099 # pdb not found for github action
  )
endmacro()
