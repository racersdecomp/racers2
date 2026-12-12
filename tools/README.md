# tools/ - what is here and which tool to use

This is the index of `tools/`. One line per tool, grouped by the job it does. The
long-form write-ups (history, measured results, caveats) live in `notes/tooling.md`
and the per-worker notes it points to; this file only says what exists and when to
reach for it.

Conventions:

- Run from a worktree root, after `source tools/env.sh` (Git Bash). Many tools
  also take `--src`/`--build`; they default through `tools/builddir.py`
  (`$LR2_BUILD` or `build/`).
- `tools/cmp.sh` builds and compares; `tools/diff.sh 0xADDR` re-prints a
  function's diff from the last build without rebuilding.
- Every tool reads the ORIGINAL only through the read-only shared material
  (`tools/lr2paths.py`); nothing here writes into the main checkout.
- New tools: extend an existing tool (a flag, a mode, a subcommand) unless no
  existing one can take the job. If a script's job moves into another tool, the
  old name stays as a thin wrapper so briefs and notes keep working
  (`rcdiff.py` and `scorediff.py` are examples: both now call `cmpjson.py`).
- Data and config files next to the tools are listed at the end. Subdirectories
  have their own README or docstring.

## Which tool for which question

| Question | Tool |
| --- | --- |
| Did my change build and how does one function score? | `cmp.sh`, then `diff.sh 0xADDR` |
| Score one function from a scratch compile, exactly like the build | `fscore.py` |
| What KIND of difference is left (register / slot / order / shape)? | `residue_tally.py`, `triage.py`, `shapeclass.py`, `regnorm.py` |
| Why is my code different, in compile order? | `rootcause.py`, `firstdiff.py` |
| Which matched function looks like mine? | `similar.py`, `sibidiom.py` |
| What did past workers try on this function? | `fnindex.py`, `fixledger.py`, `notes/scripts/devhist.py` |
| Which source lever moves a register / slot / schedule / x87 decision? | `regpredict.py`, `slotpredict.py`, `schedwhy.py`, `x87why.py` |
| Is the diff only register choice? | `regtriage.py`, `regnorm.py` |
| Can the front end even produce this IL edit, and from what source? | `ilcorpus.py`, `ilmap.py`, `ilinv.py` |
| What does a header edit do to G10 ties? | `g10solve.py --system --plan`, `g10budget.py`, `g10predict.py` |
| Is my branch safe to land? | `precheck.sh --quick`, then `queue.sh submit` |
| Who holds this build file open? | `pdbholder.py <file>` |
| Is the build current with the tree? | `stalecheck.py`, `exefresh.py` |
| Does our code still behave like the original at runtime? | `rt.sh unit <unit>.cpp`, `rtgate.sh` |
| Is a global's data really what the original has? | `dataaudit.py`, `datacheck.py` |
| Which tests exist? | the selftest list at the end |

## Build, compare, slots

- `cmp.sh` - rebuild and compare against the original; writes `build/reccmp.json` (the main loop). Takes optional `LR2_ONLY`, `LR2_NOSLOT`, etc.
- `diff.sh` - instruction diff of one function from the LAST build, no rebuild (~3 s).
- `pbuild.py` - compile a configured NMake build dir's objects in parallel through the machine-wide object cache, then let `cmake --build` link.
- `slots.py` - machine-wide slot pool: limit heavy jobs (build / verify / runtime) across all worktrees (`run | status | clean | selftest`).
- `slots.sh` - shell entry point to `slots.py`.
- `slots_selftest.py` - selftest of the slot scheduler (`slots.py selftest`).
- `fscore.py` - THE single-function scorer: score one function from a scratch compile exactly as the full build would.
- `objscore.py` - score functions of an EXISTING object file exactly as `fscore` would.
- `counts.py` - one-command match counts of a build, every basis workers quote, headline first.
- `pesections.py` - name / size / sha1 of each PE section (proves two builds have identical code+data).
- `builddir.py` - the build directory every tool should read (`$LR2_BUILD` or `build/`).
- `env.sh` - source this to put the VC6 toolchain and the project venv on PATH.
- `fetch_toolchain.py` - install the build toolchain under `tools/` from its original public sources.
- `prebuild_libogg.py` - rebuild the prebuilt libogg objects in `third_party/xiph/ogg/prebuilt/`.
- `sdkpatch.py` - write a locally edited / trimmed copy of a DirectX 8.0 SDK base-class source into the build dir.
- `block_network.ps1` - block all network access for the legacy compiler toolchain executables under `tools\msvc600*`.
- `pdbholder.py` - who holds this file open? (a build blocked by a locked PDB).
- `gyscan.py` - decide per unit whether the ORIGINAL object was compiled with `/Gy` (function-level COMDATs).
- `gytry.sh` - build one `/Gy` variant in a private build dir and print what moves against the main build.
- `gytry_diff.py` - diff the 100% lists of two saved `cmp.sh` outputs.
- `worktree.sh` - create a private worktree and branch for one piece of work, pre-warmed for a fast first build.
- `wtclean.py` - remove finished worktrees under `../lr2-wt` (dry run by default).

