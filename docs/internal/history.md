# How this project was done

> **Internal page** (decompilation material): not for clean-side readers. See [internal/README.md](README.md).

## Method

The decompilation was carried out almost entirely by AI agents (Anthropic's Claude models), working
under the direction of one person who owns a retail copy of the game. Typically eight or more
workers ran at once. Each owned a range of the executable (roughly one original compilation unit),
worked in its own git worktree, and submitted its branch to a merge queue. Separate agents
investigated cross-cutting questions: the compiler, the library code, the network layer, and the
codegen rules in [toolchain/vc6-codegen.md](toolchain/vc6-codegen.md). Others built the tooling
described in [tooling/](tooling/README.md).

Because the code was produced fast and by many hands, the project relies on **machine verification
rather than review**:

- every claim of a match is reccmp's verdict on a full build;
- no merge may drop any function from 100%;
- every published state is a clean rebuild on a separate worktree;
- non-matching functions are checked for behaviour by the emulation-based equivalence tester, and in
  the running game by the hook harness.

Where a person or agent judged something by reading (for example "this difference is register
allocation only"), the project's notes say so. Such judgements are not counted as verification.

## Timeline

The repository's first commit is dated 2026-11-14 (initial tooling: the archive extractor, a
disassembly helper, the Ghidra export). At the time of writing, 2026-11-15, it has about 800 commits.

| point | byte-identical game functions |
|---|---|
| first published state, 2026-11-14 evening | 546 |
| later that evening | 1,086 |
| 2026-11-15, all hand-written functions exist as source | about 2,700 |
| at the time of writing | 2,893 |

The published states are recorded in 30 verified "ships", none with a regression.

## State at the time of writing

**The executable.** Identified functions:

| kind | functions |
|---|---|
| all | 7,466 |
| statically linked library code (CRT, D3DX8, DirectShow base classes, Vorbis) | 988 |
| game code | 6,478, of which **2,893 are byte-identical** with the original |

About 250 KB of the roughly 1 MB of game code is in byte-identical functions. Every game function of
real size has been written as source. What is missing is compiler-generated code (initialiser
thunks, deleting destructors, adjustor thunks) and folded or split pieces that need no source of
their own.

**Verification of written functions** (snapshot from shortly before writing):

| status | functions |
|---|---|
| byte-identical | 2,885 |
| not identical, tested equivalent under emulation | 1,065 |
| differences only from rounding or NaN | 48 |
| flagged different, under triage | 107 |
| written, not yet judged by the tester | 120 |
| compiler-generated, folded or split (no source needed) | 1,361 |

**Initialised data.** 3,037 globals have the original's initial bytes; 9 differ or are zero in our
build.

**At run time** (with all of our hookable functions substituted into the original game):

- the game boots;
- it plays the intro movies through our DirectShow code;
- it runs the front end;
- it starts and drives an arcade race.

2,328 of 4,173 hooked functions execute on that path.

## Not done yet

- **A standalone build.** The rebuilt executable has not been run *on its own*, without the original
  underneath.
- **The byte-match tail.** About 1,300 written functions are not byte-identical. Most are tested
  equivalent; the rest need triage.
- **A physics or collision difference.** With all our functions substituted, the player's car leaves
  the track; this has not been located yet.
- **Names and layout.** Most names are still placeholders (`FUN_`, `m_unk`). A clarity pass (names,
  folders, comments) is planned that may only make changes that keep every byte match.
- **Unreachable code.** The network layer has never been executed. Whether any menu reaches its test
  page is open.
- **Structural debt.** Some duplicate types in the display code, two empty placeholder classes, and
  unsettled AI class names.
