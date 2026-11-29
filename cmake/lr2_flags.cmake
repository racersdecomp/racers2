# Optimisation flags of every compiled source: ONE definition, included by CMakeLists.txt (the reccmp exe) and
# hook/CMakeLists.txt (the runtime-test DLL). Single-unit tools (fscore, fsearch, c2replay, ctxsweep, tiepredict, ...)
# read the resulting command line from the build directory's flags.make, so they follow this file too.
#
# /O2 (= /Ogityb1 /Gs /Gf /Gy): the original was built with function-level COMDATs and linked /OPT:REF /OPT:ICF
# (notes/workers/lay5.md, layout_plan.md 1.4-1.5). Evidence in the original image: a COMDAT (vector constructor
# iterator, 0x401020) sits between the first unit's initialisers; no unreferenced game function survives; string
# literals are pooled program-wide in writable .data (/Gf, not /GF). It replaces "/Ox /Gf" (/O2 minus /Gy), whose
# out-of-line functions share one .text section per object and so can neither be ordered, dropped nor folded.
set(LR2_GAME_COPT "/O2")
# Experiments: -DLR2_OPT_OVERRIDE="-Ox -Gf" (dash form from Git Bash: /O2 on a bash command line becomes a path).
set(LR2_OPT_OVERRIDE "" CACHE STRING "Replaces the optimisation flags of cmake/lr2_flags.cmake (experiments only)")
# The old cache entry (LR2_COPT, default "/Ox /Gf") would otherwise linger in existing build directories unread.
unset(LR2_COPT CACHE)
if(LR2_OPT_OVERRIDE)
  set(LR2_OPT "${LR2_OPT_OVERRIDE}")
else()
  set(LR2_OPT "${LR2_GAME_COPT}")
endif()

# Game units the original built WITHOUT /Gy (sib3, 2026-11-29, MEASURED): their out-of-line functions are not COMDATs,
# so LINK's ICF cannot fold them with an identical extern body elsewhere. Evidence: the original keeps these identical
# pairs apart, and building the listed units with "/Ox /Gf" (= /O2 minus /Gy) reproduces that (5761 -> 5767 exact):
# 0x5084b0 sGridCell ctor vs 0x40b840 (collisiongrid), 0x4f2590 vs 0x4ab600 (commentaryplayer), 0x4f9100 scShape ctor
# vs 0x4a1ed0 (hullgeom). Counter-evidence rule: a unit whose original shares ONE out-of-line function between two
# extern members (two vtable slots -> one address) had /Gy (unk53648c.cpp: its vtable drops 46 -> 38 without /Gy).
# Only CMakeLists.txt (the reccmp exe) applies the list; the hook DLL builds everything with LR2_OPT.
# fx8 (2026-11-29, notes/layout_rules.md section 10): these are the only three extern / extern identical pairs the
# image keeps apart; every other kept-apart pair is extern vs inline (LINK folds only inside one kind). The other side
# of each pair is the COMDAT one (pausescreen instead of collisiongrid: order steps 179 -> 200, ICF survivors in the
# right unit 43 -> 34). tools/gyscan.py lists the evidence per unit; tools/gytry.sh "<list>" builds and scores a variant.
set(LR2_NOGY_SOURCES "collisiongrid.cpp;commentaryplayer.cpp;hullgeom.cpp")
# Experiments (fx8): the environment variable LR2_NOGY replaces the list for one configure ("none" = every unit /Gy,
# otherwise a ;-separated list of source names). Use it with a private LR2_BUILD directory.
if(DEFINED ENV{LR2_NOGY})
  if("$ENV{LR2_NOGY}" STREQUAL "none")
    set(LR2_NOGY_SOURCES "")
  else()
    set(LR2_NOGY_SOURCES "$ENV{LR2_NOGY}")
  endif()
  message(STATUS "LR2_NOGY override: no /Gy for [${LR2_NOGY_SOURCES}]")
endif()

# Extra cl options per game unit (flg1, 2026-11-29): entries "<source name>:<option>[,<option>...]", appended after
# the config flags (a later cl option overrides the /O2 default). Applied by CMakeLists.txt (the reccmp exe) and
# hook/CMakeLists.txt (runtime-test DLL). Evidence per entry: notes/workers/flg1.md.
# textparse.cpp (PS2 "Ascii Parser.cpp") /Ow: 0x45de20 84.55 -> 92.73, the only function of the tree that moves
# (full build, 5790 functions); /Op, /Oa, /Ob2 do not give it (flg1 scan of 137 units).
set(LR2_UNIT_OPTS "textparse.cpp:/Ow")
# Experiments: the environment variable LR2_UNITOPTS replaces the list for one configure ("none" = empty).
if(DEFINED ENV{LR2_UNITOPTS})
  if("$ENV{LR2_UNITOPTS}" STREQUAL "none")
    set(LR2_UNIT_OPTS "")
  else()
    set(LR2_UNIT_OPTS "$ENV{LR2_UNITOPTS}")
  endif()
  message(STATUS "LR2_UNITOPTS override: [${LR2_UNIT_OPTS}]")
endif()
# lr2_apply_unit_opts(<target>): adds each entry's options to the target's sources of that name.
function(lr2_apply_unit_opts tgt)
  get_target_property(srcs ${tgt} SOURCES)
  foreach(e ${LR2_UNIT_OPTS})
    string(FIND "${e}" ":" p)
    string(SUBSTRING "${e}" 0 ${p} unit)
    math(EXPR p "${p} + 1")
    string(SUBSTRING "${e}" ${p} -1 opts)
    string(REPLACE "," ";" opts "${opts}")
    foreach(f ${srcs})
      get_filename_component(n "${f}" NAME)
      if(n STREQUAL unit)
        set_property(SOURCE "${f}" APPEND PROPERTY COMPILE_OPTIONS ${opts})
      endif()
    endforeach()
  endforeach()
endfunction()
