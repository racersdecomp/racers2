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
