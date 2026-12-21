# Third-party sources and per-source compiler options shared by the reccmp exe build (CMakeLists.txt) and the runtime
# harness build (hook/CMakeLists.txt), so the hook DLL compiles the same library code with the same compiler choice
# that tools/cmp.sh scores (b222: the hook used to keep its own lists and missed b220's libogg / amfilter changes).
#
#   lr2_thirdparty_sources(<target> <repo root> <DX8 SDK dir> <binary dir>)
#       adds Xiph (libvorbis + libogg) and the rest of strmbase to <target>, in the original link order, with their
#       options. <binary dir> receives the build-time edited SDK copies (tools/sdkpatch.py).
#
# "/LR2_CL=<dir under tools/>" is not a cl switch: tools/pbuild.py removes it and compiles that source with that
# toolchain (notes/tooling.md "Per-source compiler"). "/LR2_NOZ7" likewise removes /Z7 for that source.
# Both builds go through pbuild (cmp.sh, hook_build.sh).

# SHFOLDER.dll import library (lay12): the original imports SHGetFolderPathA from SHFOLDER.dll directly
# (Game Control.cpp 0x40a7d0) and VC98 has no shfolder.lib, so one is made at build time from cmake/shfolder/ with the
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

# The libraries of the exe in the original's search order (op283, op286; DLL order = library search order, lay12).
# The line fits the original's entry point, its order of library code, Rich entries and import names; the strmbase and
# engine libraries (tools/liblink.py --after) come right after strmiids. LIBCMT ahead of the remaining libraries gives
# the entry point, OLDNAMES right after it the place of strupr / strlwr. CMake's own default list is cleared by the
# caller: it would be searched after these and name nothing new.
set(LR2_LIBS_ORDER kernel32 shfolder gdi32 winmm dxguid d3d8 d3dx8 dinput8 dsound strmiids
  user32 advapi32 ole32 libcmt oldnames uuid oleaut32)

# Links LR2_LIBS_ORDER into <target>; the seven Win32 import libraries come from the Platform SDK when present. The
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
    target_link_libraries(${target} PRIVATE ${LR2_LIBS_ORDER})
  else()
    message(STATUS "Win32 import libraries: VC98 libs + generated shfolder.lib (tools/extlibs SDK absent)")
    target_link_libraries(${target} PRIVATE kernel32)
    lr2_shfolder_import(${target} "${root}" "${bin_dir}")
    set(rest ${LR2_LIBS_ORDER})
    list(REMOVE_ITEM rest kernel32 shfolder)
    target_link_libraries(${target} PRIVATE ${rest})
  endif()
endfunction()

# The Win32 headers of the same Platform SDK (July 2000) sat in front of VC98's Include for the GAME units (hsolve6):
# with them the G10 file-context ties of 0x450e70 and 0x4e2850 move to the original's side. The DirectShow base
# classes keep VC98's headers: their interface vftables (IQualProp, INonDelegatingUnknown) exist in the original,
# which the SDK's DECLSPEC_NOVTABLE interfaces would suppress. The headers are extracted at configure time from the
# cab already used for the import libraries (tools/extlibs/psdk_jul2000_cab15, git-ignored) into <bin_dir>/psdkinc,
# renamed by tools/psdk_include.tsv (the SDK's Include\ directory = its Include_common components; file names only, no
# SDK text in the repository). Sets LR2_PSDK_INCLUDE in the caller (empty when the cab is absent: VC98 headers only).
function(lr2_psdk_headers root dx8sdk_dir bin_dir)
  get_filename_component(tools_dir "${dx8sdk_dir}" DIRECTORY)
  set(cab "${tools_dir}/extlibs/psdk_jul2000_cab15/psdk-common.15.cab")
  set(map "${root}/tools/psdk_include.tsv")
  set(inc "${bin_dir}/psdkinc")
  set(LR2_PSDK_INCLUDE "" PARENT_SCOPE)
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${map}")
  if(NOT EXISTS "${cab}" OR NOT EXISTS "${map}")
    message(STATUS "Win32 headers: VC98 Include (Platform SDK cab absent)")
    return()
  endif()
  file(SHA1 "${map}" maphash)
  set(stamp "${inc}/.lr2stamp")
  set(old "")
  if(EXISTS "${stamp}")
    file(READ "${stamp}" old)
  endif()
  if(NOT old STREQUAL maphash)
    file(REMOVE_RECURSE "${inc}" "${bin_dir}/psdkcab")
    file(ARCHIVE_EXTRACT INPUT "${cab}" DESTINATION "${bin_dir}/psdkcab" PATTERNS "*_h.*")
    file(STRINGS "${map}" rows REGEX "^[^#]")
    foreach(r ${rows})
      string(REPLACE "\t" ";" r "${r}")
      list(GET r 0 name)
      list(GET r 1 member)
      configure_file("${bin_dir}/psdkcab/${member}" "${inc}/${name}" COPYONLY)
    endforeach()
    file(REMOVE_RECURSE "${bin_dir}/psdkcab")
    file(WRITE "${stamp}" "${maphash}")
  endif()
  message(STATUS "Win32 headers: Platform SDK July 2000 Include (game units)")
  set(LR2_PSDK_INCLUDE "${inc}" PARENT_SCOPE)
