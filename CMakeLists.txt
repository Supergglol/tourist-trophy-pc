cmake_minimum_required(VERSION 3.24)
project(TTProbe LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 20)
find_program(SEVEN 7z REQUIRED)
set(ISO "${CMAKE_SOURCE_DIR}/Tourist Trophy TRRS.iso" CACHE FILEPATH "PAL disc")
if(DEFINED ENV{TT_DISC})
  file(TO_CMAKE_PATH "$ENV{TT_DISC}" ISO)
endif()
add_executable(lift src/recompiler/lift.cpp)
add_custom_command(OUTPUT blocks.inc SCES_533.72 CORE.TT
 COMMAND "${SEVEN}" e -aoa "${ISO}" SCES_533.72 CORE.TT
 COMMAND lift SCES_533.72 blocks.inc
 DEPENDS lift "${ISO}" VERBATIM)
add_executable(probe tests/probe.cpp blocks.inc)
target_include_directories(probe PRIVATE "${CMAKE_BINARY_DIR}")
enable_testing()
add_test(NAME pal_blocks COMMAND probe)
set(PWSH "$ENV{SystemRoot}/System32/WindowsPowerShell/v1.0/powershell.exe")
set(INSPECT "${CMAKE_SOURCE_DIR}/InspectCore.ps1")
add_custom_command(OUTPUT core.inc
 COMMAND "${PWSH}" -NoProfile -File "${INSPECT}" -Build "${CMAKE_BINARY_DIR}" -Generate
 DEPENDS probe lift blocks.inc "${INSPECT}" VERBATIM)
add_executable(coretest tests/probe.cpp core.inc)
target_compile_definitions(coretest PRIVATE CORE_PASS)
target_include_directories(coretest PRIVATE "${CMAKE_BINARY_DIR}")
add_test(NAME core_entry COMMAND "${PWSH}" -NoProfile -File "${INSPECT}" -Build "${CMAKE_BINARY_DIR}")
add_executable(TTLauncher src/launcher.cpp)
target_link_libraries(TTLauncher PRIVATE comdlg32)
set_property(TARGET TTLauncher PROPERTY MSVC_RUNTIME_LIBRARY MultiThreaded)