## Foundation libraries

Small modules other tools import. Do not delete them because they "have no CLI".

- `lr2ann.py` - shared helpers: reccmp annotation scanning and C++ header indexing.
- `lr2paths.py` - machine-independent locations of the shared (non-git) material.
- `equiv_class.py` - difference CLASS of an `equiv.py` DIFFERENT description (shared with `precheck`).
- `progress_common.py` - shared definitions for the dashboard data generators.

## Reccmp JSON, annotations and pairing

- `cmpjson.py` - compare two reccmp JSONs: default entry-by-entry; `--strict` every field (proof a cached build equals an uncached one); `--summary [--top N]` counts and biggest drops/gains; `--by-address` scores by address only (renames allowed).
- `rcdiff.py` - thin wrapper: `cmpjson.py --summary`.
- `scorediff.py` - thin wrapper: `cmpjson.py --by-address`.
- `reccmp_fresh.py` - exit 0 when `<build>/reccmp.json` is fresh for the current sources (used by `cmp.sh`).
- `reccmp_noise.py` - known reccmp false drops: identical bytes, score below 100% only because an integer immediate equals an address.
- `reccmp_const_imm.txt` - the waiver list for `reccmp_noise.py`.
- `autostub.py` - generate `src/stubs_auto.cpp`: placeholder definitions for every symbol the build references but nothing defines.
- `staticpairs.py` - pair the anonymous "function-local static" operands of matched functions (installed into reccmp by `pysite/sitecustomize.py`).
- `initpairs.py` - pair compiler-generated functions with no source line (same hook, after `staticpairs`).
- `immrelocs.py` - reccmp hook: do not read a plain constant as an address.
- `foldsyms.py` - annotate ICF-folded library bodies from the link's PDB.
- `foldpins.py` - pin identical-code fold groups to a stable alias name.
- `foldpins_exclude.txt` - groups `foldpins.py` must leave alone.
- `icffold.py` - attribution of linker-folded functions (identical COMDAT folding, `/OPT:ICF`) for reccmp.
- `icfsurv.py` - which member of an ICF fold group survives in LINK 6.00 (predictor).
- `icfwhatif.py` - what-if for the ICF survivor: which fold groups change their kept copy when objects are added.
- `orig_sizes.csv` - original function sizes for reccmp (copied into the build by `cmp.sh`).
- `sizecheck.py` - independent full-extent test for every function reccmp reports at 100%.
- `sizecheck_known.txt` - known exceptions for `sizecheck.py`.
- `libmatch.py` - identify statically-linked library code in the exe.
- `strmcmp.py` - compare the strmbase rows of `notes/library_functions.csv` against a prebuilt `STRMBASE.LIB`.
- `richid.py` - which tool builds produced a PE file / the members of a library.

## Data, layout, symbols and names

- `dataaudit.py` - audit initial data: original bytes vs our image for every paired global; finds tables silently zero in our build.
- `dataaudit_waivers.txt` - waivers for `dataaudit.py`.
- `datacheck.py` - compare the DATA that paired functions reference, in the original and in our image.
- `datacheck_waivers.txt` - waivers for `datacheck.py`.
- `datalayout.py` - side-by-side data layout around one address: original vs our build.
- `datasection.py` - annotated globals living in a different KIND of storage than in the original.
- `shared_constants.py` - read-only data addresses the ORIGINAL references from 3+ compilation units.
- `shared_constants.txt` - its output / input table.
- `linkorder.py` - original link order of `src/` units -> `tools/link_order.txt` (read by `CMakeLists.txt`).
- `link_order.txt` - the link order table.
- `linkcheck.py` - does `link_order.txt` agree with the ORIGINAL image's data?
- `strorder.py` - string-pool order: original vs ours.
- `funcorder.py` - why is a game function not where the original has it?
- `layoutscore.py` - how far is the LAYOUT of our exe from the original's?
- `globalorder.py` - predict the `.bss` order of file-scope and class statics under renames (rule D10).
- `staticorder.py` - predict / verify the order of static objects from their decorated names (bucket shown); `obj` and `all` check it against real object offsets.
- `namecheck.py` - check candidate ORIGINAL names of `.bss` variables against the original's `.bss` order.
- `namehash.py` - c1xx's identifier hash: which LOCAL NAMES decide a function's symbol-record order.
- `hierscan.py` - class hierarchy evidence from the ORIGINAL's constructors / destructors vs our class model.
- `progmap.py` - the program map (classes, hierarchy, header homes, ownership, statics, modules) plus a structural lint.
- `orphans.py` - unreferenced constants of the original `.rdata`, per compilation unit (source archaeology).
- `unit_deps.py` - unit-level dependency graph of the original exe, for sequencing decompilation work.
- `typeaudit.py` - member types / sizes the original implies vs our PDB, per function or per field.
- `hdrfaith.py` - header faithfulness against the PS2 symbols.
- `hdrsyms.py` - which SDK / CRT headers each game unit sees, and what each adds to the front-end symbol count.
- `bitfieldscan.py` - find members that were C bit fields in the original (rule K20).
- `localstatics.py` - static-symbol references of our functions, read from the object files.
- `unitstatics.py` - can each per-unit pi static be paired BY UNIT without its own name?
- `reorder_unit.py` - put the function definitions of one `.cpp` into the original's address order, and prove nothing else changed.
- `msvcdemangle.py` - demangler for the Visual C++ 6.0 (32-bit) name decoration scheme, enough for this project.
- `coffsym.py` - minimal COFF (`.obj`) reader: external symbols defined / referenced by an object.

