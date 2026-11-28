# Third-party sources and per-source compiler options shared by the reccmp exe build (CMakeLists.txt) and the runtime
# harness build (hook/CMakeLists.txt), so the hook DLL compiles the same library code with the same compiler choice
# that tools/cmp.sh scores (b222: the hook used to keep its own lists and missed b220's libogg / amfilter changes).
#
#   lr2_src_options(<src dir>)
#       per-source options of the strmbase units reproduced in src/ (ctlutil.cpp, wxlist.cpp, mtype.cpp)
#   lr2_thirdparty_sources(<target> <repo root> <DX8 SDK dir> <binary dir>)
#       adds Xiph (libvorbis + libogg) and the rest of strmbase to <target>, in the original link order, with their
#       options. <binary dir> receives the build-time edited SDK copies (tools/sdkpatch.py).
#
# "/LR2_CL=<dir under tools/>" is not a cl switch: tools/pbuild.py removes it and compiles that source with that
# toolchain (notes/tooling.md "Per-source compiler"). Both builds go through pbuild (cmp.sh, hook_build.sh).

function(lr2_src_options src_dir)
  # Exception handling is off for game code, but strmbase was built with the SDK's /GX, and with the VC6 RTM compiler
  # (Rich header build 8168; everything else is SP5).
  set_source_files_properties("${src_dir}/ctlutil.cpp" "${src_dir}/wxlist.cpp" "${src_dir}/mtype.cpp"
    PROPERTIES COMPILE_OPTIONS "/GX;/LR2_CL=msvc600")
endfunction()

# SHFOLDER.dll import library (lay12): the original imports SHGetFolderPathA from SHFOLDER.dll directly
# (gamemgr.cpp 0x40a7d0) and VC98 has no shfolder.lib, so one is made at build time from cmake/shfolder/ with the
# toolchain's own LIB. Links it into <target>.
function(lr2_shfolder_import target root bin_dir)
  set(dir "${root}/cmake/shfolder")
  set(lib "${bin_dir}/shfolder.lib")
  set(obj "${bin_dir}/shfolder_stub.obj")
  file(TO_NATIVE_PATH "${dir}/shfolder.def" def_n)
  file(TO_NATIVE_PATH "${dir}/shfolder_stub.c" src_n)
  file(TO_NATIVE_PATH "${lib}" lib_n)
  file(TO_NATIVE_PATH "${obj}" obj_n)
  add_custom_command(OUTPUT "${lib}"
    COMMAND "${CMAKE_C_COMPILER}" /nologo /c "/Fo${obj_n}" "${src_n}"
    COMMAND "${CMAKE_AR}" /nologo /machine:ix86 "/def:${def_n}" "${obj_n}" "/out:${lib_n}"
    DEPENDS "${dir}/shfolder.def" "${dir}/shfolder_stub.c"
    COMMENT "shfolder.lib (import library)" VERBATIM)
  add_custom_target(${target}_shfolder DEPENDS "${lib}")
  add_dependencies(${target} ${target}_shfolder)
  target_link_libraries(${target} PRIVATE "${lib}")
endfunction()

