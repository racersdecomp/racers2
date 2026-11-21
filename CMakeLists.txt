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
# /Ox /Gf is VC6's /O2 without /Gy (cl 12.00 has no /Gy-): the original's out-of-line functions are not
# COMDATs, so the linker's identical-COMDAT folding only merges inline/template/compiler-generated functions
# (docs/toolchain/building.md "COMDAT folding"). Code generation is the same as /O2.
set(LR2_COPT "/Ox /Gf" CACHE STRING "Optimisation flags (for experiments)")
set(LR2_OPT "${LR2_COPT}")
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
  file(GLOB LR2_GLOBBED CONFIGURE_DEPENDS "${LR2_SRC_DIR}/*.cpp" "${LR2_SRC_DIR}/*.c")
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
endif()
add_executable(lr2 WIN32 ${LR2_SOURCES})
set_target_properties(lr2 PROPERTIES OUTPUT_NAME "LEGORacers2")
# The DirectShow base classes (strmbase) from the DX8 SDK are statically linked; their sources are
# reproduced in ctlutil.cpp, wxlist.cpp and mtype.cpp, and stubs.cpp declares the rest. The
# baseclasses directory comes after src/ so that game headers win on a name clash.
target_include_directories(lr2 PRIVATE "${LR2_SRC_DIR}" "${DX8SDK_DIR}/include"
  "${DX8SDK_DIR}/samples/multimedia/directshow/baseclasses")
# Exception handling is off for game code, but strmbase was built with the SDK's /GX, and with the VC6 RTM compiler
# (Rich header build 8168; everything else is SP5): "/LR2_CL=msvc600" makes tools/pbuild.py compile that source with
# tools/msvc600 (its own cl/c1xx/c2, Include, Lib). See notes/tooling.md "Per-source compiler".
set_source_files_properties("${LR2_SRC_DIR}/ctlutil.cpp" "${LR2_SRC_DIR}/wxlist.cpp" "${LR2_SRC_DIR}/mtype.cpp"
  PROPERTIES COMPILE_OPTIONS "/GX;/LR2_CL=msvc600")
target_link_directories(lr2 PRIVATE "${DX8SDK_DIR}/lib")
target_link_libraries(lr2 PRIVATE strmiids dsound d3d8)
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
  endif()
endif()
# tools/equiv.py needs our image clear of the original's data sections: LR2_LINK_BASE=0x10000000 relocates it.
if(LR2_LINK_BASE)
  target_link_options(lr2 PRIVATE "/BASE:${LR2_LINK_BASE}")
endif()

# --- Xiph (vendored libvorbis 1.0rc1 + libogg 1.0rc2, see third_party/xiph/README.md) ---
# Plain C with the game's /O2 /MT (no /GX), listed in the original link order. Skipped for LR2_ONLY builds.
if(NOT LR2_ONLY)
  set(XIPH_DIR "${CMAKE_SOURCE_DIR}/third_party/xiph")
  set(XIPH_SOURCES "")
  foreach(f vorbis/lib/block vorbis/lib/info ogg/src/framing vorbis/lib/synthesis ogg/src/bitwise
      vorbis/lib/envelope vorbis/lib/sharedbook vorbis/lib/window vorbis/lib/mdct vorbis/lib/lpc
      vorbis/lib/psy vorbis/lib/codebook vorbis/lib/mapping0 vorbis/lib/res0 vorbis/lib/floor1
      vorbis/lib/floor0 vorbis/lib/time0 vorbis/lib/smallft vorbis/lib/lsp vorbis/lib/analysis
      vorbis/lib/registry)
    list(APPEND XIPH_SOURCES "${XIPH_DIR}/${f}.c")
  endforeach()
  target_sources(lr2 PRIVATE ${XIPH_SOURCES})
  set(XIPH_OPTIONS "/I${XIPH_DIR}/vorbis/include;/I${XIPH_DIR}/vorbis/lib;/I${XIPH_DIR}/ogg/include")
  set_source_files_properties(${XIPH_SOURCES} PROPERTIES COMPILE_OPTIONS "${XIPH_OPTIONS}")
  # libogg (framing.c, bitwise.c) is built with a Processor Pack back end (tools/vs6sp5/PP/x/c2.dll, chosen
  # through cl's /B2 switch) and /Ob2: the unmodified upstream framing.c is then byte-exact (15 of 15 functions),
  # which the SP5 back end does not reach. These objects stamp comp.id (48, 9044); the original's Rich header has
  # (48, 8943) x 2, so the product id matches but the exact PP build is UNVERIFIED (b220). The hook build
  # (hook/CMakeLists.txt) keeps its own source lists and still uses the default back end and the stock amfilter.cpp.
  get_filename_component(LR2_TOOLS_DIR "${DX8SDK_DIR}" DIRECTORY)
  set(XIPH_PP_C2 "${LR2_TOOLS_DIR}/vs6sp5/PP/x/c2.dll")
  if(EXISTS "${XIPH_PP_C2}")
    file(TO_NATIVE_PATH "${XIPH_PP_C2}" XIPH_PP_C2_NATIVE)
    set_source_files_properties("${XIPH_DIR}/ogg/src/framing.c" "${XIPH_DIR}/ogg/src/bitwise.c" PROPERTIES
      COMPILE_OPTIONS "${XIPH_OPTIONS};/Ob2;/B2${XIPH_PP_C2_NATIVE}")
  else()
    message(WARNING "Processor Pack c2.dll not found at ${XIPH_PP_C2}: libogg is built with the default back end")
  endif()