## Function triage and residue

- `firstdiff.py` - first divergence of one function and its class.
- `triage.py` - deterministic diff triage for the matching work; `triage.sh` is its shell entry (`0xADDR | --json | --similar-fixes | --all`).
- `triage.sh` - shell entry point to `triage.py`.
- `triage_validate.py` - measure `triage.py` against functions that workers actually fixed.
- `rootcause.py` - the root-cause map of a function's residue: the first diverging decision in COMPILE order.
- `shapeclass.py` - split a function's residue into actionable sub-classes.
- `shapescan.py` - source-shape features of the EXTRA / many-site functions, clustered.
- `diffsites.py` - split every non-exact function's diff into SITES and classify each site.
- `residue_tally.py` - rank the KINDS of difference left between our build and the original.
- `census.py` - one-command census of every non-exact game function.
- `fnindex.py` - per-function history index (`notes/fnindex.md`, `notes/progress/fnindex.json`).
- `rule.py` - look up a matching rule by ID or keyword (`rule.py <ID> | -k <kw> | --list | --selftest`).
- `rulescan.py` - flag sub-100 rows whose reccmp diff matches a SETTLED rule signature.
- `regnorm.py` - is the rest of a function's diff ONLY register / stack-slot choice or order?
- `regtriage.py` - is a function's diff against the original register-only?
- `worklist.py` - which unmatched functions have a CONCRETE reason to be opened.
- `remaining.py` - list game functions no branch has implemented yet, grouped by compilation unit.
- `tailreach.py` - every game function not at 100%, with equiv verdict, runtime-hit status and a reachability class.
- `sitehunt.py` - where the missing real inline call sites of an inline-budget row come from.
- `devscan.py` - find match-only devices in `src/` and classify their REACH (what else moves if one is removed).
- `ordercheck.py` - did a statement move carry a memory load/store across a call in a different direction than the original?

Shape scanners (one diff signature each; all read the last build, most take `[0xADDR ...]` or `--build DIR`):

- `absreads.py` - absolute-operand (global / static) read counts, original vs ours.
- `addrremat.py` - the same member address `lea r, [base + K]` evaluated more often on one side.
- `biasscan.py` - the "constant offset bias" signature: paired instructions whose displacements differ by one constant.
- `bitmerge.py` - multi-bit `test` immediates that differ between the original and our build.
- `callcmp.py` - a call result compared against a REGISTER.
- `cfgcmp.py` - control-flow shape of a function, original vs ours.
- `dupscan.py` - duplicated-block scan: non-exact functions where tail duplication may be the lever.
- `hiddenret.py` - hidden return slots written as out-pointer parameters (`hiddenret_retn.py` is its PS2/PDB helper).
- `hiddenret_retn.py` - return-count evidence for `hiddenret.py` (needs the PS2 PCDB).
- `hiddenthis.py` - hidden `this` parameters.
- `idxfold_scan.py` - sub-100 functions whose diff shows the IDX-FOLD signature.
- `kp9scan.py` - non-exact functions whose ORIGINAL shows the KP9 sign.
- `leaadd.py` - `lea rA, [rB + K]` in the original where ours has `mov` + `add`.
- `recompute.py` - pointer-based memory READS the original performs more often than ours (re-compute vs reuse).
- `zeroweb.py` - the two fx11 signatures tree-wide (zero piece / escape barrier).
- `constreg.py` - shared helper for the scanners above: functions whose ORIGINAL keeps a constant in a callee-saved register.

