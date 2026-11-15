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
foreach(lang C CXX)
  set(CMAKE_${lang}_FLAGS_RELWITHDEBINFO "/Ox /Gf /Z7 /DNDEBUG")  # = the main build's (/O2 minus /Gy)
endforeach()
set(CMAKE_SHARED_LINKER_FLAGS "/machine:I386")
set(CMAKE_EXE_LINKER_FLAGS "/machine:I386")
set(CMAKE_SHARED_LINKER_FLAGS_RELWITHDEBINFO "/incremental:no /debug")
set(CMAKE_EXE_LINKER_FLAGS_RELWITHDEBINFO "/incremental:no /debug")
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded")

file(GLOB LR2_SOURCES CONFIGURE_DEPENDS "${LR2_ROOT}/src/*.cpp" "${LR2_ROOT}/src/*.c")
add_library(lr2hook SHARED ${LR2_SOURCES} hookmain.cpp)
target_include_directories(lr2hook PRIVATE "${LR2_ROOT}/src" "${DX8SDK_DIR}/include"
  "${DX8SDK_DIR}/samples/multimedia/directshow/baseclasses")
set_source_files_properties("${LR2_ROOT}/src/ctlutil.cpp" "${LR2_ROOT}/src/wxlist.cpp" "${LR2_ROOT}/src/mtype.cpp"
  PROPERTIES COMPILE_OPTIONS "/GX")
target_link_directories(lr2hook PRIVATE "${DX8SDK_DIR}/lib")
target_link_libraries(lr2hook PRIVATE strmiids dsound d3d8 kernel32 user32)
# Same third-party sources as the top-level CMakeLists.txt (Xiph and the rest of strmbase), so the
# DLL links the same set of objects as the reccmp exe build.
set(XIPH_DIR "${LR2_ROOT}/third_party/xiph")
set(XIPH_SOURCES "")
foreach(f vorbis/lib/block vorbis/lib/info ogg/src/framing vorbis/lib/synthesis ogg/src/bitwise
    vorbis/lib/envelope vorbis/lib/sharedbook vorbis/lib/window vorbis/lib/mdct vorbis/lib/lpc
    vorbis/lib/psy vorbis/lib/codebook vorbis/lib/mapping0 vorbis/lib/res0 vorbis/lib/floor1
    vorbis/lib/floor0 vorbis/lib/time0 vorbis/lib/smallft vorbis/lib/lsp vorbis/lib/analysis
    vorbis/lib/registry)
  list(APPEND XIPH_SOURCES "${XIPH_DIR}/${f}.c")
endforeach()
target_sources(lr2hook PRIVATE ${XIPH_SOURCES})
set_source_files_properties(${XIPH_SOURCES} PROPERTIES COMPILE_OPTIONS
  "/I${XIPH_DIR}/vorbis/include;/I${XIPH_DIR}/vorbis/lib;/I${XIPH_DIR}/ogg/include")
set(STRM_DIR "${DX8SDK_DIR}/samples/multimedia/directshow/baseclasses")
set(STRM_SOURCES "")
foreach(f renbase amfilter combase wxutil)
  list(APPEND STRM_SOURCES "${STRM_DIR}/${f}.cpp")
endforeach()
target_sources(lr2hook PRIVATE ${STRM_SOURCES})
set_source_files_properties(${STRM_SOURCES} PROPERTIES COMPILE_OPTIONS "/GX")
set_source_files_properties("${STRM_DIR}/wxutil.cpp" PROPERTIES COMPILE_DEFINITIONS "_WIN32_DCOM")
target_include_directories(lr2hook PRIVATE "${XIPH_DIR}/vorbis/include" "${XIPH_DIR}/ogg/include")
# /OPT:NOREF and /OPT:NOICF keep every function at its own address so each annotation has a body.
# /FIXED:NO keeps .reloc (the global redirection is computed from it). HookEntry is our entry point:
# it runs the DLL's own CRT start-up first (isolated: nothing is patched yet), then applies patches.
target_link_options(lr2hook PRIVATE "/OPT:NOREF" "/OPT:NOICF" "/MAP" "/BASE:0x10000000" "/FIXED:NO"
  "/ENTRY:HookEntry@12")

add_executable(lr2launch launcher.cpp)
target_link_libraries(lr2launch PRIVATE kernel32 user32 gdi32)
