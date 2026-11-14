# Working on the decompilation

The goal is C++ that compiles, with Visual C++ 6.0, to the same machine code as the original
`LEGO Racers 2.exe` (image base 0x400000, file offset == RVA). Progress is measured by
[reccmp](https://github.com/isledecomp/reccmp).

## Local layout (git-ignored, must exist locally)

- `iso/install/LEGO Racers 2.exe` - the original binary
- `ghidra_out/decomp.c` - raw Ghidra decompilation of every function, each preceded by
  `// ===== FUNCTION <addr> <name> size=<n> =====`; `ghidra_out/functions.csv` - function table
- `notes/exe_strings.txt` - `<file offset> <string>` for every string in the exe (VA = offset + 0x400000)
- `tools/msvc600-sp5` (portable VC6 with SP5 applied; `tools/msvc600` is the original release), `tools/dx8sdk` (DirectX 8.0 SDK), `.venv` (reccmp, cmake, capstone)
- `extracted/` - unpacked game data

## The loop (Git Bash)

```sh
tools/cmp.sh              # rebuild everything in build/, print reccmp summary
tools/cmp.sh 0x4e7bb0     # rebuild, print instruction diff for one function

# Private build dir compiling only your files (use this when several people/agents work at once):
LR2_BUILD=build-foo LR2_ONLY="src/main.cpp;src/foo.cpp" tools/cmp.sh 0x4a2560
```

`python tools/x86dis.py "iso/install/LEGO Racers 2.exe" func 0x4a2560` disassembles the original
with string references annotated; `... xref 0x549b7c` finds code referencing an address.

## Conventions

- One `.cpp`/`.h` pair per original compilation unit (best guess); functions in a file must be in
  ascending address order.
- Annotate every function: `// FUNCTION: LEGORACERS2 0x4a2560` directly above the definition
  (`// STUB:` if it is a placeholder that should not be compared). Globals: `// GLOBAL: LEGORACERS2 0x...`.
- Unknown names: `FUN_004a2560`, globals `g_unk0x549b58`, members `m_unk0x14`. Only use a real name
  when the binary gives evidence (strings, behaviour that is unambiguous). Engine classes are
  `c`-prefixed (`cFileCat`), structs `s`-prefixed (`sCompressedChunkInfo`).
- Parameters are `p_name`, members `m_name`, tabs for indentation, no modernisation or bug fixes.
- The original was built without RTTI and without exception handling (no /GX), /O2, static multithreaded CRT.
- The game was built with VC6 SP5 (cl 12.00.8804, back end 12.00.8966, SP5 CRT). `tools/env.sh` uses
  `tools/msvc600-sp5` when present: the portable VC6 with the SP5 `VC98\BIN`, `LIB` and `INCLUDE` files
  copied over it, and SP5's `OS\SYSTEM\MSVCEP.DLL` installed as `VC98\Bin\C2.DLL`. Do not add the
  Processor Pack back end. Compiler version and optimisation flags have been ruled out as the cause
  of near-misses, so a diff means the source shape is still wrong.
- Never add original game data, the exe, string dumps or raw Ghidra output to the repo.

## Working in parallel

`src/stubs.cpp` / `src/stubs.h` hold `// STUB:` placeholders and provisional class declarations for
code nobody has decompiled yet. When several workers are active at once:

- Each worker owns its new `.cpp`/`.h` files and builds in a private directory with an explicit
  `LR2_ONLY` list (never the default glob, which would pick up other people's half-finished files).
- Do not edit `src/stubs.cpp`. Copy it to `src/stubs_<you>.cpp`, delete from the copy the stubs you
  are now implementing, and list the copy (not `stubs.cpp`) in `LR2_ONLY`. New stubs you need go in
  your copy. The integrator folds the copies back into `stubs.cpp` afterwards.
- In `src/stubs.h` and other shared headers, only touch the declarations of classes you own (adding
  members or methods you have evidence for); never reorder or reformat the rest.
- Do not commit; the integrator runs the full build and commits.

## Matching notes

- The toolchain reproduces the original's exactly, and optimisation flags have been ruled out. Never
  attribute a diff to "compiler version": a diff means the source shape is wrong.
- A function counts as matched only when reccmp reports 100%.
- Exception handling is off; do not add `throw()`. No `#pragma optimize`, and no inline asm unless
  the original is unmistakably hand-written assembly.
- Singletons are function-local statics (`static cFoo s_foo;` inside the accessor). reccmp cannot
  resolve their names, so such accessors sit around 70-78% even when the instructions are identical.
- When the original calls a singleton accessor before evaluating a method's arguments, store the
  accessor result in a local first: `cMemManager* mm = cMemManager::GetInstance(); mm->Free(p);`.
- Thread-shared flags are `volatile`. Destructors that callers `call` are declared out of line.
- 5- and 15-byte functions that are just `jmp` or `push; call; ret` are usually compiler-generated
  static-initialiser / atexit thunks. Do not annotate them; note the address in a comment.
- Call Win32 and CRT functions as the real thing. `notes/library_functions.csv` maps CRT/D3DX
  addresses to names; the exe's import table (pefile is in `.venv`) maps import slots to APIs.
- `ghidra_out2/vtables.csv` lists every vtable (address, slot count, slot functions);
  `notes/string_map.txt` lists every string reference as `<code address> fn=<function> <string>`;
  `notes/module_map.txt` summarises what lives in each 16 KB block of the exe.
- Layout of the exe: 0x401000-0x49a000 is game code, 0x49a000-0x519e90 is the engine, and everything
  from 0x519e90 up is CRT, D3DX and unwind helpers.
