# Building and comparing

> **Internal page** (decompilation material): not for clean-side readers. See [internal/README.md](../README.md).

This page describes how the source tree becomes an executable, and how that executable is compared
with the original. The commands are the project's (`tools/`). The ideas carry over to any project
that uses [reccmp](https://github.com/isledecomp/reccmp).

## Build

- **Generator.** CMake writes NMake makefiles. The configuration is `RelWithDebInfo`, which the
  top-level `CMakeLists.txt` maps to `/O2 /Z7 /DNDEBUG` (one definition in `cmake/lr2_flags.cmake`, shared with the hook build;
  `/O2` includes `/Gy`, see [COMDAT folding](#comdat-folding)). The base flags are `/W3 /DWIN32 /D_WINDOWS`, the CRT is the
  static multithreaded one, and the link uses `/incremental:no /debug /OPT:REF /OPT:ICF /MAP`.
  CMake's own default flags are overwritten so none of them leak in.
- **Sources.** Every `src/*.cpp` is built, plus the vendored Xiph C files and the DirectShow base
  class files at the end of the link line, in the original link order (see
  [compiler.md](compiler.md)). Three strmbase files that live in `src/` get `/GX`.
- **Entry point.** `tools/cmp.sh` sets up the environment (`tools/env.sh` puts the VC6 directory and
  the project's Python venv on `PATH`), configures, builds, generates stubs (below) and runs reccmp.
  `tools/cmp.sh 0xADDR` prints the instruction diff of one function instead of the summary.
- **Parallel compile.** VC6 has no `/MP`, and NMake runs one job at a time. `tools/pbuild.py` runs
  the generated per-object NMake rule for many objects at once (biggest sources first, with a
  private `TEMP` per thread), then lets CMake link.
  - The parallel build was checked against a sequential one: all 5,002 reccmp entries are identical,
    the `.text` and `.data` hashes are identical, and the whole executables differ in 7 bytes (the
    PE and debug-directory timestamps, and the PDB path).
- **Object cache.** A machine-wide, content-addressed cache of `.obj` files is keyed by:
  - the compiler identity (hashes of `cl.exe`, `c1`, `c1xx`, `c2` and `mspdb60.dll`);
  - the normalised command line;
  - the preprocessed text of the source file.

  A first-level key built from the command line plus the include-file names avoids running the
  preprocessor on a hit. It works because of a detail of `/Z7`: an object embeds the source path and
  every header path. The cache therefore compiles with paths *relative to the build directory*, so
  objects do not depend on the checkout's location. Restoring every object from a cache filled in a
  differently named checkout gave identical reccmp results for all 5,010 entries.

  Restores are NTFS hard links, not copies (`LR2_OBJLINK=0` copies instead). A linked object *is*
  the cache file, which brings two hazards, both handled in `tools/pbuild.py`:
  - **In-place writes.** VC6 `cl /Fo` rewrites an existing object in place, which would write through
    the link into the cache for every worktree. Cache files are therefore read-only (the attribute is
    shared by all links, so a stray in-place writer fails with C1083 instead), and every build-dir
    writer removes the object before writing.
  - **Shared mtime.** All links share one timestamp. A restore in one worktree touches the file in all
    the others, so an object can look newer than a source just edited there. A linked object that NMake
    calls up to date is checked against the cache manifest: the worktree's current sources and headers
    must still select that same cache file.

  `tools/objlink_selftest.py` checks all three (the guard, the mtime case and a full build with a
  recompile of a linked object; no cache file may change). Disk: a worktree's build directory drops
  from about 75 MB to about 7 MB of private data. Restore time is unchanged, about 1.6 s.

## Annotations

reccmp pairs our functions and data with the original's through comments in the source:

```cpp
// FUNCTION: LEGORACERS2 0x4e7bb0
unsigned char* FUN_004e7bb0(unsigned char* src, unsigned char* dst, int p_hasHeader)
```

| annotation | meaning |
|---|---|
| `// FUNCTION: LEGORACERS2 0x...` | a function we claim corresponds to this original address; it is scored |
| `// STUB: LEGORACERS2 0x...` | a placeholder for that function; it is paired, not scored |
| `// SYNTHETIC: LEGORACERS2 0x...` | a compiler-generated function (scalar deleting destructor, etc.) |
| `// LIBRARY: LEGORACERS2 0x...` | statically linked library code, not reconstructed |
| `// GLOBAL: LEGORACERS2 0x...` | a global variable at this address |
| `// VTABLE: LEGORACERS2 0x...` | the vtable of the class declared below |

Pitfalls found the hard way:

- An annotation separated from its definition by another comment is silently ignored.
- A `// GLOBAL:` on a function-local static is never paired, because VC6 with `/Z7` emits a PDB
  symbol only for the static's guard flag, not for the object itself.
- Globals whose initialiser is a constructor call are not paired by name either.

`tools/precheck.sh` checks for these and other problems.

## Scores

reccmp disassembles both versions of each paired function, replaces addresses with symbolic names
where it can resolve them, and reports a similarity ratio from an instruction diff.

- **100%**: the instructions are identical after that normalisation. This is the project's definition
  of "matched".
- **Effective match**: reccmp's label for a diff that consists only of register renaming. The
  project does not count it as matched, because it is not byte-identical. reccmp's own issue tracker
  records a case where an effective match hid a moved call.
- **Below 100%**: the diff is the work list. Some diffs are not code at all: two functions the linker
  folded into one body, a constant pool entry named in one build and not the other, or a
  function-local static that cannot be named. The [codegen guide](vc6-codegen.md) explains how to
  tell these from real shape differences.

Because reccmp compares functions one by one, a function's score does not depend on where it lands
in our image. Data layout can still leak into scores: an operand that points past the end of an
empty placeholder object aliases whatever global follows it in *our* `.bss`. The project's rule is to
fix the placeholder, not to shuffle the layout.

### How the byte-identical count is verified

reccmp has no size for an *original* function, so it reads the original over the length of *our*
function (bounded by the next annotated entity), and it stops disassembling at the first `int3`.
A function that is only a prefix of the original, or whose original continues after an `int3`, can
therefore score 100%. `tools/sizecheck.py` (run by `tools/precheck.sh` and `tools/ship.py`) does not
rely on that window. For every function reccmp reports at 100% it measures the original's true
extent (distance to the next function start, trailing `0x90`/`0xCC` padding trimmed), walks our code
with a disassembler comparing the original's bytes over the same length (absolute address operands
and external call targets masked, internal branches compared as offsets), and compares everything
after that (jump tables, tails) with function-internal dwords turned into offsets. A function counts
as byte-identical only if the two extents have the same length and every compared byte agrees; a new
failure fails the gate, and known ones are listed in `tools/sizecheck_known.txt`. Two causes of
disagreement are not code differences: Ghidra sometimes splits one function in two (the piece
after the split has no callers), and the CRT is linked from our libc rather than the original's.

### COMDAT folding

The original was compiled with `/O2`, which includes `/Gy` (every function is a COMDAT), and linked
with identical-COMDAT folding. Game code is built the same way (`cmake/lr2_flags.cmake`, worker lay5;
before that it was `/Ox /Gf`, which is `/O2` minus `/Gy`). The evidence, from the original's bytes:

- Inline, template and compiler-generated functions are folded across classes: `0x403910`
  (`xor eax, eax; ret`) fills 731 vtable slots, several of them in one vtable, so it cannot be one
  source function; `0x4038d0` (`ret`), `0x409190` (every empty constructor) and others are the same.
- Out-of-line functions are folded too, across units: `0x43e710`/`0x446640` (mech.cpp and
  bergai.cpp), `0x46d6f0`/`0x46ead0` (worldrain.cpp and worldsnow.cpp), `0x4983b0` (bonusmars.cpp and
  bonusxalax.cpp), `0x485f90`, `0x48e020`, and the Xiph static `ilog2`/`ilog` copies. Xiph code calls
  the game's `ret` at `0x479030` (17 call sites in 0x503000-0x517000).
- The original has no unreferenced game functions (the gaps are jump tables), which `/OPT:REF` only
  gives at function level, with `/Gy`. With `/Ox /Gf` our import table had 9 imports the original
  lacks (code that `/OPT:REF` cannot drop without `/Gy`); with `/O2` it has none, and `.text` is
  +6 KB instead of +34 KB.
- The exe has no debug directory, so it was linked without `/debug`, where LINK 6.00 defaults to
  `/OPT:REF`, which implies `/OPT:ICF`.

Byte-identical functions the original keeps apart are explained by the rules below:
`0x458fc0`/`0x459160` call a static function (rule 3), the two Xiph `_ilog` copies are one extern and one
static (rule 1), the 200 one-byte `ret` thunks of function-local statics are `$E` thunks (rule 2), and
pairs like `0x49a730`/`0x4c8150` have one inline (pick-any) side and one out-of-line side (rule 1).

Measured with LINK 6.00.8447 on small test objects: `/OPT:REF` (or `/OPT:ICF`) folds identical COMDAT
functions, within one object or across objects (also `.lib` members, and `extern "C"` with C++), with
three exceptions:

1. Folding happens only within one kind: external `/Gy` functions fold with each other, static ones
   with each other, and inline (pick-any) ones with each other.
2. The `$E` atexit thunks are never folded.
3. A function with a relocation to a static or internal symbol (a static function, a static or
   namespace-scope `const` variable) is never folded.

Folding is transitive: two callers fold once their callees have folded. `/ORDER` and `/Z7` do not
block folding. The copy that is kept is the one from the **second** object, in link order, that
contains the function. `/debug` turns both options off unless they are given. cl 12.00 has no `/Gy-`
(it reads it as `/Gy` plus an unknown option). The code is the same with `/O2` and `/Ox /Gf`; only
placement and folding differ.

Switching from `/Ox /Gf` to `/O2` cost 23 functions at 100% (4987 to 4964). All of them are source
items: functions our build leaves unreferenced (non-virtual where the original's vtable has them),
or pairs we fold that the original keeps apart (one side should have another kind). See
`tools/expected_drops/lay5.tsv`.

reccmp pairs one original address with one recomp address. After folding, only the kept copy has
source lines in the PDB, so an annotation on a copy that was folded away resolves to nothing, and a
shared body nobody annotated never pairs (every vtable slot pointing at it is then a mismatch).
reccmp's `FOLDED` option handles this: `// FUNCTION: LEGORACERS2 0x403910 FOLDED` may be placed on any
number of functions; the folded-away ones resolve silently to nothing and the kept one pairs.
`tools/icffold.py` finds the places from the vtables (original slot target and our slot target) and
the linker map (which functions share an address), and `--members --apply` annotates every member
of each fold group, so the pairing does not depend on which copy the linker keeps. Folded bodies
without source lines (compiler-generated functions, `SYNTHETIC` annotations) are named by reccmp after
the first symbol at the address in the PDB, so their nameref must use that name. The hook DLL keeps
`/OPT:NOREF /OPT:NOICF`, so every function has its own address there.

## Stubs

Early in a decompilation most callees do not exist yet. Instead of hand-written placeholder
functions, `tools/autostub.py`:

1. reads the linker's unresolved-external (LNK2001/LNK2019) and duplicate (LNK2005) errors;
2. demangles the names with its own implementation of the VC6 mangling scheme;
3. writes typed empty definitions into `src/stubs_auto.cpp`;
4. relinks, repeating until the link succeeds.

A stub constructor can itself pull in a vtable that needs more stubs, so the loop can take several
rounds. The output is deterministic, so the generated file merges cleanly and regenerates
identically.

Two runtime consequences were later found with the [hook harness](../tooling/runtime-hooking.md):

- An empty generated stub for a function that does real work in the original is a silent no-op if
  our code ever calls it.
- A stub that nothing references disappears from the link. If the original still calls that
  address, the call target loses its name in the diff and the scores of the original's callers drop.

## Regression gates

A change is only accepted if every function that was at 100% before is still at 100%.
`tools/precheck.sh` builds the base commit once, caches its reccmp JSON per commit hash, builds the
change, and lists every function that dropped. The merge tooling (`tools/land.py`, `tools/ship.py`)
runs the same check on every merge and on a clean rebuild before anything is published. See
[../tooling/README.md](../tooling/README.md).
