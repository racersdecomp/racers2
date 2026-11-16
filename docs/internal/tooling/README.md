# The verification stack

> **Internal page** (decompilation material): not for clean-side readers. See [internal/README.md](../README.md).

A matching decompilation can claim one strong thing: *this function compiles to the same bytes as
the original*. Everything short of that needs another kind of evidence. This project had about
4,200 hand-written functions, most of them produced quickly and many not yet byte-identical. It
therefore built several independent checks, each answering a different question. The ideas do not
depend on this game and should carry over to other projects.

| layer | question it answers | tool | page |
|---|---|---|---|
| byte comparison | does our function compile to the original's instructions? | reccmp, `tools/cmp.sh`, `tools/precheck.sh` | [../toolchain/building.md](../toolchain/building.md) |
| differential equivalence | for a function that does *not* match, does it behave the same on the same inputs? | `tools/equiv.py` (CPU emulation) | [equivalence-testing.md](equivalence-testing.md) |
| initialised-data audit | do our globals start with the original's bytes? | `tools/dataaudit.py` | below |
| runtime hooking | do our functions work *inside the real game*, and which ones actually run? | `lr2hook.dll`, `tools/rt.sh` | [runtime-hooking.md](runtime-hooking.md) |
| visual and draw-call comparison | does the game look and render the same with our code? | `tools/rt.sh visual`, `tools/rtvisual.py` | [runtime-hooking.md](runtime-hooking.md#visual-comparison) |
| automated rewriting | can a meaning-preserving rewrite turn an equivalent function into an exact match? | `tools/perm.sh` | [permuter.md](permuter.md) |
| process | can many workers change the tree at once without losing matches? | slot pools, merge queue, object cache | [infrastructure.md](infrastructure.md) |

## Why several layers

- **Byte comparison is strict but blind to behaviour below 100%.** A function at 97% may be one
  register swap away from a match, or it may compute the wrong value. reccmp cannot tell these
  apart, and reading a diff costs a person (or a model) a lot of effort per function.
- **Emulation-based equivalence is cheap and automatic, but local.** It compares a function with the
  original on random inputs and treats every callee as a black box. Across the whole tree it found
  real bugs at a rate of roughly one in ten flagged functions; the rest were tool artefacts that were
  then classified away. It cannot see bugs that need consistent real data (linked structures, file
  contents).
- **Running inside the original game is the integration test.** The original executable provides
  everything we have not written or have not got right, and our functions are swapped in one by one.
  Crashes can be bisected to a single function. It also measures *coverage*: which of our
  functions a given play path actually executes.
- **Visual comparison catches what neither of the above sees:** a wrong constant that only changes a
  colour, a quad drawn 1.6 pixels too tall.

Each layer has found bugs the others missed. Examples:

- The equivalence tester found wrong jump-table mappings and off-by-one index counts.
- Runtime hooking found a placeholder class with the wrong base class, which meant a whole loader
  never ran, and a function annotated as a constructor that was really a compiler-generated
  initialiser.
- The visual check found two bugs in the hooking harness itself.

## Initialised-data audit

`tools/dataaudit.py` pairs every global that reccmp can pair and compares its initial bytes in the
two executables, masking pointer fields that are relocated addresses. At the time of writing:

| verdict | count |
|---|---|
| equal | 3,037 |
| different | 7 |
| ours all zero (the original has initialised bytes, ours is in `.bss`) | 2 |
| not applicable (the original is all zero; a dynamic initialiser may fill it) | 22 |

Data matters for behaviour, and it is easy to get wrong silently. One example: a placeholder table
that the original fills with 25 default entries was all zero in ours. The equivalence tester could
not see it, because it reads initial data from the original for every paired global.

## Similarity search

`tools/similar.py` tokenises every function of the original (mnemonic plus operand shape, with
addresses and immediates masked) and finds the matched functions most like a given one. It uses a
mix of trigram Jaccard similarity and edit ratio. For a new function this often finds a sibling
already written: a second constructor of the same pattern, or the same inline helper expanded
elsewhere. `--diffs` lists the operands that differ, which are what has to change when adapting the
sibling's source.

`tools/fixhistory.py` mines the git history for edits that took a function to 100%, and classifies
them into idioms (temporary introduced, compare flipped, loop form, cast changed, ...). That census
showed that most winning edits change *what the code says*: a different member or callee, a cast, an
inline helper against an expanded call. Pure reshuffles were the minority. The census guided which
rewrite passes the permuter needed.

## Open questions

- The equivalence tester's artefact classes were validated on a hand-triaged set of about 170 rows
  and on known pre-fix commits (21 of 23 known bugs still detected). Its false-negative rate on
  unknown bugs is not measured.
- Runtime coverage at the time of writing reaches the start of a race. Large parts of the game
  (other modes, save/load, the unreleased network code) have not been executed with our code.
