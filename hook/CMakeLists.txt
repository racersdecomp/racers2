# Runtime test harness: all of src/ built as lr2hook.dll plus a launcher (design: hookmain.cpp,
# launcher.cpp and tools/hook_gen.py headers).
# Separate CMake project so the reccmp exe build (top-level CMakeLists.txt, tools/cmp.sh) is
# untouched. Build with tools/hook_build.sh.
cmake_minimum_required(VERSION 3.15)
cmake_policy(SET CMP0091 NEW)
project(lr2hook LANGUAGES C CXX)

get_filename_component(LR2_ROOT "${CMAKE_SOURCE_DIR}/.." ABSOLUTE)
set(DX8SDK_DIR "${LR2_ROOT}/tools/dx8sdk" CACHE PATH "DirectX 8.0 SDK root")

# Same compile flags as the matching build, so the DLL's code is the code reccmp scores.
set(CMAKE_C_FLAGS "/W3 /DWIN32 /D_WINDOWS")
set(CMAKE_CXX_FLAGS "/W3 /DWIN32 /D_WINDOWS")
include("${LR2_ROOT}/cmake/lr2_sources.cmake")
include("${LR2_ROOT}/cmake/lr2_flags.cmake")   # LR2_OPT: the main build's optimisation flags
foreach(lang C CXX)
  set(CMAKE_${lang}_FLAGS_RELWITHDEBINFO "${LR2_OPT} /Z7 /DNDEBUG")
endforeach()
set(CMAKE_SHARED_LINKER_FLAGS "/machine:I386")
set(CMAKE_EXE_LINKER_FLAGS "/machine:I386")
set(CMAKE_SHARED_LINKER_FLAGS_RELWITHDEBINFO "/incremental:no /debug")
set(CMAKE_EXE_LINKER_FLAGS_RELWITHDEBINFO "/incremental:no /debug")
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded")

lr2_glob_sources("${LR2_ROOT}/src" LR2_SOURCES)
lr2_order_sources("${LR2_ROOT}/src" LR2_SOURCES)   # static initialisers run in the original order (op319)
add_library(lr2hook SHARED ${LR2_SOURCES} hookmain.cpp)
# Extra options per unit (LR2_UNIT_OPTS, cmake/lr2_flags.cmake).
lr2_apply_unit_opts(lr2hook)
target_include_directories(lr2hook PRIVATE "${LR2_ROOT}/src" "${DX8SDK_DIR}/include"
  "${DX8SDK_DIR}/samples/multimedia/directshow/baseclasses")
# Per-source options and the third-party sources come from the main build's cmake/lr2_libs.cmake, so this DLL
# compiles the library code (sources, edited SDK copies, per-source compiler / back end) that tools/cmp.sh scores.
include("${LR2_ROOT}/cmake/lr2_libs.cmake")
# Game units see the same Win32 headers as the matching build (Platform SDK July 2000 before VC98's; sco13). Only the
# src/ units: hookmain.cpp and the third-party sources keep VC98's, as in the top-level CMakeLists.txt.
lr2_psdk_headers("${LR2_ROOT}" "${DX8SDK_DIR}" "${CMAKE_BINARY_DIR}")
if(LR2_PSDK_INCLUDE)
  set_property(SOURCE ${LR2_SOURCES} APPEND PROPERTY COMPILE_OPTIONS "/I${LR2_PSDK_INCLUDE}")
endif()
target_link_directories(lr2hook PRIVATE "${DX8SDK_DIR}/lib")
target_link_libraries(lr2hook PRIVATE strmiids dsound d3d8 kernel32 user32)
lr2_shfolder_import(lr2hook "${LR2_ROOT}" "${CMAKE_BINARY_DIR}")
# Same third-party sources and options as the top-level CMakeLists.txt (Xiph and the rest of strmbase), so the
# DLL links the same set of objects as the reccmp exe build.
lr2_thirdparty_sources(lr2hook "${LR2_ROOT}" "${DX8SDK_DIR}" "${CMAKE_BINARY_DIR}")
set(XIPH_DIR "${LR2_ROOT}/third_party/xiph")
target_include_directories(lr2hook PRIVATE "${XIPH_DIR}/vorbis/include" "${XIPH_DIR}/ogg/include")
# /OPT:NOREF and /OPT:NOICF keep every function at its own address so each annotation has a body.
# /FIXED:NO keeps .reloc (the global redirection is computed from it). HookEntry is our entry point:
# it runs the DLL's own CRT start-up first (isolated: nothing is patched yet), then applies patches.
target_link_options(lr2hook PRIVATE "/OPT:NOREF" "/OPT:NOICF" "/MAP" "/BASE:0x10000000" "/FIXED:NO"
  "/ENTRY:HookEntry@12")

add_executable(lr2launch launcher.cpp)
target_link_libraries(lr2launch PRIVATE kernel32 user32 gdi32)
