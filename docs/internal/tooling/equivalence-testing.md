# Differential equivalence testing under emulation

> **Internal page** (decompilation material): not for clean-side readers. See [internal/README.md](../README.md).

`tools/equiv.py` answers one question for a function that does not byte-match: *does our compiled
function behave like the original on the same inputs?* It runs the original function's bytes and
our compiled function's bytes in a CPU emulator ([Unicorn](https://www.unicorn-engine.org/),
with 80-bit x87) on identical random inputs and compares everything observable. A full run over
all ~1,400 non-matching functions takes about an hour of machine time and needs no human
attention. A difference comes with the first trial that diverged, so the reader starts from a
concrete fact rather than an assembly diff.

## Pairing the two sides

The tool reuses reccmp's own pairing database: function annotations give the original and our code
addresses, and data, vtable, string, float and import matches give the mapping from our data to the
original's. On top of that it adds:

- CRT functions paired by name;
- imports paired by DLL and name;
- **per-function operand alignment**: an instruction-shape diff of both functions pairs absolute
  operands that reccmp did not pair, such as members of a large global behind an unannotated
  placeholder, `atexit` destructors and callbacks;
- **whole-symbol pairing**: an operand pointing into a paired table, or one past its end, maps to the
  same offset in the original table.

## One address space keyed by original addresses

Every absolute operand in *our* function that pairs is rewritten to the original address before the
run. Both runs then see the original's `.rdata` and initialised `.data` at their real addresses. Our
image is linked at the usual base, so it overlaps the original's sections. The tool moves our
read-only and writable data to a free 4 MiB window inside the emulator only, and rewrites unpaired
operands to the moved addresses. The executable itself is not relinked: linking at another base
changes reccmp's scores, because reccmp treats address-like constants specially.

## Inputs and memory

- **Memory.** `.bss` and every other address are mapped lazily on first touch, with deterministic
  random content keyed by (trial seed, page). Both sides therefore see identical bytes wherever they
  read, even outside the object they were given.
- **Random dwords** are a mix:
  - zero;
  - small integers;
  - floats in [−8, 8];
  - pointers into a scratch arena.

  The arena's address is chosen so that a pointer read as a float is a harmless small number;
  tiny "pointer floats" had made precision differences flip branches.
- **Small-ints trials.** 30% of trials use small counts and nearby pointers, so that loops over
  counts or begin/end pointers terminate.
- **Arguments** are typed from the decompiler's prototype: pointers, floats, narrow integers with
  random upper bits. `ecx` is an arena pointer.
- **Stack.** The stack below the return address is filled with 0xCC, so uninitialised locals read
  the same whatever the frame layout.

## Calls are events

Calls out of the function are not executed. Each one is recorded as an event: callee, kind,
arguments, `ecx` for member calls, and vtable slot for virtual calls. It then returns deterministic
values keyed by (seed, callee, ordinal). Exceptions:

- **Small leaf functions** of the original run for real, on both sides: getters, empty bodies, small
  helpers whose closure stays inside the original's data. A helper that one build inlines and the
  other calls is then compared by its effects.
- **Pure CRT helpers** (`_ftol`, `memcpy`, `strlen`, 64-bit arithmetic helpers, ...) run for real.
- **Out-parameters.** A local whose address is passed out has its still-0xCC bytes filled with
  per-callee values, so the callee's outputs are the same on both sides.
- **Constructors**, recognised by name, return `this`.

## What is compared, per trial

- the sequence of call events;
- every store outside the stack, as (address, size, value);
- the return value, per the prototype (`eax`, `al`, `ax`, `edx:eax`, `st0`);
- `esp` after return;
- x87 stack depth;
- preservation of `ebx`, `esi`, `edi` and `ebp`;
- how the run ended: return, tail call, fault or timeout.

**Verdicts:**

| verdict | meaning |
|---|---|
| EQUIVALENT | all trials identical (200 by default) |
| ROUNDING | differences only within 2 ulp, relative to the largest random input |
| NAN | differences only in trials where a NaN appeared |
| ARTEFACT-*kind* | every difference matches a known mechanical class (below) |
| DIFFERENT | at least one difference no class explains; the first one is reported in words |
| OUT-PARAM OVERRUN | a DIFFERENT that disappears when the mocked callees write fewer bytes behind a passed local (below) |
| SKIPPED | too few conclusive trials, self-modifying code, or similar |