## Registers

Pipeline: measure -> explain -> predict -> screen. Most take `UNIT.cpp --fn 0xADDR`.

- `reglog.py` - dump c2's register allocation for one function: the LOCAL (scratch) pass and the split / spill events.
- `regprio.py` - measure the GLOBAL allocator's decisions for one function.
- `regpicks.py` - print the PICK-SCORE TERMS of the global colouring, pop by pop.
- `regsplit.py` - where and why c2 splits live ranges in one function, by source line.
- `regpredict.py` - which SOURCE-LEVEL event moves a scratch-register choice?
- `regwhatif.py` - what change in the GLOBAL allocator's inputs gives the original's registers?
- `regwhy.py` - explain a callee-saved register difference with the VC6 colour model (static estimator).
- `regscreen.py` - sensitivity screen: which source freedoms reach register choice with instructions unchanged (`run | table | hits`).
- `regscreen_edits.py` - deterministic source edits for register residue: naming, distance, width; singles and PAIRS.
- `regscreen_il.py` - inverse search on the back end's INPUT: any IL edit of a kind a source change could produce that makes c2 emit the original's bytes.
- `localwhy.py` - explain a LOCAL-pass (scratch round-robin) register difference; `localwhy_sim.py` is its simulation / verdict part.
- `localwhatif.py` - which LOCAL-pass events give the original's registers?
- `prefcat.py` - which source constructs create register PREFERENCES in the global allocator.
- `prilever.py` - given a register-priority GAP, the cheapest source lever that closes it.
- `refprobe.py` - which SOURCE construct adds / removes a COUNTED reference in the global colouring.
- `pickwhy.py` - explain one pop's pick decision, or find which pick gives a wanted register.
- `benpredict.py` - which source sites can bring a split piece's BENEFIT to a wanted value.

## Scheduler

- `schedwhy.py` - explain a scheduler order difference: which dependence edge or priority tie put an instruction where the original has it (`0xADDR | --list | --batch | --selftest`).
- `schedlog.py` - MEASURE c2's instruction scheduler for one function: events, edges, priorities.
- `schedsim.py` - replay of c2's list scheduler on the nodes/edges `schedlog.py` logged; drop/force edges as a what-if.
- `schedinv.py` - INVERSE replay of c2's list scheduler: from the original's order back to the decisions.
- `schedalias.py` - ALIAS-RELATION what-if on the scheduler log and replay (may-alias answers, edge kinds).
- `ilsched.py` - IL edit -> SCHEDULER INPUT -> issue order, measured pair by pair.
- `aliasfield.py` - dump c2's per-base alias FIELD triples for one function and flag field-31 collisions.
- `aliaswhy.py` - which c2 may-alias queries answer yes for a unit / function, and why.
- `escwhy.py` - why does an address-taken local escape in c2?
- `schedprobe.cpp` - probe source for the scheduler tools.
- `schedalias_probe.cpp` - probe source for `schedalias.py`.
- `schedwhy_flipmem.json` - cached flip experiment for `schedwhy.py`.

## x87, floating point, operand order and ties

