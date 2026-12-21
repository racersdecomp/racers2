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
# /O2 (function-level COMDATs): cmake/lr2_flags.cmake, shared with hook/CMakeLists.txt.
include("${CMAKE_SOURCE_DIR}/cmake/lr2_flags.cmake")
include("${CMAKE_SOURCE_DIR}/cmake/lr2_sources.cmake")
# With the default /O2 the config flags carry "/Ox /Gf" and /Gy is added per source below, so that the units in
# LR2_NOGY_SOURCES (cmake/lr2_flags.cmake) can be built without function-level COMDATs (cl has no /Gy-).
if(LR2_OPT STREQUAL "/O2")
  set(LR2_OPT_BASE "/Ox /Gf")
  set(LR2_SPLIT_GY ON)
else()
  set(LR2_OPT_BASE "${LR2_OPT}")
  set(LR2_SPLIT_GY OFF)
endif()
foreach(lang C CXX)
  set(CMAKE_${lang}_FLAGS_DEBUG "/Od /Z7 /D_DEBUG")
  set(CMAKE_${lang}_FLAGS_RELEASE "${LR2_OPT_BASE} /DNDEBUG")
  set(CMAKE_${lang}_FLAGS_RELWITHDEBINFO "${LR2_OPT_BASE} /Z7 /DNDEBUG")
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
    string(REGEX REPLACE "^src/" "" n "${f}")
    list(APPEND LR2_SOURCES "${LR2_SRC_DIR}/${n}")
  endforeach()
else()
  lr2_glob_sources("${LR2_SRC_DIR}" LR2_GLOBBED)
  # Link in the ORIGINAL unit order (tools/link_order.txt from tools/linkorder.py): the C++ static initialisers
  # run in link order, and the standalone exe depends on it (the application object must exist before the
  # first object reaches the memory manager). Units not listed follow alphabetically.
  set(LR2_SOURCES "")
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${CMAKE_SOURCE_DIR}/tools/link_order.txt")
  file(STRINGS "${CMAKE_SOURCE_DIR}/tools/link_order.txt" LR2_ORDER REGEX "^[^#]")
  foreach(n ${LR2_ORDER})
    if(EXISTS "${LR2_SRC_DIR}/${n}")
      list(APPEND LR2_SOURCES "${LR2_SRC_DIR}/${n}")
    endif()
  endforeach()
  foreach(f ${LR2_GLOBBED})
    list(FIND LR2_SOURCES "${f}" i)
    if(i EQUAL -1)
      list(APPEND LR2_SOURCES "${f}")
    endif()
  endforeach()
  # The generated src/stubs_auto.cpp (tools/autostub.py) is linked only while it defines something: the original
  # has no stubs object, and an empty one is an extra C++ object in the Rich header (lay22). Its contents decide,
  # so a change to it re-runs the configure step.
  set(LR2_AUTOSTUB "${LR2_SRC_DIR}/stubs_auto.cpp")
  if(EXISTS "${LR2_AUTOSTUB}")
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${LR2_AUTOSTUB}")
    file(STRINGS "${LR2_AUTOSTUB}" LR2_AUTOSTUB_DEFS REGEX "^[^/ \t#]")
    if(NOT LR2_AUTOSTUB_DEFS)
      list(REMOVE_ITEM LR2_SOURCES "${LR2_AUTOSTUB}")
    endif()
  endif()
endif()
add_executable(lr2 WIN32 ${LR2_SOURCES})
set_target_properties(lr2 PROPERTIES OUTPUT_NAME "LEGORacers2")
# The DirectShow base classes (strmbase) from the DX8 SDK are statically linked and compiled from the local SDK copy
# (cmake/lr2_libs.cmake). The baseclasses directory comes after src/ so that game headers win on a name clash.
target_include_directories(lr2 PRIVATE "${LR2_SRC_DIR}" "${DX8SDK_DIR}/include"
  "${DX8SDK_DIR}/samples/multimedia/directshow/baseclasses")
# The third-party sources (Xiph, strmbase) and their options are shared with the hook build
# (hook/CMakeLists.txt) through cmake/lr2_libs.cmake, so rtgate runs the library code that cmp.sh scores.
include("${CMAKE_SOURCE_DIR}/cmake/lr2_libs.cmake")
# Game units see the Platform SDK July 2000 Win32 headers before VC98's (hsolve6; cmake/lr2_libs.cmake).
lr2_psdk_headers("${CMAKE_SOURCE_DIR}" "${DX8SDK_DIR}" "${CMAKE_BINARY_DIR}")
if(LR2_PSDK_INCLUDE)
  # As a compile option, so it follows every project /I (the SDK path came from the INCLUDE environment).
  set_property(SOURCE ${LR2_SOURCES} APPEND PROPERTY COMPILE_OPTIONS "/I${LR2_PSDK_INCLUDE}")
