# LEGO Racers 2 decompilation: documentation

This is documentation for the matching decompilation of **LEGO Racers 2** (PC, Attention to
Detail, 2001). It is written for two audiences:

- people working on **matching decompilations with Microsoft Visual C++ 6.0**, who may find the
  compiler identification, the codegen rule book and the verification tools reusable;
- people interested in **the game's engine ("Saracen II") and its file formats**.

No game code or data is reproduced here. Short instruction sequences appear only as illustrations,
and the examples in the codegen guide are generic code written for it.

## Contents

| section | pages |
|---|---|
| **Toolchain** | [compiler.md](toolchain/compiler.md): how the exact compiler build and flags were identified · [building.md](toolchain/building.md): building, annotations, reccmp scores, stubs, regression gates · [**vc6-codegen.md**](toolchain/vc6-codegen.md): steering VC6 `/O2` code generation, by symptom, with evidence, negative results and prior art |
| **Verification tooling** | [README.md](tooling/README.md): the verification stack and why it has several layers; data audit; similarity search · [equivalence-testing.md](tooling/equivalence-testing.md): differential testing under CPU emulation · [runtime-hooking.md](tooling/runtime-hooking.md): running our functions inside the original game, coverage, visual and draw-call comparison · [permuter.md](tooling/permuter.md): automated source rewriting · [infrastructure.md](tooling/infrastructure.md): slot pools, object cache, merge queue |
| **Engine** | [README.md](engine/README.md): overview and third-party code · [boot-and-main-loop.md](engine/boot-and-main-loop.md) · [objects.md](engine/objects.md): object model, factories, game manager, class hierarchy · [subsystems.md](engine/subsystems.md) · [network.md](engine/network.md): the unreleased DirectPlay 8 lockstep layer |
| **File formats** | [README.md](formats/README.md) · [gtc.md](formats/gtc.md): the archive and its compression · [world.md](formats/world.md): level files · [textures.md](formats/textures.md) · [models.md](formats/models.md) · [other.md](formats/other.md) |
| **History** | [history.md](history.md): how the project was done, numbers at the time of writing, what is not done |

## How the documentation relates to the code

The source tree (`src/`) is the primary record. Every function and global in it carries an
annotation with its address in the original executable, e.g. `// FUNCTION: LEGORACERS2 0x4e7bb0`.
These pages cite those addresses, so any statement can be checked by finding the function in the
source (`grep 0x4e7bb0 src/`) and in a disassembly of the original. Where the code and an older note
disagreed, the code was taken as correct.

The documentation describes the state of the tree at the time of writing (November 2026). Names will
change in later clarity passes; addresses will not.

## Verified versus inferred

The pages use these levels of evidence. They say which applies whenever it is not the first.

| level | meaning | how marked |
|---|---|---|
| **byte-verified** | the function is compiled from our source to the original's exact bytes, so its behaviour is the original's by construction | the default for code statements; exceptions are named |
| **code-read** | the statement describes what our source does, in a function that is written but not byte-identical; it has been checked for equivalence by emulation or by reading | said explicitly, e.g. "not byte-exact" |
| **observed at run time** | seen when running the original game with our functions substituted | **[run]** |
| **inferred** | a purpose or meaning guessed from how a value is used, from strings, or from context; the code does not state it | **[inferred: ...]** |
| **measured** | a codegen rule or tool claim backed by experiments; the number of supporting cases is given | "Evidence" columns |

Things not established are collected in "Open questions" sections at the end of each page rather
than stated as fact.

## Naming

The executable has no debug information and no RTTI, so almost no names come from the compiler.

- **Real names** come from strings in the binary: the class names that object factories register
  (these are the keys used in level files), names passed to the tagged allocator, object instance
  names, log messages, window and registry names, and the one surviving source path. A name counts
  as real only when such a string ties it to that class or object.
- **Descriptive names** were chosen by the decompilation where the behaviour is unambiguous
  (`cObjectList`, `cMemManager`, `cTimer`). They are guesses, recorded as such in the headers where
  doubtful.
- **Placeholders** are named after addresses and offsets:

| placeholder | meaning |
|---|---|
| `FUN_004a2f10` | function at original address 0x4a2f10 (Ghidra's convention) |
| `cFoo::FUN_004a2f10` | a method of `cFoo` at 0x4a2f10; when 0x4a2f10 is a *base* class's method (as with `cObject`'s initialise slot), it names cFoo's override of that virtual method |
| `VTable0x18` | a virtual method known only by its byte offset (0x18) in the vtable |
| `cUnk0x5308d0`, `sUnk0x...` | a class or struct named after its vtable, its global instance, or its constructor |
| `m_unk0x58` | a member at byte offset 0x58 |
| `g_unk0x554450` | a global at address 0x554450 |
| `FUN_inline_Xxx` | an inline helper whose existence is deduced from the original's code; no out-of-line copy exists |
| `p_name`, `m_name`, `g_name`, `s_name`, `k_name` | parameter, member, global, function-local static, constant |

The `c` prefix for classes (`cFileCat`) follows the engine's own class names as they appear in its
factory and allocation strings. The `s` prefix for plain structs (`sName24`) is the project's own
convention.

## Code that exists only to match

The original's source is not available. A matching source is *some* source that compiles to the
same bytes, and sometimes the natural form does not. Examples:

- a temporary that does nothing but change evaluation order;
- a member written through a cast of `this` plus an offset, to avoid a null check;
- an inline-assembly helper for float-to-int conversion.

The convention is that such constructs carry a short comment saying what the original does, e.g.
`// the original evaluates the accessor first`. The [codegen guide](toolchain/vc6-codegen.md) explains
the common ones, so they can be recognised. A later clarity pass will make these comments
consistent; at the time of writing, practice varies between files.

## Licence and copyright

The documentation describes the behaviour and data layouts of a commercial program for the purposes
of interoperability and preservation. It contains no assets, no extracted data and no copies of the
original code beyond a few illustrative instructions. LEGO is a trademark of the LEGO Group; this
project is not affiliated with or endorsed by the LEGO Group or Attention to Detail.