# The seven Win32 import libraries in the original's search order (lay12: DLL order = library search order). The
# original's Rich header has (19,9049) x15 = Platform SDK July 2000 import libraries (lay13). When the extracted SDK
# is present (tools/extlibs/psdk_jul2000_x, git-ignored, never committed) its x86 libraries are copied under their
# proper names into <bin_dir>/psdklib and searched first; otherwise VC98 libs + the generated shfolder.lib.
function(lr2_win32_import_libs target root dx8sdk_dir bin_dir)
  get_filename_component(tools_dir "${dx8sdk_dir}" DIRECTORY)
  set(psdk "${tools_dir}/extlibs/psdk_jul2000_x")
  set(map "kernel32=Kernel32_Lib.95CE7DC8_A68D_11D2_A852_00C04FC2A854"
          "user32=User32_Lib.95CE7DF8_A68D_11D2_A852_00C04FC2A854"
          "advapi32=AdvAPI32_Lib.95CE7DB4_A68D_11D2_A852_00C04FC2A854"
          "ole32=Ole32_Lib.95CE7DDD_A68D_11D2_A852_00C04FC2A854"
          "gdi32=Gdi32_Lib.95CE7DBE_A68D_11D2_A852_00C04FC2A854"
          "winmm=WinMM_Lib.95CE7E01_A68D_11D2_A852_00C04FC2A854"
          "shfolder=ShFolder_Lib.421C4DB4_B17E_11D2_9CAC_00C04FA36BAA")
  set(have ON)
  foreach(m ${map})
    string(REGEX REPLACE "^[^=]*=" "" f "${m}")
    if(NOT EXISTS "${psdk}/${f}")
      set(have OFF)
    endif()
  endforeach()
  if(have)
    message(STATUS "Win32 import libraries: Platform SDK July 2000 (tools/extlibs/psdk_jul2000_x)")
    foreach(m ${map})
      string(REGEX REPLACE "=.*$" "" n "${m}")
      string(REGEX REPLACE "^[^=]*=" "" f "${m}")
      configure_file("${psdk}/${f}" "${bin_dir}/psdklib/${n}.lib" COPYONLY)
    endforeach()
    target_link_directories(${target} PRIVATE "${bin_dir}/psdklib")
    target_link_libraries(${target} PRIVATE kernel32 shfolder user32 advapi32 ole32 gdi32 winmm)
  else()
    message(STATUS "Win32 import libraries: VC98 libs + generated shfolder.lib (tools/extlibs SDK absent)")
    target_link_libraries(${target} PRIVATE kernel32)
    lr2_shfolder_import(${target} "${root}" "${bin_dir}")
    target_link_libraries(${target} PRIVATE user32 advapi32 ole32 gdi32 winmm)
  endif()
endfunction()