endif()
# --- strmbase (DirectShow base classes), the rest of the statically linked library ---
# Compiled straight from the local DX8 SDK sample source (not copied into the repo), with the SDK's
# own release flags (/O2 /GX /MT, same as ctlutil.cpp/wxlist.cpp/mtype.cpp above), in the original
# link order of the objects that are not reproduced in src/ (renbase, amfilter, combase, wxutil;
# transfrm/transip/winutil etc. are not in the binary). Skipped for LR2_ONLY builds.
# third_party/strmbase/library_annotations.h carries the reccmp LIBRARY entries.
if(NOT LR2_ONLY)
  set(STRM_DIR "${DX8SDK_DIR}/samples/multimedia/directshow/baseclasses")
  set(STRM_SOURCES "")
  # amfilter.cpp is compiled from a copy with the game's local edits (tools/sdkpatch.py, written into the build
  # directory at configure time; the two destructors that free m_pName).
  set(STRM_AMFILTER "${CMAKE_BINARY_DIR}/strmbase_edited/amfilter.cpp")
  execute_process(COMMAND python "${CMAKE_SOURCE_DIR}/tools/sdkpatch.py" "${STRM_DIR}/amfilter.cpp" "${STRM_AMFILTER}"
    RESULT_VARIABLE STRM_PATCH_RC)
  if(NOT STRM_PATCH_RC EQUAL 0)
    message(FATAL_ERROR "tools/sdkpatch.py failed on ${STRM_DIR}/amfilter.cpp")
  endif()
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${CMAKE_SOURCE_DIR}/tools/sdkpatch.py")
  foreach(f renbase amfilter combase wxutil)
    if(f STREQUAL "amfilter")
      list(APPEND STRM_SOURCES "${STRM_AMFILTER}")
    else()
      list(APPEND STRM_SOURCES "${STRM_DIR}/${f}.cpp")
    endif()
  endforeach()
  target_sources(lr2 PRIVATE ${STRM_SOURCES})
  set_source_files_properties(${STRM_SOURCES} PROPERTIES COMPILE_OPTIONS "/GX;/LR2_CL=msvc600")
  set_source_files_properties("${STRM_DIR}/wxutil.cpp" PROPERTIES COMPILE_DEFINITIONS "_WIN32_DCOM")
endif()
# Game code (commentaryplayer.cpp) uses the public Xiph headers.
target_include_directories(lr2 PRIVATE "${CMAKE_SOURCE_DIR}/third_party/xiph/vorbis/include"
  "${CMAKE_SOURCE_DIR}/third_party/xiph/ogg/include")
