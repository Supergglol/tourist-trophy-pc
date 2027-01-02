cmake_minimum_required(VERSION 3.24)
project(TTProbe LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 20)
find_program(SEVEN 7z REQUIRED)
set(ISO "${CMAKE_SOURCE_DIR}/Tourist Trophy TRRS.iso" CACHE FILEPATH "PAL disc")
if(DEFINED ENV{TT_DISC})
  file(TO_CMAKE_PATH "$ENV{TT_DISC}" ISO)
endif()
file(WRITE "${CMAKE_BINARY_DIR}/disc-path.txt" "${ISO}")
add_executable(lift src/recompiler/lift.cpp)
set(IRX SIO2MAN.IRX MTAPMAN.IRX MCMAN.IRX MCSERV.IRX PADMAN.IRX SIO2D.IRX DS2U_D.IRX DBCMAN.IRX LIBPDI.IRX LIBSD.IRX PDICDVD.IRX PDISPU2.IRX PDISTR.IRX PDIUSB.IRX USBD.IRX USTORAGE.IRX)
list(TRANSFORM IRX PREPEND "IRX/" OUTPUT_VARIABLE IRX_PATHS)
add_custom_command(OUTPUT blocks.inc SCES_533.72 CORE.TT IOPRP300.IMG ${IRX}
 COMMAND "${SEVEN}" e -aoa "${ISO}" SCES_533.72 CORE.TT IOPRP300.IMG ${IRX_PATHS}
 COMMAND lift SCES_533.72 blocks.inc
 DEPENDS lift "${ISO}" VERBATIM)
add_library(elf_blocks OBJECT src/runtime/blocks.cpp blocks.inc)
target_include_directories(elf_blocks PRIVATE "${CMAKE_BINARY_DIR}")
add_executable(probe tests/probe.cpp $<TARGET_OBJECTS:elf_blocks>)
target_include_directories(probe PRIVATE "${CMAKE_BINARY_DIR}")
enable_testing()
add_executable(unaligned_test tests/unaligned.cpp)
add_test(NAME unaligned_memory COMMAND unaligned_test)
add_executable(wait_test tests/wait_queue.cpp)
add_test(NAME thread_wait_queue COMMAND wait_test)
add_executable(keyboard_test tests/keyboard.cpp)
add_test(NAME keyboard_input COMMAND keyboard_test)
add_executable(card_test tests/card.cpp)
target_include_directories(card_test PRIVATE src)
add_test(NAME card_persistence COMMAND card_test)
add_test(NAME pal_blocks COMMAND probe)
add_test(NAME iop_inventory COMMAND probe --iop-inventory)
find_program(TT_POWERSHELL NAMES pwsh powershell NO_CACHE REQUIRED)
set(PWSH "${TT_POWERSHELL}")
set(INSPECT "${CMAKE_SOURCE_DIR}/InspectCore.ps1")
add_custom_command(OUTPUT core.inc core-local.bin
 COMMAND "${PWSH}" -NoProfile -File "${INSPECT}" -Build "${CMAKE_BINARY_DIR}" -Generate
 DEPENDS probe lift blocks.inc "${INSPECT}" VERBATIM)
add_custom_target(core_image DEPENDS core.inc core-local.bin)
add_dependencies(core_image probe)
add_executable(extend src/recompiler/paths.cpp)
add_custom_command(OUTPUT catalog_ops.inc
 COMMAND extend --instruction-test "${CMAKE_SOURCE_DIR}/tests/catalog_ops.txt" catalog_ops.inc
 DEPENDS extend tests/catalog_ops.txt VERBATIM)
add_custom_command(OUTPUT catalog_break.inc
 COMMAND extend --instruction-test "${CMAKE_SOURCE_DIR}/tests/catalog_break.txt" catalog_break.inc
 DEPENDS extend tests/catalog_break.txt VERBATIM)
add_custom_command(OUTPUT catalog_eret.inc
 COMMAND extend --instruction-test "${CMAKE_SOURCE_DIR}/tests/catalog_eret.txt" catalog_eret.inc
 DEPENDS extend tests/catalog_eret.txt VERBATIM)
add_custom_command(OUTPUT catalog_div.inc
 COMMAND extend --instruction-test "${CMAKE_SOURCE_DIR}/tests/catalog_div.txt" catalog_div.inc
 DEPENDS extend tests/catalog_div.txt VERBATIM)
add_executable(catalog_ops_test tests/catalog_ops.cpp catalog_ops.inc catalog_break.inc catalog_eret.inc catalog_div.inc)
target_include_directories(catalog_ops_test PRIVATE "${CMAKE_BINARY_DIR}")
add_test(NAME catalog_ops COMMAND catalog_ops_test)
set(ROOTS "${CMAKE_SOURCE_DIR}/src/recompiler/core_paths.txt")
add_custom_command(OUTPUT core_paths.inc
 COMMAND extend core-local.bin core.inc "${ROOTS}" core_paths.inc
 DEPENDS extend core-local.bin core.inc "${ROOTS}" VERBATIM)