**Out-parameter overrun.** A mocked callee overwrites a 64-byte window behind every local passed
by address (`--lwin`). When the object is smaller (a `float&`, a vector), that window also covers
neighbouring locals, which differ between the two frames, so one side loses a pointer or counter the
other keeps: a false DIFFERENT. When a DIFFERENT run overwrote a live stack dword past the start of
such an argument, the function is re-tested with write windows of 4 and 12 bytes (`--wwin`, the
compared window unchanged) and then with `--lwin 4`. A clean re-test gives OUT-PARAM OVERRUN, with
the callee, the offset and the flag in the description. It is not a proof: a narrow window also
leaves fields of a large output structure unchanged by the call. Check the size of the object the
named callee receives; precheck reports it as WARN, the permuter treats it as a failure.

**Precision.** The x87 control word defaults to 53-bit precision. At 24-bit precision (what
Direct3D sets at run time) every reassociated operation rounds differently and floods the result
with rounding noise.

## Artefact classes

The first full run flagged 277 functions as DIFFERENT. Hand triage found that roughly one in ten was
a real bug. The rest fell into mechanical classes, which the tool now names instead of hiding:

| class | what it is |
|---|---|
| `nullthis` | a method called on null: our derived-to-base conversion null-checks, the original passes null + offset |
| `garbage` | a random pointer reached a wild page. Later differences are tainted, unless the same difference repeats in ≥ 5 trials, which keeps constant errors visible |
| `order` | the same calls in another order, allowed only when every moved call is a constructor of an independent temporary |
| `narrow` | values equal in the low 16 (or, for returns, 8) bits |
| `nrvo` | the original builds a returned struct directly in the caller's buffer, ours in a local |
| `retn` | only the `ret N` differs (unused stack arguments; a real error still shows at the callers) |
| `x87` | the original leaves a stale value on the x87 stack |
| `uninit` | the original's own result depends on uninitialised stack (shown by rerunning the original with another fill pattern) |
| `rdtsc` | the function reads the time-stamp counter |

## Validation

- **Self-test.** 100 random byte-identical functions gave 92-98 EQUIVALENT depending on the
  version. The rest were artefacts or timeouts, each explained.
- **Known bugs.** The tool was run on the commits *before* 23 known bug fixes: 21 were still flagged
  DIFFERENT. The two misses are below.
- **Agreement with a hand-written interpreter.** On a set of geometry functions, the emulator's x87
  results at 53-bit precision were bit-identical with a reviewer's own interpreter of the original
  code, on all 9 functions both could run.
- **Full tree.** On the 1,417 written functions below 100%, the latest full run gave:

  | verdict | functions |
  |---|---|
  | EQUIVALENT | 1,066 |
  | DIFFERENT | 108 |
  | ARTEFACT | 118 |
  | ROUNDING | 28 |
  | NAN | 20 |
  | SKIPPED | 121 (mostly timeouts on a loaded machine) |

## Limits

- **Callee behaviour is not checked.** A function whose result depends on what a callee computes is
  only checked for the calls it makes and for what it does with arbitrary, but identical, return
  values.
- **Real data.** Functions that need consistent real data (linked structures, counts that match
  buffers, file or COM objects) mostly time out or wander off; a per-function harness file can
  supply structured inputs.
- **Initial data comes from the original.** A placeholder table that the original fills but ours
  leaves zero is invisible to this tool. This is why the [data audit](README.md#initialised-data-audit)
  exists.
- **Tolerance.** The floating-point tolerance can hide a tiny real error. The `garbage` and `uninit`
  classes can mask a bug that coincides with garbage in the same trial; the ≥ 5-repeat rule and the
  200 trials are the safety net. Two known bugs were missed this way.
- **Unsupported code.** Exceptions (SEH), x87 transcendental precision (the emulator uses host
  doubles) and MMX/SSE behave as Unicorn emulates them.
- **Wall-clock timeouts** give spurious SKIPPED verdicts on a busy machine.

## Reusing the idea

Nothing here is specific to this game except the address constants. The essential pieces:

1. Pair code and data from the same database the byte-comparison tool uses.
2. Rewrite one side's absolute operands into the other side's address space.
3. Make memory content a pure function of (seed, address), so both sides read the same bytes.
4. Turn calls into deterministic events.
5. Classify the mechanical differences explicitly rather than tuning them away, so that real bugs
   stay visible.