- `x87census.py` - sort the x87 residue of functions into concrete mechanisms.
- `x87why.py` - one verdict per x87 residue site: which settled rule explains it and what the lever is.
- `fporder.py` - x87 expression audit: does our function compute the same FP expressions, in the same association, as the original?
- `fpunit.py` - compile one unit (scratch, exact flags) and report score + FP events per function.
- `fpres.py` - log c2's x87 RESIDENCY decisions (which float variables live on the x87 stack) for one function.
- `fpforce.py` - x87 residency what-if: force the residency test to reject/accept the K-th candidate, then score.
- `fpzero.py` - sign-of-zero audit (`0.0f - x`, `x + 0.0f`, `0.0f * x` vs `fchs` / dropped term).
- `fpfold.py` - list functions whose float CONSTANT arithmetic differs from the original's.
- `deadfst.py` - rule X61 scanner: x87 stores to a stack slot nothing reads afterwards.
- `lensqstore.py` - rule X65 scanner: the LENGTH-SQUARED PIECE STORE (DEAD-FST-STOREBACK).
- `fanout.py` - find x87 fan-out copies the original has and ours lacks.
- `defuse.py` - find x87 store+reload vs kept-on-stack differences.
- `tiepredict.py` - how c2 orders the operands of commutative operations in a unit, and which orders are decided by a NUMBERING TIE.
- `tiepredict_dbg.c` - small C debug helper for `tiepredict.py`.
- `tiekey.py` - on a register-only row: is the wrong register a TIE (statement order can fix it) or not?
- `tiescan.py` - every exact priority tie in c2's global colouring of every function of a unit.
- `tieshift.py` - which id SHIFT flips an x87 operand-order hash tie.
- `tieflip.py` - flip one operand-order tie and score.
- `tieedits.py` - which SOURCE EDITS flip an x87 / int operand-order tie, predicted without a build.
- `fxorder.py` - x87 operand order as a prediction.
- `imulorder.py` - which hash-decided operand compare is behind an INT (or any) commutative operand-order diff, and which id shift flips it.
- `x16ids.py` - X16-PUSH-FORM census: resident-first vs memory-first order of a commutative x87 op.
- `x16scan.py` - list X16-PUSH-FORM sites in every non-exact function.
- `poolsweep.py` - is a function's operand-order residue an ABSOLUTE-ID tie?
- `paritysolve.py` - joint temp-parity solver for the X16 operand-order compares of one function (`dag | sites | measure`).
- `namehash.py` - see "Data, layout, symbols".
- `pushmodel.py` - c2's callee-saved push / pop placement pass as an exact machine, measured.
- `knot.py` - large "knot" functions: region map, JOINT forced-decision set, decomposition on the saved c2replay set (`map | solve | prune`).
- `fepredict.py` - the VC6 front end model as a predictor: which SOURCE change gives which IL change.
- `feprobe.py` - compile a small C++ probe through the front end only and print each function's IL compactly.
- `ivanchor.py` - which induction pointer c2 keeps in each loop of a function.
- `ivorder.py` - flag loops whose PREHEADER setup order differs between the original and ours.
- `srorder.py` - store / reload order of a function.
- `rrsweep.py` - run the local-pass cursor-shift trial over non-exact rows and rank the hits.

## Stack slots and frames

- `slotlib.py` - shared helpers on top of `slotorder.py` (library of `slotwhy` / `slotcensus` / `slotmember`; `--selftest` checks the frame reader).
- `slotorder.py` - stack-slot assignment: measure and replay the frame model; `--solve` asks for a reference change, `--all` checks every function.
- `slotwhy.py` - explain one function's stack-slot difference.
- `slotcensus.py` - which non-matching functions differ in STACK SLOTS, and does a frame lever solve them.
- `slotmember.py` - the ORIGINAL's slot membership in terms of OUR objects.
- `slotpredict.py` - reverse map for the frame solver: which ORDINARY source edit gives the reference change `slotorder --solve` asks for.
- `slotsweep.py` - join `slotorder --solve` over the slot rows of `notes/residue_tally.tsv`.
- `framescan.py` - list non-exact functions whose stack FRAME differs from the original's.
- `framecensus.py` - functions whose FRAME KIND (ebp frame vs FPO / esp frame) differs, grouped by file and likely cause.
- `framereal.py` - which "frame" rows have REAL stack-slot differences (rule FRS-1).
- `keptdead.py` - what the ORIGINAL keeps and our build deletes: dead frame slots and dead counters.
- `deadhome.py` - find DEAD HOME STORES: a register stored to a stack slot nothing else references.
- `joinreload.py` - find functions whose ORIGINAL stores a stack slot and reloads it straight away.
- `reloadscan.py` - which functions below 100% differ by a RE-READ.
- `reloadcensus.py` - candidate list for rule CSE-BASE (library used by `reloadscan.py`).
- `narrowscan.py` - candidates for the NARROW-USES and STORE-FWD-KILL rules.

## Inlining

- `inlprobe.py` - measure an inline decision's budget / share, per call and header.
- `inlsites.py` - where did the ORIGINAL expand / call small inline helpers? (orig vs ours, per helper).
- `inlinescan.py` - call sites one binary has and the other has not, per callee.
- `inlinecheck.py` - check the inline sites of one function.
- `inlclone.py` - hand-written copies of existing inline helpers (for the inliner budget).
- `titrate.py` - inline-threshold titration: at which k does an inline decision flip?

## IL, c2 and back-end research

The `c2replay*` family works on saved front-end output so the back end can be studied without recompiling.