set(EXTRA_ROOTS "${CMAKE_SOURCE_DIR}/src/recompiler/core_extra.txt")
function(pal_parts unit count result)
  math(EXPR last "${count}-1")
  set(files)
  foreach(part RANGE 0 ${last})
    list(APPEND files "${unit}.inc.${part}.cpp")
  endforeach()
  set(${result} "${files}" PARENT_SCOPE)
endfunction()
pal_parts(core_extra 3 EXTRA_UNITS)
pal_parts(core_live 3 LIVE_UNITS)
pal_parts(core_menu 6 MENU_UNITS)
add_custom_command(OUTPUT core_extra.inc ${EXTRA_UNITS}
 COMMAND extend core-local.bin core.inc "${EXTRA_ROOTS}" core_extra.inc core_paths.inc
 DEPENDS extend core-local.bin core.inc core_paths.inc "${EXTRA_ROOTS}" VERBATIM)
add_library(pal_core OBJECT src/runtime/core.cpp src/runtime/core_paths.cpp src/runtime/core_extra.cpp core.inc core_paths.inc core_extra.inc)
add_executable(coretest tests/probe.cpp $<TARGET_OBJECTS:pal_core> $<TARGET_OBJECTS:elf_blocks>)
add_test(NAME pal_services COMMAND coretest --pal-services)
set(LIVE_ROOTS "${CMAKE_SOURCE_DIR}/src/recompiler/core_live.txt")
add_custom_command(OUTPUT core_live.inc ${LIVE_UNITS}
 COMMAND extend core-local.bin core.inc "${LIVE_ROOTS}" core_live.inc core_paths.inc core_extra.inc
 DEPENDS extend core-local.bin core.inc core_paths.inc core_extra.inc "${LIVE_ROOTS}" VERBATIM)
target_sources(pal_core PRIVATE src/runtime/core_live.cpp core_live.inc)
set(MENU_ROOTS "${CMAKE_SOURCE_DIR}/src/recompiler/core_menu.txt")
add_custom_command(OUTPUT core_menu.inc ${MENU_UNITS}
 COMMAND extend core-local.bin core.inc "${MENU_ROOTS}" core_menu.inc core_paths.inc core_extra.inc core_live.inc
 DEPENDS extend core-local.bin core.inc core_paths.inc core_extra.inc core_live.inc "${MENU_ROOTS}" VERBATIM)
target_sources(pal_core PRIVATE src/runtime/core_menu.cpp core_menu.inc ${MENU_UNITS} ${LIVE_UNITS} ${EXTRA_UNITS})
target_include_directories(pal_core PRIVATE "${CMAKE_SOURCE_DIR}/src/runtime")
set_property(GLOBAL APPEND PROPERTY JOB_POOLS pal_compile=6)
set_property(TARGET pal_core PROPERTY JOB_POOL_COMPILE pal_compile)
set(RACE_ROOTS "${CMAKE_SOURCE_DIR}/src/recompiler/core_race.txt")
add_custom_command(OUTPUT core_race.inc
 COMMAND extend core-local.bin core.inc "${RACE_ROOTS}" core_race.inc core_paths.inc core_extra.inc core_live.inc core_menu.inc
 DEPENDS extend core-local.bin core.inc core_paths.inc core_extra.inc core_live.inc core_menu.inc "${RACE_ROOTS}" VERBATIM)
target_sources(pal_core PRIVATE src/runtime/core_race.cpp core_race.inc)
set(CATALOG_ROOTS "${CMAKE_SOURCE_DIR}/src/recompiler/core_catalog.txt")
set(CATALOG_PRIOR core_paths.inc core_extra.inc core_live.inc core_menu.inc core_race.inc)
set(CATALOG_UNITS)
foreach(part RANGE 0 11)
  list(APPEND CATALOG_UNITS "core_catalog.inc.${part}.cpp")
endforeach()
add_custom_command(OUTPUT core_catalog.inc ${CATALOG_UNITS}
 COMMAND extend core-local.bin core.inc "${CATALOG_ROOTS}" core_catalog.inc ${CATALOG_PRIOR}
 DEPENDS extend core-local.bin core.inc ${CATALOG_PRIOR} "${CATALOG_ROOTS}" VERBATIM)