endif()
target_link_directories(lr2 PRIVATE "${DX8SDK_DIR}/lib")
# Every library of the exe, in the original's search order (LR2_LIBS_ORDER, cmake/lr2_libs.cmake); CMake's default
# libraries are dropped so that nothing else is on the link line.
set(CMAKE_CXX_STANDARD_LIBRARIES "")
set(CMAKE_C_STANDARD_LIBRARIES "")
lr2_win32_import_libs(lr2 "${CMAKE_SOURCE_DIR}" "${DX8SDK_DIR}" "${CMAKE_BINARY_DIR}")
# The original was linked without /debug, i.e. with LINK 6.00's default /OPT:REF, which implies /OPT:ICF.
# /debug (needed for reccmp's PDB) would switch both off, so they are given explicitly.
set(LR2_LINKOPT "/OPT:REF /OPT:ICF" CACHE STRING "Linker /OPT flags (for experiments)")
set(LR2_LINK_OPT "${LR2_LINKOPT}")
separate_arguments(LR2_LINK_OPT_LIST WINDOWS_COMMAND "${LR2_LINK_OPT}")
target_link_options(lr2 PRIVATE ${LR2_LINK_OPT_LIST} "/MAP")
# Resources (sb2): the original's .rsrc (window icon 101, the /options dialog 102) are copied at configure time from the
# installed exe into this build directory by tools/mkres.py (never committed: copyrighted data). Without the exe (or
# pefile) the exe is linked without resources: no icon, and /options shows nothing.
set(LR2_ORIG_EXE "$ENV{LR2_SHARED}/iso/install/LEGO Racers 2.exe")
if(NOT EXISTS "${LR2_ORIG_EXE}")
  set(LR2_ORIG_EXE "${CMAKE_SOURCE_DIR}/iso/install/LEGO Racers 2.exe")
endif()
if(NOT LR2_ONLY AND EXISTS "${LR2_ORIG_EXE}")
  execute_process(COMMAND python "${CMAKE_SOURCE_DIR}/tools/mkres.py" "${LR2_ORIG_EXE}" "${CMAKE_BINARY_DIR}/lr2rsrc.res"
    RESULT_VARIABLE LR2_RES_RC OUTPUT_QUIET ERROR_QUIET)
  if(LR2_RES_RC EQUAL 0)
    target_link_options(lr2 PRIVATE "${CMAKE_BINARY_DIR}/lr2rsrc.res")
    set_property(TARGET lr2 APPEND PROPERTY LINK_DEPENDS "${CMAKE_BINARY_DIR}/lr2rsrc.res")
  endif()
endif()
# tools/equiv.py needs our image clear of the original's data sections: LR2_LINK_BASE=0x10000000 relocates it.
if(LR2_LINK_BASE)
  target_link_options(lr2 PRIVATE "/BASE:${LR2_LINK_BASE}")
endif()

# Xiph (libvorbis + libogg) and the rest of strmbase: cmake/lr2_libs.cmake. Skipped for LR2_ONLY builds.
if(NOT LR2_ONLY)
  lr2_thirdparty_sources(lr2 "${CMAKE_SOURCE_DIR}" "${DX8SDK_DIR}" "${CMAKE_BINARY_DIR}")
endif()
# Game code (Commentary Player.cpp) uses the public Xiph headers.
target_include_directories(lr2 PRIVATE "${CMAKE_SOURCE_DIR}/third_party/xiph/vorbis/include"
  "${CMAKE_SOURCE_DIR}/third_party/xiph/ogg/include")
# /Gy for every source of the exe except the units the original built without it (see LR2_NOGY_SOURCES).
if(LR2_SPLIT_GY)
  get_target_property(LR2_ALL_SOURCES lr2 SOURCES)
  foreach(f ${LR2_ALL_SOURCES})
    get_filename_component(n "${f}" NAME)
    if(NOT n IN_LIST LR2_NOGY_SOURCES)
      set_property(SOURCE "${f}" APPEND PROPERTY COMPILE_OPTIONS "/Gy")
    endif()
  endforeach()
endif()
# Extra options per unit (LR2_UNIT_OPTS, cmake/lr2_flags.cmake).
lr2_apply_unit_opts(lr2)
# The original linked the engine side from static libraries (op203, track LIB-LINK; MEASURED: LIBCMT's code and data
# order, wincrt0 after the game's CRT references, only come out this way): the game objects up to "Load World.obj" on the
# command line, then the DirectShow base classes (renbase .. mtype) as one library, then the engine + Xiph as another,
# both searched right after strmiids.lib.
# tools/liblink.py makes the two libraries from this target's objects at link time and links them in that order;
# tools/libpull.py simulates the member pull order. LR2_LIBLINK=OFF links every object on the command line (old build).
option(LR2_LIBLINK "Link the strmbase and engine objects from static libraries, as the original" ON)
if(LR2_LIBLINK AND NOT LR2_ONLY)
  set_property(TARGET lr2 PROPERTY RULE_LAUNCH_LINK
    "python ${CMAKE_SOURCE_DIR}/tools/liblink.py --libs strmbase=renbase.cpp.obj engine=Misc.cpp.obj --last Load_World.cpp.obj --after strmiids.lib --")
  set_property(TARGET lr2 APPEND PROPERTY LINK_DEPENDS "${CMAKE_SOURCE_DIR}/tools/liblink.py"
    "${CMAKE_SOURCE_DIR}/tools/oldlink.py")
endif()