endfunction()

function(lr2_thirdparty_sources target root dx8sdk_dir bin_dir)
  # --- Xiph (vendored libvorbis 1.0rc1 + libogg 1.0rc2, see third_party/xiph/README.md) ---
  # Plain C with the game's /O2 /MT (no /GX), listed in the original link order.
  set(xiph "${root}/third_party/xiph")
  set(xiph_sources "")
  # registry.c (data only: the _time_P / _floor_P / _residue_P / _mapping_P tables) follows envelope.c: its seven
  # pointers sit at 0x54c258, between envelope.c's and psy.c's tables. analysis.c (no code survives /OPT:REF) follows
  # psy.c: its "\n\n" string is at 0x54db64, right after psy.c's "noise". bitbuffer.c leaves no code or data; it is the
  # 20th C object of the Rich header, pulled by a stand-in in mapping0.c (its place in this list has no evidence).
  foreach(f vorbis/lib/block vorbis/lib/info ogg/src/framing vorbis/lib/synthesis ogg/src/bitwise
      vorbis/lib/envelope vorbis/lib/registry vorbis/lib/bitbuffer vorbis/lib/sharedbook vorbis/lib/window vorbis/lib/mdct vorbis/lib/lpc
      vorbis/lib/psy vorbis/lib/analysis vorbis/lib/codebook vorbis/lib/mapping0 vorbis/lib/res0 vorbis/lib/floor1
      vorbis/lib/floor0 vorbis/lib/time0 vorbis/lib/smallft vorbis/lib/lsp)
    list(APPEND xiph_sources "${xiph}/${f}.c")
  endforeach()
  set(xiph_options "/I${xiph}/vorbis/include;/I${xiph}/vorbis/lib;/I${xiph}/ogg/include")
  set_source_files_properties(${xiph_sources} PROPERTIES COMPILE_OPTIONS "${xiph_options}")
  # A game C++ unit with no code of its own (pi initialiser pair 0x511ff0 / 0x512000) sits between codebook.c and
  # mapping0.c in the original (lay21: src/xiphgap/unk511ff0.cpp; outside the src/*.cpp glob). Game flags.
  list(FIND xiph_sources "${xiph}/vorbis/lib/mapping0.c" gap_at)
  list(INSERT xiph_sources ${gap_at} "${root}/src/xiphgap/unk511ff0.cpp")
  # Region A (block, info, framing, synthesis; notes/vorbis_library.md "Boundaries") sits right after "Sound Utilities.obj" in the
  # original, ahead of the game's Collision Helper.cpp: its code (0x5033f0-0x5052b8) and its strings ("buffered" .. "OggS",
  # 0x54c0cc, ahead of scPartitionerMobile's) both say so. Region B (bitwise.c on) follows the game units.
  set(xiph_a "")
  foreach(f vorbis/lib/block vorbis/lib/info ogg/src/framing vorbis/lib/synthesis)
    list(APPEND xiph_a "${xiph}/${f}.c")
    list(REMOVE_ITEM xiph_sources "${xiph}/${f}.c")
  endforeach()
  get_target_property(srcs ${target} SOURCES)
  set(ogg_at -1)
  set(i 0)
  foreach(s IN LISTS srcs)
    if(ogg_at EQUAL -1 AND s MATCHES "/Sound Utilities\\.cpp$")
      set(ogg_at ${i})
    endif()
    math(EXPR i "${i} + 1")
  endforeach()
  if(ogg_at EQUAL -1)
    target_sources(${target} PRIVATE ${xiph_a} ${xiph_sources})
  else()
    math(EXPR ogg_at "${ogg_at} + 1")
    list(INSERT srcs ${ogg_at} ${xiph_a})
    set_property(TARGET ${target} PROPERTY SOURCES ${srcs})
    target_sources(${target} PRIVATE ${xiph_sources})
  endif()
  list(APPEND xiph_sources ${xiph_a})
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
  # ctlutil.cpp, wxlist.cpp, mtype.cpp (sdk1): the three strmbase objects the original links right after app.obj
  # (notes/layout_rules.md 7.2, lay8), directly in front of the game's Misc.cpp. Each is the SDK file as a whole
  # (tools/sdkpatch.py copies it into the binary directory, applying the recipe's edits, if any), compiled with /Gy
  # so that the members the game never calls (CMediaControl, CMediaEvent, CSourceSeeking, most of CBaseList and
  # CMediaType ...) drop out at /OPT:REF, as in the original. Their reccmp annotations are ours and live in
  # third_party/strmbase/ctlutil_wxlist_mtype.h; no SDK text is stored in the repository.
  set(strm_after_app "")
  foreach(f ctlutil wxlist mtype)
    set(out "${bin_dir}/strmbase_edited/${f}.cpp")
    execute_process(COMMAND python "${root}/tools/sdkpatch.py" "${strm}/${f}.cpp" "${out}" RESULT_VARIABLE rc)
    if(NOT rc EQUAL 0)
      message(FATAL_ERROR "tools/sdkpatch.py failed on ${strm}/${f}.cpp")
    endif()
    list(APPEND strm_after_app "${out}")
  endforeach()
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${root}/tools/sdkpatch.py")
  set(strm_sources "")
  foreach(f renbase amfilter combase wxutil)
    if(f STREQUAL "amfilter")
      list(APPEND strm_sources "${amfilter}")
    else()
      list(APPEND strm_sources "${strm}/${f}.cpp")
    endif()
  endforeach()
  # Link position (notes/layout_rules.md 7.2, lay8): renbase, amfilter, combase, wxutil, ctlutil, wxlist, mtype follow
  # app.obj in the original (7 strmbase objects, Rich 11/8168 x7), so they go into SOURCES right after the Load World.cpp entry.
  get_target_property(srcs ${target} SOURCES)
  set(idx -1)
  set(i 0)
  foreach(s IN LISTS srcs)
    if(idx EQUAL -1 AND s MATCHES "/Load World\\.cpp$")
      math(EXPR idx "${i} + 1")
    endif()
    math(EXPR i "${i} + 1")
  endforeach()
  if(idx EQUAL -1)
    target_sources(${target} PRIVATE ${strm_sources} ${strm_after_app})
  else()
    list(LENGTH srcs n)
    if(idx LESS n)
      list(INSERT srcs ${idx} ${strm_sources} ${strm_after_app})
    else()
      list(APPEND srcs ${strm_sources} ${strm_after_app})
    endif()
    set_property(TARGET ${target} PROPERTY SOURCES ${srcs})
  endif()
  # Precompiled header, as in Microsoft's project (baseclasses.dsp: /Yc"streams.h" on dllentry.cpp, /Yu"streams.h" on the
  # rest, _WIN32_DCOM for all). It decides where the header inlines land: behind the unit's own functions, as in the
  # original (0x49c040, 0x49d060, 0x49e340, 0x4a1930, 0x4a1ea0; notes/layout_rules.md C10). No debug
  # information (/LR2_NOZ7, tools/pbuild.py), as in the project's release configuration: /Z7 moves the header inlines by one
  # place (ctlutil, 0x49d060). reccmp then pairs these functions by decorated name (third_party/strmbase/*.h) and
  # tools/staticpairs.py takes the padding off their size.
  set(pch "${bin_dir}/strmbase_edited/streams.pch")
  separate_arguments(pch_flags WINDOWS_COMMAND "${CMAKE_CXX_FLAGS} ${CMAKE_CXX_FLAGS_RELWITHDEBINFO}")
  list(REMOVE_ITEM pch_flags "/Z7")
  execute_process(COMMAND python "${root}/tools/sdkpatch.py" --pch "${dx8sdk_dir}/../msvc600" "${strm}/dllentry.cpp" streams.h
    "${pch}" "-I${root}/src" "-I${dx8sdk_dir}/include" "-I${strm}" ${pch_flags} -MT /GX /Gy /D_WIN32_DCOM RESULT_VARIABLE rc)
  if(NOT rc EQUAL 0)
    message(FATAL_ERROR "tools/sdkpatch.py --pch failed")
  endif()
  file(TO_NATIVE_PATH "${pch}" pch_native)
  set_source_files_properties(${strm_sources} ${strm_after_app} PROPERTIES
    COMPILE_OPTIONS "/GX;/Gy;/D_WIN32_DCOM;/Yustreams.h;/Fp${pch_native};/LR2_NOZ7;/LR2_CL=msvc600"
    OBJECT_DEPENDS "${pch}")
  # Include directories stay with the callers (src/ first, then the DX8 include and baseclasses, then Xiph).
endfunction()