set_property(GLOBAL APPEND PROPERTY JOB_POOLS catalog_compile=2)
add_library(pal_catalog OBJECT src/runtime/core_catalog.cpp core_catalog.inc ${CATALOG_UNITS})
set_property(TARGET pal_catalog PROPERTY JOB_POOL_COMPILE catalog_compile)
target_include_directories(pal_catalog PRIVATE "${CMAKE_BINARY_DIR}" "${CMAKE_SOURCE_DIR}/src/runtime")
target_compile_definitions(pal_catalog PRIVATE CORE_PASS)
if(CMAKE_CXX_COMPILER_ID STREQUAL "Clang")
  target_compile_options(pal_catalog PRIVATE -O0 -ffp-contract=off)
endif()
target_sources(coretest PRIVATE $<TARGET_OBJECTS:pal_catalog>)
# The race graph changes on every new route. Keep its existing indexed fallback
# separate so an incremental discovery does not rebuild the stable index.
set(PAL_INDEX "${CMAKE_SOURCE_DIR}/tools/IndexDispatch.ps1")
add_custom_command(OUTPUT pal_dispatch.cpp
 COMMAND "${PWSH}" -NoProfile -File "${PAL_INDEX}" pal_dispatch.cpp
 DEPENDS "${PAL_INDEX}" core.inc core_paths.inc core_extra.inc core_live.inc core_menu.inc VERBATIM)
target_sources(pal_core PRIVATE pal_dispatch.cpp)
if(CMAKE_CXX_COMPILER_ID STREQUAL "Clang")
  set_source_files_properties(src/runtime/core_race.cpp PROPERTIES COMPILE_OPTIONS "-O1;-ffp-contract=off")
endif()
add_dependencies(pal_core core_image)
target_compile_definitions(pal_core PRIVATE CORE_PASS)
target_include_directories(pal_core PRIVATE "${CMAKE_BINARY_DIR}")
option(TT_FAST_TRACE "Reduce compile time for the incremental PAL block graph" OFF)
option(TT_OPT_MENU "Optimize PAL menu blocks in the trace build" OFF)
if(TT_FAST_TRACE AND CMAKE_CXX_COMPILER_ID STREQUAL "Clang")
  if(TT_OPT_MENU)
    set_source_files_properties(src/runtime/core_menu.cpp ${MENU_UNITS} PROPERTIES COMPILE_OPTIONS "-O1;-ffp-contract=off")
  else()
    set_source_files_properties(src/runtime/core_menu.cpp ${MENU_UNITS} PROPERTIES COMPILE_OPTIONS "-O0")
  endif()
  # This build runs on the compiler host. Keep EE arithmetic unchanged.
  set_source_files_properties(src/triangle.cpp src/runtime/ipu.cpp PROPERTIES COMPILE_OPTIONS "-march=native;-ffp-contract=off")
endif()
target_compile_definitions(coretest PRIVATE CORE_PASS)
target_include_directories(coretest PRIVATE "${CMAKE_BINARY_DIR}")
add_test(NAME core_entry COMMAND "${PWSH}" -NoProfile -File "${INSPECT}" -Build "${CMAKE_BINARY_DIR}")
add_executable(TTLauncher src/launcher.cpp)
target_link_libraries(TTLauncher PRIVATE comdlg32)
set_property(TARGET TTLauncher PROPERTY MSVC_RUNTIME_LIBRARY MultiThreaded)
add_executable(video_test tests/video.cpp)
add_test(NAME pal_video COMMAND video_test)
add_executable(pss_audio_test tests/pss_audio.cpp)
add_test(NAME pss_audio COMMAND pss_audio_test)
add_executable(pal_wide_test tests/pal_wide.cpp)
add_test(NAME pal_wide_output COMMAND pal_wide_test)
add_executable(spu_retrigger_test tests/spu_retrigger.cpp)
add_test(NAME spu_retrigger COMMAND spu_retrigger_test)
add_executable(selector_mixer_test tests/selector_mixer.cpp)
add_test(NAME selector_mixer COMMAND selector_mixer_test)
set_tests_properties(selector_mixer PROPERTIES SKIP_RETURN_CODE 77)
add_executable(graphics_test tests/graphics.cpp)
add_executable(indirect_test EXCLUDE_FROM_ALL tests/indirect.cpp)
target_include_directories(indirect_test PRIVATE "${CMAKE_BINARY_DIR}")
target_link_libraries(indirect_test PRIVATE pal_raster)
if(CMAKE_CXX_COMPILER_ID STREQUAL "Clang")
  add_executable(indirect_fuzz EXCLUDE_FROM_ALL tests/indirect.cpp)
  target_include_directories(indirect_fuzz PRIVATE "${CMAKE_BINARY_DIR}")
  target_compile_definitions(indirect_fuzz PRIVATE PAL_FUZZ)
  target_compile_options(indirect_fuzz PRIVATE -fsanitize=fuzzer-no-link -O1 -ffp-contract=off)
  target_link_options(indirect_fuzz PRIVATE -fsanitize=fuzzer)
  set_property(TARGET indirect_fuzz PROPERTY MSVC_RUNTIME_LIBRARY MultiThreaded)
