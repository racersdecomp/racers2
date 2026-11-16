# Steering Visual C++ 6.0 `/O2` code generation

> **Internal page** (decompilation material): not for clean-side readers. See [internal/README.md](../README.md).

A guide to the last few percent of a matching decompilation with VC6. The compiler and flags are
already right ([compiler.md](compiler.md)), and a function is written and behaves correctly, but its
bytes still differ from the original's: two instructions in another order, one value in another
register, the two operands of an `fmul` swapped. These diffs are often written off as "compiler
noise". On this project most of them turned out to be readable. Each pattern below points to a
specific source construct, and changing that construct moves the function to an exact match.

All of this was measured with Visual C++ 6.0 SP5 (`C2.DLL` 12.00.8966) at plain `/O2`, which uses
the default Pentium scheduling model. Other service packs and `/G6` schedule differently (see
[Prior art](#prior-art)). The rules are empirical: each one was confirmed by functions that went
from a near-miss to a byte-identical match in a full build. None of them comes from reading the
compiler's source.

## Contents

- [How the rules were found and how reliable they are](#how-the-rules-were-found)
- [Reading a diff: first classify it](#reading-a-diff-first-classify-it)
- Rules by symptom:
  [statement and store order](#1-statement-and-store-order) ·
  [one value in another register](#2-one-value-in-another-register) ·
  [argument versus callee evaluation order](#3-argument-versus-callee-evaluation-order) ·
  [temporaries in argument lists](#4-temporaries-built-in-an-argument-list) ·
  [constructors and vptr placement](#5-constructors-vptr-placement-and-init-lists) ·
  [struct copies](#6-struct-copies-and-float-copies) ·
  [loops](#7-loops-indexed-versus-pointer-walks-lea-order-guards) ·
  [x87 operand order](#8-x87-operand-order) ·
  [literal versus named constants](#9-literal-versus-named-constants) ·
  [compares and branch layout](#10-compare-forms-and-branch-layout) ·
  [switches and jump tables](#11-switches-and-jump-tables) ·
  [calling conventions](#12-calling-conventions) ·
  [null checks on base conversions](#13-null-checks-on-base-class-conversions) ·
  [integer and conversion details](#14-integer-and-conversion-details)
- [What does not work](#what-does-not-work)
- [Build-level levers: there are none](#build-level-levers-there-are-none)
- [Diffs that are not code](#diffs-that-are-not-code)
- [What remains unsteerable](#what-remains-unsteerable)
- [Prior art](#prior-art)

The examples are generic code written for this page. The assembly shown with them is schematic: the
order and kind of instructions are what matters, and register names are illustrative. "Evidence"
gives the number of functions in this project that reached exactly 100% through the rule, with a few
original addresses as references. The counts come from the project's matching logs. Each win was
confirmed by a full build when it was made; the counts were not recomputed for this page.

## How the rules were found

- **Population.** At one point there were 378 game functions between 90% and 100%. A classifier
  took the original-only and ours-only instructions of each reccmp diff and named the first
  normalisation under which the two sides became equal (table below).
- **Fast experiments.** A scratch harness compiled one translation unit with text replacements
  applied and scored every function in it with reccmp's own comparator, at 1-2 seconds per variant.
  Automatic passes tried every swap of neighbouring statements, every constructor init-list/body
  split, float temporaries for each operand, and so on.
- **Yield.** The first pass moved 61 functions to 100% with no regressions.
- **Hold-out test.** Two fresh workers were given only the first eight rules and 36 near-misses
  nobody had looked at. With about five tries per function they brought 18 of the 36 to exactly
  100%. That included three that earlier attempts and an automatic permuter had given up on. The
  baseline success rate on this class before the rules was close to zero.

## Reading a diff: first classify it

| class | what the diff shows | population | reached 100% |
|---|---|---|---|
| reorder | the same instructions in another order | 106 | 42 |
| regswap | the same, with registers renamed | 25 | 7 |
| fpcommute | the same, with the operands of `fadd`/`fmul` swapped | 15 | 6 |
| stackslot | the same, with `[esp+n]` offsets differing | 14 | 1 |
| addrorder | the same, with the terms inside `[...]` in another order | 4 | 3 |
| symbol | only symbolic or immediate operands differ | 36 | not attempted |
| shape | different instructions | 178 | not attempted |

The "symbol" class is usually not a code problem at all (see [Diffs that are not
code](#diffs-that-are-not-code)). The "shape" class needs real source changes. The rules below are
mainly for the first five classes, but several (compares, branch layout, constants) also fix shape
diffs.

Across the 164 scheduling-class functions in 93 units, no unit had more than 8. This is evidence that
there were no per-unit compiler options to discover.

---

## 1. Statement and store order

**Symptom.** A constant store, a `xor reg,reg`, or a single load sits one or two instructions away
from where the original has it, inside the same basic block.

**Cause.** Within a basic block VC6 interleaves neighbouring independent statements, and ties are
broken by source order. The relative order of a constant store and a load-then-store tells you
which statement came first:

```cpp
// A: the load statement first                // B: the constant statement first
p->a = q->x;                                  p->b = 1;
p->b = 1;                                     p->a = q->x;
```
```asm
; A                                           ; B
mov eax,[ecx+4]      ; load q->x              mov dword [esi+8],1   ; store b
mov dword [esi+8],1  ; store b                mov eax,[ecx+4]       ; load q->x
mov [esi+4],eax      ; store a                mov [esi+4],eax       ; store a
```

If the original has the constant store *between* the load and the store of the loaded value, the
loading statement comes first in the source. If the constant store comes *before* the load, the
constant statement comes first.

**Edit.** Move the statement one to four places up or down among its neighbours. The same applies
to `int i = 0;` (emitted as a `xor`) relative to pointer set-up before a loop, and to the position
of a local pointer's declaration:

| variant | example | evidence |
|---|---|---|
| plain statement order | swap two member assignments | 16 found by automatic search (13% of the "reorder" class; e.g. 0x43d750), 2 more by hand (0x4503e0, 0x450c30) |
| declaration of a pointer local | `T* g = m_ptr; m_count = 0;` puts the `lea`/load before the constant store | 1 (0x478030) |
| zero-filling a local struct | the original stored the last member first; the whole run must be reversed (a partial reversal stays below 100%) | 1 (0x417640) |
| store in a later block | the statement comes after the `if`/`else` in the source, not inside both branches | rule from several near-misses |

## 2. One value in another register

**Symptom.** Everything is identical except that one value lives in `edx` instead of `eax`, or `esi`
instead of `edi`.

**Cause.** VC6's register choice depends on the shape of the expression tree around the value, not on
names. A named temporary, a cached pointer, or a ternary versus an `if` changes that shape.

```cpp
// before: a named temp the original did not have
int s = p->x;  m_b = 0;  m_a = s;
// after
m_a = p->x;  m_b = 0;
```

| edit | evidence |
|---|---|
| remove a named temp (`p = f(); v = *p;` becomes `v = *f();`), or add one | 2 (0x41ddb0, 0x47ed20) |
| `x = a; if (!c) x = b;` versus `x = c ? a : b` versus an `if`/`else` assigning both | 1 (0x40e9c0) |
| load both call arguments into locals before the call when the original loads them up front | 1 (0x46a100) |
| member pointer used for a call on a sub-object (below) | 3 (0x430b80, 0x430bf0, 0x430d20) |
| order of the increments in a pointer-walking loop (`i++; c++; b++;` against the other five orders) | 1 (0x402350) |
| `int result = 0;` at the top, assigned in a branch, single `return result` (keeps the 0 in a callee-saved register) | 1 (0x41d100) |

The sub-object case is distinctive. Ours shows `mov ecx,[esi+N]; add ecx,0x64` where the original
shows `mov eax,[esi+N]; ...; lea ecx,[eax+0x64]`. This is a call on a member of an object reached
through a member pointer, and the original held the pointer in a local:

```cpp
// before
m_text->Set(m_owner->m_list.Find(7));
// after: one fresh local per statement (the compiler still reloads the member each time)
Owner* owner = m_owner;  m_text->Set(owner->m_list.Find(7));
```

A pointer to the sub-object (`List* l = &m_owner->m_list;`) does not reproduce it.

## 3. Argument versus callee evaluation order

**Symptom.** A call's argument is loaded before the call that produces the object, where the
original calls first, or the reverse.

**Cause.** VC6 evaluates the arguments of a call before the object expression. In
`Singleton::Get()->Free(m_buf)`, `m_buf` is loaded before `Get()` is called.

```cpp
// before: m_buf is loaded first
Allocator::GetInstance()->Free(m_buf);
// after: the accessor runs first, as in the original
Allocator* a = Allocator::GetInstance();
a->Free(m_buf);
```

**Evidence.** 5 functions (0x43b8c0, 0x4b52b0, 0x4a80c0, 0x4c6e80, 0x4b1700), and part of the fix
in several more. It also applies to computing an allocation size after fetching the allocator.

## 4. Temporaries built in an argument list

**Symptom.** Stack offsets of a small struct differ by a constant, and the struct's stores come
*after* the `push`es of a call's other arguments.

**Cause.** The original passed the address of a temporary built in the argument list, not a named
local. A named local is filled before the argument set-up starts.

```cpp
struct Vec3Temp : Vec3 { Vec3Temp(float x, float y, float z) { m_x = x; m_y = y; m_z = z; } };
// before
Vec3 zero; zero.m_x = 0; zero.m_y = 0; zero.m_z = 0;
obj->Move(&zero, 1);
// after: VC6 accepts the address of a class temporary
obj->Move(&Vec3Temp(0, 0, 0), 1);
```

A function returning `Vec3` by value cannot be used this way (`&f()` is error C2102), and
`Vec3 zero = MakeVec3(0, 0, 0);` was far from the original. **Evidence:** 1 (0x40ea80).

## 5. Constructors: vptr placement and init lists

**Symptom.** In a constructor, the only difference is where the vtable pointer store
(`mov dword [esi], offset vftable`) sits relative to the member stores.

**Cause.** The vptr store marks the boundary between the member-initialiser list and the constructor
body. Members stored before it in the original are in the init list; members stored after it are
assigned in the body.

```cpp
// before                                // after (original stores m_state before the vptr)
Widget::Widget() : Base()                Widget::Widget() : Base(), m_state(10)
{                                        {
    m_state = 10;                            m_next = 0;
    m_next = 0;                          }
}
```

| variant | evidence |
|---|---|
| move members across the init-list/body boundary | 13 by automatic search: 11 of the 21 near-miss constructors (52%) plus 2 below 90%; 1 more by hand (0x4d15e0) |
| assign members of a base in the body in the original's store order (descending offsets in two sibling classes) | 2 (0x4f04e0, 0x4f0aa0) |
| a *local* struct's constant member store sits before the constructor call of another member: the struct has an inline constructor with an init list (`Msg() : m_type(4) {}`), and the function does not assign it | 2 (0x4940c0, 0x494220); statement moves have no effect here |
| store order inside an inline constructor defined in a header is fixed in the header, not at the use site | 1 (0x43ca10) |
| an inlined `delete` that stores the base's vptr: the base needs an inline empty destructor (`~Base() {}`) | 1 (0x4158b0) |

## 6. Struct copies and float copies

**Symptom A.** A struct copy (pairs of `mov reg,[src+n]` / `mov [dst+n],reg`) whose last store is
delayed past the next statement's store, or the reverse.

**Cause.** The copy goes through an inline `operator=` or helper that ends in `return *this;`, which
delays the last store, rather than a plain assignment or a `void` helper, which does not.

```cpp
struct Vec3 { float x, y, z;
    void operator=(const Vec3& o) { x = o.x; y = o.y; z = o.z; }   // was: Vec3& ... return *this;
};
```

**Evidence:** 2 (0x43acb0, 0x43ad10), from one header change.

**Symptom B.** The original copies a float with `fld`/`fstp` where ours uses an integer `mov`, or the
reverse.

**Cause.** VC6 copies a `float` lvalue to a `float` lvalue with integer moves. An `fld`/`fstp` pair
means the value passed through a float local or an inline accessor returning `float`:

```cpp
float t = m[0][2];  v.x = t;          // fld / fstp, as in the original
```

**Evidence:** complete fixes in 0x4b6df0 and 0x4a64c0 (together with other edits), partial ones in
several more.

## 7. Loops: indexed versus pointer walks, lea order, guards

**Symptom.** An address operand appears as `[idx+base]` instead of `[base+idx]`, or `lea` operands
are swapped. Or loop set-up instructions (`lea`, `add`, `xor`) are in another order, or on the other
side of the loop guard (`test; jle`).

**Cause.** The original indexed an array inside the loop and the compiler strength-reduced it.
Decompilers show the strength-reduced form: a walking pointer or a byte-offset counter. Writing that
form back reproduces the compiler's output only approximately.

```cpp
// before (decompiler style)                 // after
Item* p = m_items; int i = 14;               for (int i = 13; i >= 0; i--)
do { p->Reset(); p++; } while (--i);             m_items[i].Reset();
```

Swapping the terms of a hand-written address expression does nothing. The loop form does.

| variant | evidence |
|---|---|
| natural indexed loop instead of a pointer walk or byte offsets | 12 (0x467e50, 0x46a4a0, 0x429580, 0x423230, 0x40b250, 0x4901b0, 0x43f4e0, 0x43f520, 0x4b2790, 0x4d3e10, ...) |
| the reverse: the original kept a walking pointer in its own register (`for (; i < n; i++, p++)`) | 3 (0x4bd3c0, 0x4cfcf0, 0x47d0b0); a full indexed rewrite of such a loop scored much worse (0x46af00) |
| guard shape: `n = f(); if (n > 0) do {...} while (--n);` versus `for (n = f(); n > 0; n--)`; a `do`/`while` inside `if (n > 1)` versus a plain `for` whose test absorbs the guard | 3 (0x405820, 0x45bfb0, 0x4e2750) |
| a few identical stores versus a tiny loop (`a[0] = -1; a[1] = -1;` against `for (i = 0; i < 2; i++)`, fully unrolled either way); three scalar stores versus one inline `Set(x, y, z)` | 2 (0x463ec0, 0x45c6b0) |
| order of the expressions in the `for` increment (`v++, i++` against `i++, v++`) | 1 (0x4e7f10) |
| nested `if`/`else if` against a flat `if (!a && b) ... else if (a && !b)` | 1 (0x4cd910) |
| a search loop that returns from inside: `int i = 0; if (0 < n) { T* p = base; for (; i < n; i++, p++) if (match) return x; } return 0;` | 5 in one unit |

## 8. x87 operand order

**Symptom.** The two operands of a commutative `fadd`/`fmul` are swapped: `fld A; fmul B` against
`fld B; fmul A`.

Which rule applies depends on what kind of operands are involved:

| operands | behaviour | edit | evidence |
|---|---|---|---|
| a. same kind (two globals, two members of one object) | `a + b` is emitted as `fld b; fadd a`: the **right** operand is loaded first | swap them in the source | 3 (0x463060, ...) |
| b. a float literal and a variable | the literal is always the memory operand (`fld x; fmul [5.0]`), whatever the source order | if the original loads the constant first, it was a named `const float` variable, not a literal (see [section 9](#9-literal-versus-named-constants)) | 1 (0x447bb0) |
| c. a parameter or stack value and a member | direct operands are canonicalised, and source order is irrelevant. The operand the original loads *first* went through a float local or an inline accessor returning `float` | `float len = s->m_length; f(len * t);` loads `m_length` first; `f(s->m_length * t)` loads `t` first | 10 (0x45db10, 0x4bc7a0, 0x4edfc0, 0x493260, 0x4ae480, ...) |
| d. sums of equal weight | `z + (y + x)` evaluates x, then y, then z | reorder the terms | rule; held for same-kind leaves, not for sums of products |
| e. chained assignment | `a = b = expr` keeps the value on the FPU stack (`fst`, then `fstp`) instead of `fstp` + `fld` | use the chain | 1 (0x4e00d0) |

The float-temporary effect (c) is not always local. A float temporary *earlier* in the function can
flip a tie three statements later. In 0x4edfc0, `float min = m_min;` in the first statement fixed
`m_max += m_range` further down. When the obvious operand does not work, try a temporary for each
float operand of the function in turn, including the left side of `x += y`
(`float max = m_max; m_max = max + m_range;`). Integer temporaries do not have this effect.

For sums of products (an inline dot product, for example) permuting the terms did nothing in the
cases tried. A float temporary for one term fixed one of them.

## 9. Literal versus named constants

VC6 puts every floating-point literal in a constant pool. In this game, many units also share a pool
of named `float` globals (0.0, 0.5, 1.0, pi and so on). Which form the source used is visible in the
operand:

| original shows | source was | evidence |
|---|---|---|
| `fmul dword [0.5 (FLOAT)]`, while ours references a named global | a plain literal `0.5f` | 8 (0x47f4b0, 0x480140, 0x4016c0, 0x48ad00, 0x43f430, 0x402770, 0x463120, 0x463200) |
| the constant loaded *first* (`fld [c]; fmul x`) | a named `static const float c = 5.0f;` at that address | 1 (0x447bb0) |
| `dword` operand where ours has `qword` | a `float` variable or `f` suffix; an unsuffixed literal (or a `double` local) emits a `qword` constant | 2 (0x463120, 0x463200: `float s = (float) sin(x)` instead of `double s`) |

Exceptions: with `double` operands, or `sin(x) * c`, the original used a float *variable*, because a
literal would give a `qword`. Replacing a named `pi` with a literal made two functions worse, so test
rather than assume. Do not move a shared-pool constant into one unit: other units reference it, and
annotating it in one place regressed them.

## 10. Compare forms and branch layout

VC6 /O2 keeps much of the source's branch structure. The compare operator, the operand order of a
compare, and the order of `if`/`else` bodies are visible in the output.

| edit | example | evidence |
|---|---|---|
| bound form | `i < 9` versus `i <= 8`, `x > 7` versus `x >= 8`, `n > -1` versus `n >= 0` | 6 (0x4d1980, 0x5004e0, 0x48fc80, 0x4834c0, 0x41bbc0, 0x4359a0) |
| operand order of a compare | `m_n <= p` versus `p >= m_n`; `MISSILE == type` versus `type == MISSILE` | 4 (0x4b22c0, 0x41b000, 0x483460, 0x4ea550) |
| `if`/`else` order | `if (name[0] != 0) { call } else { x = 0; }` versus the negated form | 5 (0x4ce500, 0x4ce6c0, 0x439a20, 0x4ccb10, 0x4cfb80) |
| return structure | `if (p) { return f(p); } return 0;` versus `if/else`, or a single exit | 6 (0x4aeac0, 0x44da70, 0x4e24c0, 0x4ff8b0, 0x50d740, 0x4b1910) |
| failure first | `if (call() != 0) return 0; ...success...; return 1;` | 5 in one unit |
| merged conditions | `if (y >= top \|\| commit)` instead of `if`/`else if` sharing a block | 1 (0x402d70) |

A `return` inside an `if` duplicates the epilogue; an `if`/`else` shares it. That difference alone
is often enough to identify the original form.

## 11. Switches and jump tables

| symptom | edit | evidence |
|---|---|---|
| the original's jump table covers one more case value (`cmp eax,7` against ours `cmp eax,6`) | write the explicit `case 7: return 0;` instead of letting it fall to `break` or `default` | 1 (0x496e70) |
| the jump table's targets are in a different order | the case labels were listed in a different (here reverse) order in the source: table layout follows source order | 1 (0x4ae9d0) |

A `switch` on two values (`case 3: case 4:`) compiles to range checks (`jl`/`jg`). The original's
`cmp 3; je; cmp 4; jne` was not reproduced by any `if` form tried: each moved the `else` body first.
That case stays open.

## 12. Calling conventions

**Symptom.** One `mov ecx, reg` (or `mov ecx, offset global`) before a call is missing in ours, and the
callee ends with `ret N`.

**Cause.** The callee is a `__thiscall` member function in the original, even though its body never
uses `this` (it works only on globals). We had declared it as a free function.

**Edit.** Make it a member of the class whose `this` the caller passes. If the original loads a
global into `ecx`, call the member on that global.

**Evidence.** 1 caller to 100% directly (0x4b08a0); a scan of all callers found 7 more such callees.
Their callers improved by 0.1-0.3% each. The same scan compared every callee's `ret N` with the
original's and found no mismatch anywhere, so no stack-imbalance bugs.

## 13. Null checks on base-class conversions

**Symptom.** Ours has a `test reg,reg; je` before an adjusted pointer that the original does not
have.

**Cause.** A derived-to-base conversion through `*this`, a reference, or a pointer cast emits a null
check when the base is not at offset 0. Pointer arithmetic does not.

```cpp
Body& b = *this;                               // null check emitted
((Body*) this)->Update();                      // null check emitted
((Body*) ((char*) this + 0x58))->Update();     // no null check, as in the original
```

**Evidence.** 1 (0x4ccb10), plus partial improvements. The equivalence tester treats the visible
consequence (a method called on `null + offset` in the original, on `null` in ours) as a known
artefact class.

## 14. Integer and conversion details

| symptom | cause and edit | evidence |
|---|---|---|
| `sar` where ours has `shr` | signed shift: `(int) x >> 8` | 1 (0x474280) |
| ours has `and ecx,0x1f` before a variable shift; the original does not | remove the `& 0x1f` mask from the source | 2 (0x4e1c30, 0x4e2750) |
| `call __ftol` versus an inline `fistp` | VC6 compiles every C cast from float to int as `call __ftol`. An inline `fistp` means the original used an inline-assembly helper (`fld f; fistp i`). Because the compiler does not optimise across inline assembly, a dead conversion stays in the code | 11 functions from one scan; in 2 of them the real fix was a member type (`int` where the original used `float`), a behaviour bug |
| a byte operation (`and al,0xfb`) versus a dword one | the original modified the member in place (`m_f &= ~4;`) and reloaded it, rather than going through a local | partial (0x43f710) |
| `movsx` from a byte where ours narrows to `mov al` | not reproduced with `signed char`, `int` or `unsigned` locals | open |

---

## What does not work

Measured on this compiler: each of these changed **0 bytes** in every function tried.

| edit | notes |
|---|---|
| renaming locals or parameters, or swapping the names of same-typed locals | 6 renames per local plus pairwise swaps. Another VC6 project reports name-dependent stack slots (see prior art); not reproduced here |
| extra declarations before the function: 1 to 33 externs, statics, prototypes, structs, typedefs, inline or real functions | 0 of 98 functions changed in 2 units |
| redundant parentheses or same-type casts on a right-hand side; `(int) 1` | reported to matter under `/G6` by another project; not here |
| an enum, `const int`, or inline function in place of an integer literal | integer constants are folded completely |
| wrapping an integer or pointer operand in an inline identity function; empty inline calls; extra `{ }` blocks | |
| swapping the operands of `+` or `*` when they are of different kinds (parameter and member, literal and variable) | canonicalised; see x87 rule (c) for what does work |
| swapping the terms of a hand-written address expression | use the loop form ([section 7](#7-loops-indexed-versus-pointer-walks-lea-order-guards)) |
| `x += y` versus `x = x + y` versus `x = y + x` | |
| reordering the declarations of unrelated locals to fix a stack-slot difference | 2 functions tried |
| per-file compiler flags or `#pragma optimize` | see below |
| editing one function to influence another in the same unit | not seen in thousands of single-function edits (another project reports it) |

Making the source look *more* like the decompiler's output (pointer walks, byte offsets, hoisted
temporaries) usually makes the match worse. The best starting point is the most natural C++ for
what the function does.

## Build-level levers: there are none

Every unit containing a near-miss (139 units) was compiled under 37 flag variants, and every
function in it was scored:

- `/G5 /G4 /G3 /Ob1 /Gy- /GF /Gf /Zi /Zl /QI0f`, dropping `/Z7`, and dropping `/DNDEBUG` change
  nothing at all.
- Some variants lose large numbers of matched functions: `/G6` 1,044, `/Oy-` 1,093, `/O1` 1,497,
  `/Ox` 1,772, `/Op` 190, `/Oa` 438, `/Ow` 285, `/Ob0` 387, `/GX` 135, `/Zp1` 138, `/MD` 22, `/J` 9.
- The only "gains" are 8 single functions that happen to flip. Each comes with at least one loss in
  the same unit.

Type-level experiments were also tried: all headers shadowed, the whole tree rebuilt and scored
(about 30 seconds per experiment). Giving the vector and matrix types an empty inline constructor
changed about 30 functions, but none of them to or from 100%.

## Diffs that are not code

Before spending tries on a function, check whether its diff is in the code at all:

| what the diff shows | cause | action |
|---|---|---|
| a call target named differently (`A::f` against `B::g`) with identical instructions | the linker folded identical functions into one body (`/OPT:ICF` behaviour), so the original names whichever copy survived | name the call as the surviving symbol, or accept it |
| an accessor around 70-78% with identical instructions | a function-local static (`static T s_x;` in a singleton accessor): neither the object nor its guard flag can be annotated | accept it |
| a `push offset` of a global where ours pushes a string literal | the original used a shared empty-string global | use the global (fixed 2 functions) |
| a constant named in our build and a raw literal in the original, or the reverse | the shared float pool ([section 9](#9-literal-versus-named-constants)) | literal or named, as the operand shows |
| a loop-end compare against a symbol that differs from the array | the original's one-past-the-end address is a different global's name | layout only; leave it |
| a vtable annotation with trailing text | reccmp then names the original side without `::vftable` | keep annotations bare (fixed 15 functions) |

## What remains unsteerable

These patterns resisted every form tried. Some may still be source-steerable; nobody found how.

- **A constant store among register stores in an init list.** The original keeps it in declaration
  order; ours hoists it above two float stores, or the reverse (0x41b080, 0x41c310). Tried: every
  init-list/body split, literal forms, enum/const/inline values, loops versus explicit stores, and
  statement order.
- **x87 ties inside inlined vector helpers.** These react only to an unrelated, inline-constructed
  local in the same function (0x45b2b0, 0x4d81b0, 0x4d8330). Adding one or two unused locals of a type
  `struct X { X() {} };` *anywhere* in the function gives exactly 100%. This matches the
  "amount of IL already built" tie-break described by the Black & White project. The likely natural
  explanation is that one of the function's real locals had a type with an inline constructor in the
  original. A whole-tree test of that change was neutral, so it would be per type and per function.
  Nothing has been committed.
- **A float temporary that fixes the operand order but moves the load before an unrelated integer
  load** (0x47fe60, 0x4ddc00).
- Batched struct copies (three loads, then three stores; 0x45d480).
- The vptr store placed after *all* members of an inline constructor inside `new` (0x4aa410).
- Call-argument set-up hoisted over constant stores (0x4e1960).
- A loop counter reloaded at the bottom of the loop (0x477e70).
- `imul` operand order inside a shared inline random-number helper (several functions).
- Spill-slot choice and parameter-slot reuse for temporaries (several functions).
- **Frame pointers in three joystick functions.** The original uses `ebp` frames in three methods of
  one class (0x4ed580, 0x4ed5e0, 0x4ed6a0) while their siblings omit the frame pointer.
  `#pragma optimize("y", off)` around them reproduces two exactly. What in the original source
  caused this is unknown, and the pragma was not committed.

What it would take: instrumenting `C2.DLL`'s scheduler and register colouring to log priorities and
tie-breaks, as the Black & White project did for the same `C2.DLL` build. Without that, the
alternative is to accept these as non-matching but [tested equivalent](../tooling/equivalence-testing.md).

## Inside the back end (sched2)

We did not build the live scheduler log this round, but we read the same back end statically from our
own copy of `C2.DLL` and measured its register and inliner behaviour on our `cl.exe`. This explains
the mechanism behind several of the "unsteerable" rows above.

Tools: `tools/c2log/c2dis.py 0xVA [n]` disassembles `C2.DLL` read-only (image base `0x10700000`;
`--xref 0xVA` lists references); `tools/c2log/backend_model.py` holds the verified addresses and
offsets; `tools/inlinecheck.py 0xADDR` explains an inline-vs-call difference. Credit for the hook
addresses, IL-node offsets and the priority-formula shape goes to the Black & White decomp project
(`docs/msvc6_scheduler.md`, `docs/msvc6_inliner.md`); we re-checked each against our copy and measured
the colouring and budget numbers ourselves (`notes/scratch_keep/sched2/`).

**Scheduler.** Per basic block, windows of at most 81 IL nodes (`0x10737a43`). Priority (`0x1073a684`)
is `(height << w_h) + (out_degree << w_d) + (mem << w_m) + (crit << w_c) + (top << w_t)` with shifts
from the model weight row (`[0x10799204]`); the ready list (`0x1073b0ad`) is sorted by priority and
**ties break to the earlier IL node**. That single tie-break is why statement order (section 1) and
loop form (section 7) are the only reorder levers, and why the stuck ctor-constant case (0x41b080)
and batched struct copy (0x45d480) differ by *height*, not by a tie: a constant store with no later
reference has minimal height and sinks, so matching needs the member actually referenced later (or
the init-list split), not a neighbour swap.

**Register colouring** (`esi, edi, ebx, ebp` then spill). Candidates are ranked by a weighted
reference count: a read, write or compare each weigh 1; a reference inside a loop is multiplied by
roughly 6-8 per enclosing loop level; address-taken forces memory. Equal weights break to the
variable whose **first store is emitted earliest** (assignment order, not declaration). So a pure
register swap of two equally-weighted locals is fixed by reordering their initialisers; if the
original makes one heavier, add or remove a reference. This is the mechanism behind
[section 2](#2-one-value-in-another-register).

**Inliner** (checker: `tools/inlinecheck.py`). Free threshold ~40 IL (always inlines, uncharged);
per-caller budget `max(1000, 2 x caller_IL)`; `2 x caller_IL > 35000` disables inlining; charged
callees taken greedily in source order. A bigger caller inlines *more*; one statement near the edge
flips the last site (`0x4adba0`). When ours keeps a call the original inlined, the callee is usually
out-of-line in our tree but inline in a header originally (`0x50a280`): make it inline/file-local.

## Prior art

The findings above were compared with what other VC6 matching projects have published. Their claims
are summarised from their documentation and pull-request descriptions; consult the originals for
detail.

| project | compiler / flags | where |
|---|---|---|
| bw1-decomp (Black & White) | VC6, `C2.DLL` 12.00.8966 (the same back end), `/O2 /Og /Ob1 /G6` | <https://github.com/nadavbh12/bw1-decomp>: `docs/msvc6_scheduler.md`, `docs/msvc6_inliner.md`; tools that log `C2.DLL`'s scheduler windows and priorities |
| CMR2Decomp (Colin McRae Rally 2.0) | VC6 SP3, `/O2 /Gz /MD /GX`, reccmp | <https://github.com/pablocpas/CMR2Decomp>: project notes and search scripts (renaming search, permutation batches) |
| LEGO Racers (isledecomp/racers) | VC6, reccmp | <https://github.com/isledecomp/racers>, pull requests #548, #645 and #650 record which source rearrangements fixed scheduling diffs |
| LEGO Island (isledecomp/isle) and reccmp | MSVC 4.2 | <https://github.com/isledecomp/reccmp>: `docs/recommendations.md` |
| MSVC6-decomp (SMSG-decomp) | - | research decompilation of `C2.DLL` itself; reference only |

Where this project agrees and disagrees:

| claim | source | here |
|---|---|---|
| Scheduling works per basic block in windows of at most 81 IL nodes; ties go to the earlier IL node; one integer instruction per cycle, with an x87 instruction able to share it | bw1, by logging `C2.DLL` | consistent: statement order decides ties ([section 1](#1-statement-and-store-order)); not logged here |
| Independent loads and stores come out close to source order, so reordering statements moves them | LEGO Racers PRs | **confirmed**: the largest single lever here |
| Inline float accessors add an IL node and change x87 order; use the original's accessors | bw1 | **consistent** with x87 rule (c) |
| x87 operand order inside inlined bodies is decided by how much IL the inliner has already built; unused locals with inline constructors flip it | bw1 (who call it unfixable in general) | **confirmed** ([unsteerable](#what-remains-unsteerable)) |
| Redundant parentheses or casts add a no-op IL node that can delay an x87 store | bw1 (`/G6`) | **not reproduced** under `/O2` default scheduling: 0 bytes changed |
| Stack slots are ordered by reference count, with ties depending on variable names | CMR2 (SP3) | **not reproduced**: renames changed 0 bytes |
| A register tie-break flipped when the number of earlier symbols in the translation unit changed | bw1 | **not reproduced**: up to 33 extra declarations changed 0 of 98 functions |
| Editing one function can shift register allocation in later functions of the same unit | CMR2 | **not seen** |
| Copy an updated parameter into a local first; arguments computed before a call's other arguments should be locals | CMR2 | consistent with [section 3](#3-argument-versus-callee-evaluation-order) |
| Small constant loops are fully unrolled, and loop versus explicit stores changes register choice | LEGO Racers PR #548 | **confirmed** ([section 7](#7-loops-indexed-versus-pointer-walks-lea-order-guards)) |
| Signed versus unsigned matters even without arithmetic | reccmp recommendations | consistent ([section 14](#14-integer-and-conversion-details)) |
| An "effective match" can hide a real difference (a moved call) | reccmp issue tracker | the reason this project counts only 100% |

The differences in the "not reproduced" rows may come from the scheduling model (`/G6` against the
default) or from the service pack (SP3 against SP5). This project did not test either explanation.
