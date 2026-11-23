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
  target_sources(${target} PRIVATE ${xiph_sources})
  set(xiph_options "/I${xiph}/vorbis/include;/I${xiph}/vorbis/lib;/I${xiph}/ogg/include")
  set_source_files_properties(${xiph_sources} PROPERTIES COMPILE_OPTIONS "${xiph_options}")
  # libogg (framing.c, bitwise.c) is built with a Processor Pack back end (tools/vs6sp5/PP/x/c2.dll, chosen through
  # cl's /B2 switch) and /Ob2: the unmodified upstream framing.c is then byte-exact (15 of 15 functions), which the SP5
  # back end does not reach. These objects stamp comp.id (48, 9044); the original's Rich header has (48, 8943) x 2,
  # so the product id matches but the exact PP build is UNVERIFIED (b220).
  get_filename_component(tools_dir "${dx8sdk_dir}" DIRECTORY)
  set(pp_c2 "${tools_dir}/vs6sp5/PP/x/c2.dll")
  if(EXISTS "${pp_c2}")
    file(TO_NATIVE_PATH "${pp_c2}" pp_c2_native)
    set_source_files_properties("${xiph}/ogg/src/framing.c" "${xiph}/ogg/src/bitwise.c" PROPERTIES
      COMPILE_OPTIONS "${xiph_options};/Ob2;/B2${pp_c2_native}")
  else()
    message(WARNING "Processor Pack c2.dll not found at ${pp_c2}: libogg is built with the default back end")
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