endif()
set(PAL_RASTER_SOURCES src/triangle.cpp src/gs_compute.cpp src/runtime/ipu.cpp src/runtime/gs_download.cpp src/frame_capture.cpp)
add_custom_command(OUTPUT pal_road_dxil.h
 COMMAND "${PWSH}" -NoProfile -File "${CMAKE_SOURCE_DIR}/tools/build_road.ps1" -Output "${CMAKE_CURRENT_BINARY_DIR}/pal_road_dxil.h"
 DEPENDS tools/build_road.ps1 src/gs_road.hlsl.inc VERBATIM)
add_custom_target(pal_road_shader DEPENDS pal_road_dxil.h)
add_library(pal_raster STATIC ${PAL_RASTER_SOURCES})
add_dependencies(pal_raster pal_road_shader)
target_include_directories(pal_raster PRIVATE "${CMAKE_CURRENT_BINARY_DIR}")
if(TARGET indirect_fuzz)
  add_library(pal_fuzz_runtime STATIC EXCLUDE_FROM_ALL ${PAL_RASTER_SOURCES})
  add_dependencies(pal_fuzz_runtime pal_road_shader)
  target_include_directories(pal_fuzz_runtime PRIVATE "${CMAKE_CURRENT_BINARY_DIR}")
  set_property(TARGET pal_fuzz_runtime PROPERTY MSVC_RUNTIME_LIBRARY MultiThreaded)
  target_link_libraries(indirect_fuzz PRIVATE pal_fuzz_runtime)
endif()
add_executable(frame_replay tools/frame_replay.cpp)
target_link_libraries(frame_replay PRIVATE pal_raster)
foreach(target coretest probe graphics_test unaligned_test catalog_ops_test)
  target_link_libraries(${target} pal_raster)
endforeach()
add_test(NAME graphics_dma COMMAND graphics_test)
add_executable(ipu_test tests/ipu.cpp)
target_link_libraries(ipu_test pal_raster)
add_test(NAME ipu_setup COMMAND ipu_test)
add_executable(notice src/notice.cpp)

add_custom_command(OUTPUT notice.tex
 COMMAND "${PWSH}" -NoProfile -File "${CMAKE_SOURCE_DIR}/Notice.ps1"
 DEPENDS SCES_533.72 "${CMAKE_SOURCE_DIR}/Notice.ps1" VERBATIM)
add_custom_target(texture DEPENDS notice.tex)
add_dependencies(probe texture)
add_test(NAME pal_notice COMMAND notice)

add_executable(play_pal WIN32)
# Explicit local test target. Share the translated objects and keep the
# normal executable, its logs and its memory cards outside the preview.
add_executable(play_pal_preview WIN32 EXCLUDE_FROM_ALL)
foreach(desktop IN ITEMS play_pal play_pal_preview)
  target_sources(${desktop} PRIVATE src/play_pal.cpp tests/probe.cpp
    $<TARGET_OBJECTS:pal_core> $<TARGET_OBJECTS:elf_blocks> $<TARGET_OBJECTS:pal_catalog>)
  target_compile_definitions(${desktop} PRIVATE CORE_PASS TT_DESKTOP)
  target_include_directories(${desktop} PRIVATE "${CMAKE_BINARY_DIR}")
  target_link_libraries(${desktop} PRIVATE pal_raster)
  set_target_properties(${desktop} PROPERTIES OUTPUT_NAME "Tourist Trophy")
endforeach()
set_target_properties(play_pal PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_SOURCE_DIR}")
set_target_properties(play_pal_preview PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/PAL-Preview")

add_executable(pal_diff EXCLUDE_FROM_ALL tests/pal_diff.cpp
  $<TARGET_OBJECTS:pal_core> $<TARGET_OBJECTS:pal_catalog>)
target_compile_definitions(pal_diff PRIVATE CORE_PASS)
target_link_libraries(pal_diff PRIVATE pal_raster)
target_link_options(pal_diff PRIVATE "-Wl,/MAP:pal_diff.map")

# Private verification only. The RAM snapshot is never packaged.
add_executable(pal_jalr8 EXCLUDE_FROM_ALL tests/pal_jalr8.cpp
  $<TARGET_OBJECTS:pal_core> $<TARGET_OBJECTS:pal_catalog>)
target_compile_definitions(pal_jalr8 PRIVATE CORE_PASS)
target_link_libraries(pal_jalr8 PRIVATE pal_raster)
add_custom_target(check_pal_jalr8
  COMMAND pal_jalr8 "${CMAKE_BINARY_DIR}/skin-ram.bin" "${CMAKE_BINARY_DIR}/core-local.bin"
  DEPENDS pal_jalr8 VERBATIM)
