# The permuter

> **Internal page** (decompilation material): not for clean-side readers. See [internal/README.md](../README.md).

`tools/perm.sh` searches automatically for meaning-preserving rewrites of one function's body until
the compiled bytes match the original. The idea is the one popularised by
[decomp-permuter](https://github.com/simonlindholm/decomp-permuter) for N64 projects. This
implementation is built for VC6 and reccmp.

## How a candidate is scored without linking

1. **Compile.** The function's translation unit is compiled alone with the exact command line
   CMake uses for it: `/Fo` and the source path are the only changes. The leading `#include` block
   is precompiled once per run, which brings the compile down to about 0.07 s.
2. **Extract.** `/O2` implies `/Gy`, so every function is its own COMDAT section. The function's
   section is taken from the `.obj` by its mangled name.
3. **Link in place.** Each relocation is patched with the address its target has in the last full
   build: public symbols from the linker map, file-static data through section bases recovered from
   the full build, and the function's own section to itself.
4. **Score.** reccmp's own function comparator is called with the result overlaid at the function's
   address. All normalisation is therefore reccmp's code, not a re-implementation.

**Calibration.** On 1,319 sampled functions (all 319 in the 90-99.99% band plus 1,000 at 100%) the
scratch score equalled reccmp's score for every one. A candidate that references a symbol the full
build does not have can be under-scored, so a full-build `verify` step is the ground truth.

## Search

- **Population search** with tournament selection and simulated-annealing acceptance. Each
  candidate is 1-3 random rewrite passes from a parent, and duplicate sources are never recompiled.
- **Guided pass choice.** The reccmp diff of each candidate is classified (register, scheduling,
  stack, type, flow, call, shape), and passes that address the parent's categories are weighted up.
- **Parsing.** No C++ parser was available offline. The tool therefore has its own tokenizer, which
  keeps whitespace and comments attached so diffs stay readable, plus a statement parser and a Pratt
  expression parser. Name-based type knowledge harvested from the headers decides whether a rewrite
  is safe.

## Passes

**Meaning-preserving** (checked syntactically, conservatively):

- commute integer operands;
- flip a compare;
- swap `if`/`else`;
- change the condition style;
- move, split or merge declarations;
- hoist or inline temporaries (including reference temporaries);
- `++` and `+=` forms;
- loop forms (`for` / `while` / guarded `do`);
- split or merge `&&` chains;
- ternary against `if`;
- early return;
- index form against pointer form;
- reassociate integer sums;
- reorder independent adjacent statements;
- inline or fold small helpers.

**Unsafe** (only with `--unsafe`): integer local types, casts, signed/unsigned compares, float/double
locals and suffixes.

Floating-point operand reordering is off unless asked for (`--fp`): x87 operand order and spill
points are semantics here, and the project fixed real bugs of that kind.

## Safety

Nothing is applied automatically. `perm.sh verify` applies the best diff in a private worktree and
runs the full build. It requires three things: the target at 100%, no function anywhere lower than
before, and the [equivalence tester](equivalence-testing.md) not reporting DIFFERENT. Only then
does `perm.sh apply` accept the diff.

## Results, honestly

- **Pilot.** 13 near-misses: none solved. Most were register swaps or a single scheduled
  instruction.
- **Second version.** 41 functions in the 95-99% band, 3 minutes each: **3 solved** (all verified),
  1 improved, 37 unchanged.
- **Self-test.** Starting from random score-lowering rewrites of 5 functions at 100%, the search found
  its way back to 100% in every case within 1-8 candidates. The search and scoring work; the passes
  are what limits it.
- **Estimate** for a long campaign on the ~320 functions at 90% or more: roughly 8-12% solved.

By comparison, the *hand-applied rule book* in
[../toolchain/vc6-codegen.md](../toolchain/vc6-codegen.md) solved 50% of a held-out set. The rules
it uses suggest the permuter's next passes:

- moving members between a constructor's init list and its body;
- temporaries that change argument-versus-callee evaluation order;
- float temporaries for x87 operand order;
- named constants in place of literals.

These are mostly edits *outside* the expression tree the passes currently mutate.