function(lr2_thirdparty_sources target root dx8sdk_dir bin_dir)
  # --- Xiph (vendored libvorbis 1.0rc1 + libogg 1.0rc2, see third_party/xiph/README.md) ---
  # Plain C with the game's /O2 /MT (no /GX), listed in the original link order.
  set(xiph "${root}/third_party/xiph")
  set(xiph_sources "")
  foreach(f vorbis/lib/block vorbis/lib/info ogg/src/framing vorbis/lib/synthesis ogg/src/bitwise
      vorbis/lib/envelope vorbis/lib/sharedbook vorbis/lib/window vorbis/lib/mdct vorbis/lib/lpc
      vorbis/lib/psy vorbis/lib/codebook vorbis/lib/mapping0 vorbis/lib/res0 vorbis/lib/floor1
      vorbis/lib/floor0 vorbis/lib/time0 vorbis/lib/smallft vorbis/lib/lsp vorbis/lib/analysis
      vorbis/lib/registry)
    list(APPEND xiph_sources "${xiph}/${f}.c")
  endforeach()
  set(xiph_options "/I${xiph}/vorbis/include;/I${xiph}/vorbis/lib;/I${xiph}/ogg/include")
  set_source_files_properties(${xiph_sources} PROPERTIES COMPILE_OPTIONS "${xiph_options}")
  # A game C++ unit with no code of its own (pi initialiser pair 0x511ff0 / 0x512000) sits between codebook.c and
  # mapping0.c in the original (lay21: src/xiphgap/unk511ff0.cpp; outside the src/*.cpp glob). Game flags.
  list(FIND xiph_sources "${xiph}/vorbis/lib/mapping0.c" gap_at)
  list(INSERT xiph_sources ${gap_at} "${root}/src/xiphgap/unk511ff0.cpp")
  target_sources(${target} PRIVATE ${xiph_sources})
  # libogg (framing.c, bitwise.c) is built with a Processor Pack back end (tools/vs6sp5/PP/x/c2.dll, chosen through
  # cl's /B2 switch) and /Ob2: the unmodified upstream framing.c is then byte-exact (15 of 15 functions), which the SP5
  # back end does not reach. The original's Rich header has (48, 8943) x 2: c2.dll 6.0.0.8943 (2000-08-01) from the
  # Processor Pack MSDN served Apr 2001 - Apr 2002 (lay20; local copy in tools/extlibs/pp8943, git-ignored). Its code
  # bytes equal the Dec 2000 PP (9044) for these two files; only the comp.id stamp differs. Falls back to 9044.
  #
  # By default (pp2) the two objects are NOT compiled: third_party/xiph/ogg/prebuilt/ holds them, built once with that
  # back end by tools/prebuild_libogg.py (README there: command line, hashes), so a build needs no Processor Pack.
  # "/LR2_OBJ=<obj>" is not a cl switch: tools/pbuild.py copies that object to the source's .obj instead of compiling,
  # which keeps it at the source's place in the link order (CMake links listed .obj files after all compiled ones,
  # which would move every address after libogg). -DLR2_LIBOGG_FROM_SOURCE=ON compiles them with the PP back end again.
  option(LR2_LIBOGG_FROM_SOURCE "Compile libogg with the Processor Pack back end instead of linking the prebuilt objects" OFF)
  set(ogg_pre "${xiph}/ogg/prebuilt")
  if(NOT LR2_LIBOGG_FROM_SOURCE AND EXISTS "${ogg_pre}/framing.obj" AND EXISTS "${ogg_pre}/bitwise.obj")
    foreach(f framing bitwise)
      set_source_files_properties("${xiph}/ogg/src/${f}.c" PROPERTIES
        COMPILE_OPTIONS "${xiph_options};/LR2_OBJ=${ogg_pre}/${f}.obj" OBJECT_DEPENDS "${ogg_pre}/${f}.obj")
    endforeach()
  else()
    get_filename_component(tools_dir "${dx8sdk_dir}" DIRECTORY)
    set(pp_c2 "${tools_dir}/extlibs/pp8943/c2.dll")
    if(NOT EXISTS "${pp_c2}")
      message(WARNING "Processor Pack 8943 c2.dll not found at ${pp_c2}: using the 9044 one (Rich header will differ)")
      set(pp_c2 "${tools_dir}/vs6sp5/PP/x/c2.dll")
    endif()
    if(EXISTS "${pp_c2}")
      file(TO_NATIVE_PATH "${pp_c2}" pp_c2_native)
      set_source_files_properties("${xiph}/ogg/src/framing.c" "${xiph}/ogg/src/bitwise.c" PROPERTIES
        COMPILE_OPTIONS "${xiph_options};/Ob2;/B2${pp_c2_native}")
    else()
      message(WARNING "Processor Pack c2.dll not found at ${pp_c2}: libogg is built with the default back end")
    endif()
  endif()

  # --- strmbase (DirectShow base classes), the rest of the statically linked library ---
  # Compiled straight from the local DX8 SDK sample source (not copied into the repo), with the SDK's own release
  # flags (/O2 /GX /MT) and the RTM compiler, in the original link order of the objects that are not reproduced in
  # src/ (renbase, amfilter, combase, wxutil; transfrm/transip/winutil etc. are not in the binary).
  # third_party/strmbase/library_annotations.h carries the reccmp LIBRARY entries.
  set(strm "${dx8sdk_dir}/samples/multimedia/directshow/baseclasses")
  # amfilter.cpp is compiled from a copy with the game's local edits (tools/sdkpatch.py, written into the binary
  # directory at configure time; the two destructors that free m_pName).
  set(amfilter "${bin_dir}/strmbase_edited/amfilter.cpp")
  execute_process(COMMAND python "${root}/tools/sdkpatch.py" "${strm}/amfilter.cpp" "${amfilter}"
    RESULT_VARIABLE rc)
  if(NOT rc EQUAL 0)
    message(FATAL_ERROR "tools/sdkpatch.py failed on ${strm}/amfilter.cpp")
  endif()
  # ctlutil.cpp: src/ctlutil.cpp reproduces the unit from CPosPassThru::NonDelegatingQueryInterface (0x4a1050) on; the
  # part before it (CBaseDispatch, CMediaPosition, the CPosPassThru constructor) is the SDK file cut at that point.
  # It is built with /Gy so that CMediaControl / CMediaEvent, which are not in the game, drop out at /OPT:REF
  # (game code has /Gy too since it moved to /O2, cmake/lr2_flags.cmake; kept explicit for this file).
  set(ctlutil_head "${bin_dir}/strmbase_edited/ctlutil_head.cpp")
  execute_process(COMMAND python "${root}/tools/sdkpatch.py" "${strm}/ctlutil.cpp" "${ctlutil_head}" head
    RESULT_VARIABLE rc)
  if(NOT rc EQUAL 0)
    message(FATAL_ERROR "tools/sdkpatch.py failed on ${strm}/ctlutil.cpp")
  endif()
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${root}/tools/sdkpatch.py")
  set(strm_sources "")
  foreach(f renbase amfilter combase wxutil)
    if(f STREQUAL "amfilter")
      list(APPEND strm_sources "${amfilter}")
    else()
      list(APPEND strm_sources "${strm}/${f}.cpp")
    endif()
  endforeach()
  # Link position (notes/layout_rules.md 7.2, lay8): the original has these objects right after app.obj, directly
  # before the reproduced ctlutil, so they go into SOURCES in front of the src/ctlutil.cpp entry (the link order).
  get_target_property(srcs ${target} SOURCES)
  set(idx -1)
  set(i 0)
  foreach(s IN LISTS srcs)
    if(idx EQUAL -1 AND s MATCHES "/ctlutil\\.cpp$")
      set(idx ${i})
    endif()
    math(EXPR i "${i} + 1")
  endforeach()
  if(idx EQUAL -1)
    target_sources(${target} PRIVATE ${strm_sources} "${ctlutil_head}")
  else()
    # One object for ctlutil (lay12): the original has 7 strmbase objects (Rich 11/8168 x7), so the SDK head and the
    # reproduced rest are compiled as one translation unit, head first (lay8 measured the combined compile
    # byte-identical). The wrapper replaces the src/ctlutil.cpp entry; src/ctlutil.cpp keeps its annotations.
    list(GET srcs ${idx} ctlutil_src)
    get_filename_component(ctlutil_src "${ctlutil_src}" ABSOLUTE BASE_DIR "${CMAKE_CURRENT_SOURCE_DIR}")
    set(ctlutil_one "${bin_dir}/strmbase_edited/ctlutil.cpp")
    set(ctlutil_text "#include \"${ctlutil_head}\"\n#include \"${ctlutil_src}\"\n")
    if(EXISTS "${ctlutil_one}")
      file(READ "${ctlutil_one}" ctlutil_old)
    else()
      set(ctlutil_old "")
    endif()
    if(NOT ctlutil_old STREQUAL ctlutil_text)
      file(WRITE "${ctlutil_one}" "${ctlutil_text}")
    endif()
    list(REMOVE_AT srcs ${idx})
    list(INSERT srcs ${idx} ${strm_sources} "${ctlutil_one}")
    set_property(TARGET ${target} PROPERTY SOURCES ${srcs})
    set_source_files_properties("${ctlutil_one}" PROPERTIES COMPILE_OPTIONS "/GX;/Gy;/LR2_CL=msvc600"
      OBJECT_DEPENDS "${ctlutil_head};${ctlutil_src}")
  endif()
  set_source_files_properties(${strm_sources} PROPERTIES COMPILE_OPTIONS "/GX;/LR2_CL=msvc600")
  set_source_files_properties("${ctlutil_head}" PROPERTIES COMPILE_OPTIONS "/GX;/Gy;/LR2_CL=msvc600")
  set_source_files_properties("${strm}/wxutil.cpp" PROPERTIES COMPILE_DEFINITIONS "_WIN32_DCOM")
  # Include directories stay with the callers (src/ first, then the DX8 include and baseclasses, then Xiph).
endfunction()
