cmake_minimum_required(VERSION 3.15)
cmake_policy(SET CMP0091 NEW)

project(lr2 LANGUAGES C CXX)

if(NOT MSVC OR NOT CMAKE_CXX_COMPILER_VERSION VERSION_LESS 13.0)
  message(WARNING "Matching builds need Visual C++ 6.0 (cl 12.00).")
endif()

# Flags are set explicitly so CMake's defaults don't leak in.
# No /GX: game functions with destructible locals have no EH frames in the original.
# /Z7 + /debug gives reccmp the PDB it needs without affecting code generation.
set(CMAKE_C_FLAGS "/W3 /DWIN32 /D_WINDOWS")
set(CMAKE_CXX_FLAGS "/W3 /DWIN32 /D_WINDOWS")
set(LR2_OPT "/O2" CACHE STRING "Optimisation flags (for experiments)")
foreach(lang C CXX)
  set(CMAKE_${lang}_FLAGS_DEBUG "/Od /Z7 /D_DEBUG")
  set(CMAKE_${lang}_FLAGS_RELEASE "${LR2_OPT} /DNDEBUG")
  set(CMAKE_${lang}_FLAGS_RELWITHDEBINFO "${LR2_OPT} /Z7 /DNDEBUG")
endforeach()
set(CMAKE_EXE_LINKER_FLAGS "/machine:I386")
set(CMAKE_EXE_LINKER_FLAGS_RELWITHDEBINFO "/incremental:no /debug")
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

set(DX8SDK_DIR "${CMAKE_SOURCE_DIR}/tools/dx8sdk" CACHE PATH "DirectX 8.0 SDK root")

# LR2_ONLY lets a build directory compile a subset of the sources (semicolon-separated,
# relative to the repo root) so work on one file is not blocked by another.
set(LR2_ONLY "" CACHE STRING "Subset of source files to build; empty builds everything")
# LR2_SRC_DIR lets tools/cmp.sh compile from a private mirror holding only the LR2_ONLY files, so
# reccmp does not see annotations from files that are not part of that build.
set(LR2_SRC_DIR "${CMAKE_SOURCE_DIR}/src" CACHE PATH "Directory the sources are compiled from")
if(LR2_ONLY)
  set(LR2_SOURCES "")
  foreach(f ${LR2_ONLY})
    get_filename_component(n "${f}" NAME)
    list(APPEND LR2_SOURCES "${LR2_SRC_DIR}/${n}")
  endforeach()
else()
  file(GLOB LR2_SOURCES CONFIGURE_DEPENDS "${LR2_SRC_DIR}/*.cpp" "${LR2_SRC_DIR}/*.c")
endif()
add_executable(lr2 WIN32 ${LR2_SOURCES})
set_target_properties(lr2 PROPERTIES OUTPUT_NAME "LEGORacers2")
# The DirectShow base classes (strmbase) from the DX8 SDK are statically linked; their sources are
# reproduced in ctlutil.cpp, wxlist.cpp and mtype.cpp, and stubs.cpp declares the rest. The
# baseclasses directory comes after src/ so that game headers win on a name clash.
target_include_directories(lr2 PRIVATE "${LR2_SRC_DIR}" "${DX8SDK_DIR}/include"
  "${DX8SDK_DIR}/samples/multimedia/directshow/baseclasses")
# Exception handling is off for game code, but strmbase was built with the SDK's /GX.
set_source_files_properties("${LR2_SRC_DIR}/ctlutil.cpp" "${LR2_SRC_DIR}/wxlist.cpp" "${LR2_SRC_DIR}/mtype.cpp"
  PROPERTIES COMPILE_OPTIONS "/GX")
target_link_directories(lr2 PRIVATE "${DX8SDK_DIR}/lib")
target_link_libraries(lr2 PRIVATE strmiids dsound)
target_link_options(lr2 PRIVATE "/OPT:NOREF" "/MAP")