- `c2replay.py` - run the VC6 back end (c2.dll) on its own on saved front-end output (`notes/c2replay.md`).
- `c2replay_il.py` - static decoder / editor of the front end's intermediate files (library used by `c2replay.py`).
- `c2replay_force.py` - override single decisions of c2's register allocator while it compiles a saved set.
- `c2replay_mut.py` - single deterministic edits of a saved set of intermediate files, then c2 alone.
- `c2replay_blk.py` - instruction / block order of one function at the tail-duplication pass.
- `c2replay_jo.py` - one function's instruction list at EVERY jump-optimiser pass and every cross-jump attempt.
- `c2replay_rows.py` - for a list of functions: is there ONE forced allocator decision that gives the original bytes?
- `c2replay_pairs.py` - forced PAIRS of allocator decisions, from the single-decision table of `c2replay_rows.py`.
- `c2replay_table.py` - the mutation table: every mutation kind of `c2replay_mut.py` on a list of functions.
- `c2replay_trace.py` - ground truth for the intermediate-file format: which bytes c2 reads as what.
- `c2trace.py` - find WHERE the back end makes a code-generation decision.
- `c2hits.py` - which c2.dll functions run a different number of times for two source variants.
- `c2forcepop.py` - global-colouring what-ifs on a c2replay set.
- `c2freewalk.py` - model of c2's constant free walk.
- `c2idlifo.py` - verify on a `c2forcepop ids` log that every REUSE takes the most recently FREEd record.
- `c2tiescan.py` - find register-allocation pops decided by a RANGE-ID TIE, and score flipping them.
- `ilcorpus.py` - which IL edits can the front end produce, and from which SOURCE edits?
- `ilcorpus_map.json` - data for `ilcorpus.py`.
- `ilcost.py` - exact front-end IL size (the inliner's `F.size`) and code digest per function.
- `ildec.py` - DECISION DISTANCE of a c2 replay without a source compile.
- `ildiff.py` - canonical form, distance and explanation of the difference between two front-end outputs of one function.
- `ilgens.py` - every available small SOURCE edit of one function, in one representation.
- `ilinv.py` - stage 2: find a SOURCE variant whose front-end output equals a target IL.
- `ilmap.py` - reverse search: given a function and its target IL, generate SOURCE spellings aimed at each winning IL edit.
- `ilmeasure.py` - compile one unit text through the c2replay capture and read the IL + code bytes of chosen functions.
- `ilmerge_live.py` - liveness-checked local merge for `ilsolve.py`.
- `ilrekey.py` - give the symbols an IL edit created the keys the front end would have given them.
- `ilreorder.py` - move one of c2's post-inline IL records before/after another, re-run c2, score.
- `ilsolve.py` - stage 1 of the compiler-based solver: BACKEND SEARCH over IL edits.
- `ilsweep.py` - sweep of the IL statement-move search over many functions, with a legality filter.
- `ilk_window.py` - ILK-1 packet lister for statement-move IL wins.
- `iltools_selftest.py` - run the quick selftests of the compiler-research tool family.
- `decdist.py` - score source variants by LOCAL-pass DECISION DISTANCE instead of bytes.
- `decsweep.py` - decision-distance pass over the rows of an `unnamesweep` run.
- `nbsweep.py` - N_b lever sweep: name / un-name the values of a call, per-call-site singleton accessors, pointer walks.
- `scopesweep.py` - declaration-SCOPE variants of one function, scored with `fscore.py`.
- `ctxsweep.py` - context sweep: shift a unit's symbol count by k at one POSITION and score EVERY function.
- `sx.py` - micro-benchmark harness on top of the permuter's scratch compile + exact scorer.

## G10, header system and symbol counts

- `g10solve.py` - G10 edit search with per-gap symbol numbers; `--system` hands the header system to `g10system.py`.
- `g10system.py` - the G10 headers as a SYSTEM: classes, observed table, and what a planned header change does (`--plan`, `--diff`).
- `g10predict.py` - file-context ties (rule G10) measured, predicted and solved for one unit.
- `g10budget.py` - BEFORE a header edit: which symbol-count changes are free and which functions a given change puts at risk.
- `g10hdr.py` - before landing a HEADER change: which functions in other units it disturbs.
- `g10regress.py` - regression set for the G10 header-system predictor.
- `g10watch.py` - state of the G10 / S watch list between two reccmp JSONs.
- `g10watch.txt` - the watch list.
- `s10system.py` - the SECOND header-count system: the unit-wide `$S<n>` counter (rule D35).
- `symsens.py` - symbol-count sensitivity (rule G10) of functions, by measurement.
- `symsweep.py` - symbol-count sweep: does adding k dead locals at the top of a function change its score?
- `unnamegen.py` - variant generator for rule LP4: un-name (or name) block-local values.
- `unnamesweep.py` - run `unnamegen.py`'s variants over every non-exact function.
- `g10_classes.tsv`, `g10_observed.tsv`, `g10_pads.tsv`, `g10_regress.tsv`, `g10_scan.tsv`, `g10_tables.tsv` - the G10 tables (see `notes/vc6_g10.md`).
- `s10_obs.tsv`, `s10_regress.tsv`, `s10_scan.tsv`, `s10_spad.tsv` - the S10 tables (see `notes/header_system.md`).

## Variant search, permuter and last mile

- `perm.sh` - permuter for the match-% tail; see `notes/permuter.md`.
- `lastmile.py` - turn near-misses (>= 95%) into exact matches by a targeted, class-driven variant search.
- `lastmile_auto.sh` - unattended last-mile pass on a shipped commit (started by `shipwatch.py` when configured).
- `fsearch.py` - per-function source-lever search: one lever at a time, scored exactly as the build.
- `duparm.py` - DUP-ARM variants: write the else arm of `if (A && B) {T} else {E}` twice.
- `test_duparm.py` - text-level unit tests for `duparm.py` (no compiler).
- `prisweep.py` - systematic DUP-ARM / DUP-TAIL lead finder: force round-1 priorities in the REAL c2.
- `idiomscan.py` - signature detector for repeatable source idioms.
- `sibidiom.py` - sibling-idiom finder: exact functions whose ORIGINAL listing contains the same idiom.
- `similar.py` - find matched functions that look like a given original function.
- `fixhistory.py` - mine git history for small source edits that produced a byte-matching function.
- `fixledger.py` - structured dataset of matching fixes (by-product of landing) + lookup of similar past fixes.
- `scratchswap.py` - list functions whose FIRST real residue is a scratch-register name swap.
- `unwrapscan.py` - call the forwarded function directly instead of through a one-line forwarding inline.
- `preevscan.py` - rule INLINE-ARG-PREEVAL: calls reached through an inline function pre-assign arguments before the push sequence; counts pre-evaluated argument values in the original and in ours.
- `lit2_probe.py` - compile a template with substituted literals / flags and show the result per function.

## Merge queue, land, ship, precheck and lint

- `queue.sh` - merge queue entry (`submit | status | run | retry | cancel`); see `mergequeue.py`.
- `mergequeue.py` - the merge queue itself: submit finished branches, land them with gates.
- `queue_selftest.py` - selftest for the merge-queue tooling.
- `land.py` - land a worker branch on `integration` when it merges cleanly and does not regress.
- `land.sh` - shell entry point to `land.py`.
- `ship.py` - the coordinator's verify step as one command (serialised through the `verify` slot pool).
- `ship.sh` - shell entry point to `ship.py`.
- `shipwatch.py` - ship sidecar + auto-retry for the merge queue, unattended.
- `shipwatch.sh` - shell entry point to `shipwatch.py`.
- `postship.py` - post-ship hook: everything done by hand after a verified ship, except the upload.
- `precheck.py` - pre-report gate for workers and integrators (run through `precheck.sh`).
- `precheck.sh` - shell entry point to `precheck.py`; `--quick` is the usual gate.
- `lintgate.py` - gate `reccmp-decomplint` on the ERROR COUNT, not its exit status.
- `lint_baseline.txt` - the accepted lint count / list.
- `regression_gate_selftest.py` - selftest for precheck check `e` (the regression gate).
- `expected_drops.py` - expected drops of a correct-over-percent change.
- `expected_drops/` - per-worker expected-drop tables (`*.tsv`).
- `artifactcheck.py` - refuse branches whose HISTORY carries build artifacts or binary blobs.
- `tagdb.py` - worker tag allocation: give a prefix, get the next free number.
- `handback.py` - the coordinator's per-worker bookkeeping in one command.
- `headless.py` - run pool workers as full headless sessions instead of Agent-tool subagents.
- `brief_header.txt` - the standard brief header text used by `handback.py`.
- `speclint.py` - lint for the clean-room spec set (`docs/spec/`).

## Runtime harness

- `rt.sh` - runtime check of our functions inside the original game (lr2hook harness); see `rt.py`.
- `rt.py` - implementation of the runtime harness (`run | unit | scenario | visual | play | ...`).
- `rtgate.py` / `rtgate.sh` - runtime regression gate: original with all hooks + our standalone exe must behave as the original.
- `rtgate_baseline.json` - the gate's baseline.
- `rtstate.py` - game-state traces for the harness, and their diff.
- `rtvisual.py` - screenshots, visual diff and visual bisect for the harness.
- `rt_dis.py` - disassemble `lr2hook.dll` at a VA, or a game function by name.
- `rt_constaudit.py` - audit the hook table's data redirects.
- `hook_gen.py` - generate the `lr2hook.dll` patch table and run the static self-check.
- `hook_build.sh` - build the runtime harness (`lr2hook.dll` + `lr2launch.exe`).
- `hook_check_unredirected.py` - independent cross-check of `hook_gen.py`: absolute references the table does not redirect.
- `sb.py` - standalone build runtime: run OUR exe with the original nowhere in the process.
- `sbinv.py` - static inventory of the standalone exe: what a run of it needs that the hook harness hid.
- `netpair.sh` - two instances of the original + our hooks: one hosts a DirectPlay8 network game, the other joins.
- `exefresh.py` - is `build/LEGORacers2.exe` built from the sources now in this tree?
- `stalecheck.py` - staleness check for the pair `build/reccmp.json` + `build/LEGORacers2.exe` (+ `.map`).

## PS2 names and renames

- `ps2rename.py` - class-aware, overload-aware renamer: placeholder methods -> PS2 names.
- `ps2rename_batch.sh` - one-command rename batch: apply + build (fixing call sites) + score gate.
- `ps2rename_try.sh` - try a selector batch; PASS commits, FAIL reverts `src`.
- `rename_apply.py` - apply the naming pass's renames mechanically across `src`.
- `rename_scope.py` - name-lookup check for `rename_apply.py`.
- `rename_callcmp.py` - compare two builds of the same source before and after a rename pass.
- `rename_applied.tsv`, `rename_hold.txt` - rename bookkeeping.
- `ps2/` - PS2 oracle tools (`dossier.py`, `pcdb.py`, ...); see the directory README.

## Progress, dashboard and docs

- `progress_data.py` - build the JSON files behind the progress dashboard.
- `progress_extra.py` - extra dashboard datasets: exe_score, causes, checks, names, endgame, layout.
- `progress_forecast.py` - projected finish dates (`notes/progress/forecast.json`).
- `progress_history.py` - the dashboard's time-series and verification datasets.
- `progress_plan.py` - dashboard datasets for the plan view (`roadmap.json`, `similarity.json`).
- `progress_treemap.py` - dashboard dataset for the code treemap (one row per game function).
- `exe_score.py` - whole-exe scoreboard: the numbers the function headline does not cover.
- `headline_audit.py` - recount "game functions byte-identical" without reccmp's scoring.
- `stylecensus.py` - measured source-style census of the matched corpus, per unit, with deviations.
- `stylecensus_tested.tsv` - data for `stylecensus.py`.
- `switchcensus.py` - switch jump-table census: original vs ours.
- `tokenstats.py` - token / waste review for this project's Claude Code transcripts.

## Original exe and Ghidra utilities

- `x86dis.py` - quick disassembly helpers for the exe (`func 0xADDR`, `xref 0xADDR`).
- `ghidra_fn.sh` - print the Ghidra pseudo-C of one original function.
- `ghidra_sync.sh` - import our names / types / signatures into Ghidra.
- `gtc.py` - GAMEDATA.GTC extractor.
- `mkres.py` - copy the resources of the installed original exe into a Win32 `.res` for our link.

## Selftests

Each of these tests one tool; run it after changing that tool.

- `headless_selftest.py` - dependency-aware launches (`headless.py launch --after`, `mergequeue.py --after`).
- `queue_selftest.py` - merge-queue tooling (land gating, runner controls, auto-retry, ship dedupe).
- `slots_selftest.py` - slot scheduler.
- `regression_gate_selftest.py` - precheck check `e`.
- `iltools_selftest.py` - the compiler-research IL tool family.
- `objlink_selftest.py` - hard-linked object-cache restores (`pbuild.py LR2_OBJLINK`).
- `test_duparm.py` - `duparm.py` (no compiler).
- Many tools also have `--selftest` (`reglog`, `slotorder`, `slotlib`, `schedwhy`, `schedalias`, `g10predict`, `diffsites`, ...): prefer it over a hand-written invocation.

## Data and config files in this directory

- `link_order.txt` - unit link order (see `linkorder.py`).
- `orig_sizes.csv` - original function sizes for reccmp.
- `stub_addresses.txt` - addresses for generated stubs (`autostub.py`).
- `equiv_known.txt` - known equivalence verdicts for `equiv.py` / `precheck`.
- `reccmp_const_imm.txt` - reccmp false-drop waivers.
- `dataaudit_waivers.txt`, `datacheck_waivers.txt` - data-check waivers.
- `sizecheck_known.txt` - `sizecheck.py` exceptions.
- `lint_baseline.txt` - lint gate baseline.
- `foldpins_exclude.txt` - fold groups `foldpins.py` leaves alone.
- `shared_constants.txt` - `shared_constants.py` output.
- `g10watch.txt` - G10 watch list.
- `g10_*.tsv`, `s10_*.tsv` - header-system tables.
- `schedwhy_flipmem.json`, `ilcorpus_map.json` - caches for their tools.
- `rename_applied.tsv`, `rename_hold.txt`, `repair_ledger.tsv` - bookkeeping.
- `rtgate_baseline.json` - runtime gate baseline.
- `toolchain.sha256` - toolchain checksums.
- `schedprobe.cpp`, `schedalias_probe.cpp`, `tiepredict_dbg.c` - probe sources for their tools.
