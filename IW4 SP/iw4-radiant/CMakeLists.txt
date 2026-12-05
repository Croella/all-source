cmake_minimum_required(VERSION 3.24)
project(iw4radiant LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
# Static/import libraries stay out of the release folder (build/<config>/, see the layout below).
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/lib/$<CONFIG>")

# ImGui (docking branch) and miniz are vendored in third_party/ (versions in third_party/README.txt).
set(imgui_SOURCE_DIR ${CMAKE_SOURCE_DIR}/third_party/imgui)
set(miniz_SOURCE_DIR ${CMAKE_SOURCE_DIR}/third_party/miniz)

add_library(miniz_lib STATIC
  ${miniz_SOURCE_DIR}/miniz.c
  ${miniz_SOURCE_DIR}/miniz_tdef.c
  ${miniz_SOURCE_DIR}/miniz_tinfl.c
  ${miniz_SOURCE_DIR}/miniz_zip.c)
target_include_directories(miniz_lib PUBLIC ${miniz_SOURCE_DIR})

add_library(imgui_lib STATIC
  ${imgui_SOURCE_DIR}/imgui.cpp
  ${imgui_SOURCE_DIR}/imgui_draw.cpp
  ${imgui_SOURCE_DIR}/imgui_tables.cpp
  ${imgui_SOURCE_DIR}/imgui_widgets.cpp
  ${imgui_SOURCE_DIR}/backends/imgui_impl_win32.cpp
  ${imgui_SOURCE_DIR}/backends/imgui_impl_dx11.cpp)
target_include_directories(imgui_lib PUBLIC ${imgui_SOURCE_DIR} ${imgui_SOURCE_DIR}/backends)

# Core has no D3D or UI dependency, so the tests can link it directly.
add_library(iw4r_core STATIC
  src/brush.cpp
  src/transform.cpp
  src/brushshapes.cpp
  src/patch.cpp
  src/worldgeom.cpp
  src/assetmanager.cpp
  src/terrain.cpp
  src/fxpreview.cpp
  src/document.cpp
  src/prefab.cpp
  src/mapio.cpp
  src/iwi.cpp
  src/fastfile.cpp
  src/zone/zonewriter.cpp
  src/zone/clipmap.cpp
  src/zone/glass.cpp
  src/zone/debris.cpp
  src/zone/gfxworld.cpp
  src/zone/zonesim.cpp
  src/zone/zonedump.cpp
  src/zone/mapimport.cpp
  src/zone/zonebuild.cpp
  src/zone/zoneexport.cpp
  src/zone/soundalias.cpp
  src/zone/menus.cpp
  src/light/lightbake.cpp
  src/light/colorgrade.cpp
  src/light/gpubake.cpp
  src/zone/skysource.cpp
  src/zone/matdefs.cpp
  src/zone/modelbuild.cpp
  src/zone/animbuild.cpp
  src/zone/weapondef.cpp
  src/zone/pathnodes.cpp
  src/zone/efx.cpp
  src/zone/bo1fx.cpp
  src/model/xanimexport.cpp
  src/model/imageio.cpp
  src/model/xmodelexport.cpp
  src/model/skeleton.cpp
  src/live/process.cpp
  src/live/liveimport.cpp)
target_include_directories(iw4r_core PUBLIC src)
target_link_libraries(iw4r_core PUBLIC miniz_lib d3d11 dxgi d3dcompiler)

add_executable(iw4radiant WIN32
  src/main.cpp
  src/app.cpp
  src/transformtool.cpp
  src/uitest.cpp)
target_link_libraries(iw4radiant PRIVATE iw4r_ui)

# UI shared by Mod Tools and Radiant: renderer, material/texture database, the Asset Manager window.
add_library(iw4r_ui STATIC
  src/assetpanel.cpp
  src/modelpreview.cpp
  src/assets.cpp
  src/renderer.cpp)
target_link_libraries(iw4r_ui PUBLIC iw4r_core imgui_lib d3d11 dxgi d3dcompiler comdlg32 shell32 ole32)

# IW4 Mod Tools: the main program (maps, Asset Manager), launches Radiant.
add_executable(iw4modtools WIN32
  src/modtools/main.cpp
  src/modtools/modtools.cpp)
target_link_libraries(iw4modtools PRIVATE iw4r_ui)
add_dependencies(iw4modtools iw4radiant)  # launched from Mod Tools, so built with it

add_executable(iw4r_zone src/zonetool_main.cpp)
target_link_libraries(iw4r_zone PRIVATE iw4r_core)

# Injectable loader so the editor's compiled maps can be devmap'd (redirects *.ff opens to the
# deploy folder). x64 only; built next to the editor so Compile & Run can inject it.
add_library(iw4r_mapload SHARED src/dll/mapload_dll.cpp src/dll/volumetric.cpp)
target_include_directories(iw4r_mapload PRIVATE src)
target_link_libraries(iw4r_mapload PRIVATE psapi d3d9 dxguid)
if(MSVC)
  target_compile_definitions(iw4r_mapload PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN _CRT_SECURE_NO_WARNINGS)
endif()

# iw4-redux.exe: runs iw4sp.exe inside its own process (h1-mod style) with the map loader above built
# in, so nothing is injected. launcher.cpp must stay the first source (its TLS block comes first).
add_executable(iw4-redux WIN32 src/launcher/launcher.cpp src/dll/mapload_dll.cpp src/dll/volumetric.cpp src/dll/console.cpp
  ${imgui_SOURCE_DIR}/backends/imgui_impl_dx9.cpp)
target_include_directories(iw4-redux PRIVATE src)
# imgui_lib's core (its win32/dx11 backends are unused here and not linked in by anything).
target_link_libraries(iw4-redux PRIVATE imgui_lib psapi d3d9 dxguid)
if(MSVC)
  target_compile_definitions(iw4-redux PRIVATE IW4R_MAPLOAD_EMBEDDED NOMINMAX WIN32_LEAN_AND_MEAN _CRT_SECURE_NO_WARNINGS)
  # The game's main thread stack is 640 KB; game threads made with the default size get ours.
  target_link_options(iw4-redux PRIVATE /STACK:0x200000)
endif()

add_executable(iw4r_tests tests/tests.cpp)
target_link_libraries(iw4r_tests PRIVATE iw4r_core)
enable_testing()
add_test(NAME core COMMAND iw4r_tests)

if(MSVC)
  target_compile_options(iw4r_core PRIVATE /W4 /utf-8)
  target_compile_options(iw4radiant PRIVATE /W4 /utf-8)
  target_compile_options(iw4r_ui PRIVATE /W4 /utf-8)
  target_compile_options(iw4modtools PRIVATE /W4 /utf-8)
  target_compile_options(iw4r_tests PRIVATE /W4 /utf-8)
  target_compile_definitions(iw4r_core PUBLIC NOMINMAX WIN32_LEAN_AND_MEAN _CRT_SECURE_NO_WARNINGS)
endif()

# Release layout (build/<config>/ is the release folder as-is):
#   iw4modtools.exe          the main program
#   bin/iw4radiant.exe       the map editor (launched from Mod Tools)
#   bin/tools/               iw4r_mapload.dll (the map loader as an injectable DLL), iw4r_zone.exe, test tools
#   <game folder>/iw4-redux.exe  runs the game with the map loader + console (Compile & Run)
# The programs find each other through this layout (src/modtools/modtools.cpp, src/app.cpp).
set(IW4R_RELEASE_DIR "${CMAKE_BINARY_DIR}/$<CONFIG>")
set_target_properties(iw4modtools PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${IW4R_RELEASE_DIR}")
set_target_properties(iw4radiant PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${IW4R_RELEASE_DIR}/bin")
set_target_properties(iw4r_zone iw4r_mapload iw4r_tests PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${IW4R_RELEASE_DIR}/bin/tools")
# iw4-redux.exe is built straight into the game folder (it runs from there like the game's own exe);
# bin/tools/ if that folder isn't on this PC. Radiant's F5 looks in the game folder first.
set(IW4R_GAME_DIR "C:/Program Files (x86)/Steam/steamapps/common/Call of Duty Modern Warfare 2" CACHE PATH "MW2 install (iw4-redux.exe goes here)")
if(EXISTS "${IW4R_GAME_DIR}/iw4sp.exe")
  set_target_properties(iw4-redux PROPERTIES RUNTIME_OUTPUT_DIRECTORY_RELEASE "${IW4R_GAME_DIR}"
                                             RUNTIME_OUTPUT_DIRECTORY_DEBUG "${IW4R_GAME_DIR}"
                                             RUNTIME_OUTPUT_DIRECTORY_RELWITHDEBINFO "${IW4R_GAME_DIR}"
                                             RUNTIME_OUTPUT_DIRECTORY_MINSIZEREL "${IW4R_GAME_DIR}")
else()
  set_target_properties(iw4-redux PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${IW4R_RELEASE_DIR}/bin/tools")
endif()

# Compile-time guard for the reverse-engineered x64 asset layouts.
add_executable(iw4r_structcheck tools/structcheck.cpp)
target_include_directories(iw4r_structcheck PRIVATE src)
if(MSVC)
  target_compile_options(iw4r_structcheck PRIVATE /W0 /wd4324)
endif()
add_test(NAME structcheck COMMAND iw4r_structcheck)

# Offline check of the loader DLL's volumetric pass (fake game: redirected zone, floatz, camera).
add_executable(iw4r_voltest tests/voltest.cpp)
target_link_libraries(iw4r_voltest PRIVATE d3d9)
set_target_properties(iw4r_structcheck iw4r_voltest PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${IW4R_RELEASE_DIR}/bin/tools")
