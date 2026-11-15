# Building and comparing

This page describes how the source tree becomes an executable, and how that executable is compared
with the original. The commands are the project's (`tools/`). The ideas carry over to any project
that uses [reccmp](https://github.com/isledecomp/reccmp).

## Build

- **Generator.** CMake writes NMake makefiles. The configuration is `RelWithDebInfo`, which the
  top-level `CMakeLists.txt` maps to `/O2 /Z7 /DNDEBUG`. The base flags are `/W3 /DWIN32
  /D_WINDOWS`, the CRT is the static multithreaded one, and the link uses `/incremental:no /debug
  /OPT:NOREF /MAP`. CMake's own default flags are overwritten so none of them leak in.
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
