# Running our code inside the original game

> **Internal page** (decompilation material): not for clean-side readers. See [internal/README.md](../README.md).

The decompiled source does not yet build a complete, working game on its own. To test it at run
time anyway, the project uses the approach of the re3/reVC projects. The original executable runs,
and our compiled functions are swapped in for the original ones while it runs, any subset at a time.
Everything we have not written, or have not enabled, stays the original's.

The harness has four parts:

- `hook/`: a separate build of the whole source tree as `lr2hook.dll`, with the same compiler flags
  as the matching build;
- a launcher, `lr2launch.exe`;
- a patch-table generator, `tools/hook_gen.py`;
- a driver, `tools/rt.sh`, that runs scenarios, bisects failures and reports coverage.

Nothing in the matching build changes, so byte-comparison results are unaffected by construction.

## Loading

The launcher starts the game suspended and patches the executable's entry point *in memory* with a
jump to a small stub. The stub loads the DLL, restores the entry bytes and jumps back. The DLL
therefore runs after Windows has loaded every imported DLL but before the C runtime's start-up and
all of the game's static initialisers. The file on disk is never modified, and no proxy DLL is
needed. The game's executable has no relocations, so its addresses are fixed.

The DLL does **not** run its own copy of our C++ static initialisers. They would only build dead
copies of globals, and some faulted.

## Every function exists twice

For each annotated function the generator decides one of two patches:

- **enabled and hookable**: a `jmp` to our version is written at the original address;
- **otherwise** (disabled, a stub, library code): a `jmp` to the original is written at our copy.

"Disabled" therefore means that the original runs everywhere, including through our vtables and from
our code. Only that makes per-function bisection meaningful.

A function cannot be hooked when:

- the original is shorter than the 5-byte `jmp`;
- another function starts inside those 5 bytes;
- the body is shared by folded functions;
- the address is annotated twice;
- the function still references game data that could not be redirected.

## Redirecting data

Our functions must operate on the *game's* globals, not on the DLL's copies. The generator walks the
DLL's relocation table and rewrites every absolute reference into a redirected range. The ranges
come from three sources:

1. **reccmp's pairs** of globals and vtables. Vtables are redirected too, so objects built by our
   constructors carry the game's vtable. They then have the same identity as the game's own objects.
2. **A name fallback** from the linker map, for globals reccmp does not pair.
3. **Operand pairing.** Our function's instructions are aligned with the original's, and absolute
   data operands are paired; all observations must agree. This recovers what the PDB does not
   contain at all, notably function-local statics and their guard flags.

Further mechanisms:

- **One-past-the-end pointers.** Loop bounds such as `&table[N]` lie outside the object, so they are
  redirected only when the original function uses the original end address. That rule is never
  applied to vtable ends or x87 memory operands, after it caused a bug (below).
- **CRT unification.** About 200 C runtime functions that both images contain are routed to the
  game's copy, so that our code shares the game's heap, stdio and locale. Without this, memory
  allocated by our `new` would later be freed by the game's heap.

## Instrumentation

- **Hit counters.** Hit counts live in shared memory. When the prologue can be relocated, a counting
  trampoline sits at our function's entry, so that our own direct calls are counted too; this covers
  4,147 of 4,173 hookable functions.
- **Crash capture.** A vectored exception handler records the exception code, `EIP` and registers,
  and the stack words that point into code. The words are mapped back to "ours" or "original"
  functions.
- **Unattended runs.** Message boxes are answered automatically. CRT runtime errors are captured.
- **Several instances at once.** Two named mutexes (the single-instance mutex and the input-poll
  mutex) are renamed per process. Read-only file opens get shared read access. Several game
  instances can then run side by side; up to 8 at once on the development machine.
- **Scripted input.** `GetAsyncKeyState` and the keyboard's `IDirectInputDevice8::GetDeviceState`
  are answered from a key script with times in game time. Background windows can be driven this way.
- **Clock control:**
  - `--fast` makes the movie player return immediately;
  - `--speed X` runs all game clocks X times faster;
  - `--fixed-step` gives a deterministic fake clock;
  - a "key clock" counts presented frames, so scripts stretch with slow loading.
- **Probes** read game memory at the timeout. For example, "game mode = 4 and race state = 2" checks
  that a run really reached a race and is not merely alive.

## Driver

```
tools/rt.sh build                        # DLL + launcher + patch table + static self-check
tools/rt.sh scenario boot|menu|race      # canned runs with coverage and a clean close
tools/rt.sh unit gameflow.cpp            # one unit on top of the known-good set
tools/rt.sh bisect [--repeat K]          # k-ary search for culprit units, then functions
tools/rt.sh visual menu                  # see "Visual comparison"
```

**Bisection** runs up to 8 candidate sets per round in parallel and caches every result, so it can
be resumed. Example: a crash when the front end loaded was narrowed from all 293 units to one
function in 34 launches.

**Coverage at the time of writing**, all hookable functions enabled:

| scenario | reached | functions run / enabled | units run |
|---|---|---|---|
| boot, 20 s | intro movies | 544 / 4,173 | 122 / 293 |
| menu | front-end main menu | 1,201 / 4,172 | 155 / 293 |
| race | an arcade race, accelerating | 2,328 / 4,173 | 240 / 293 |

## Visual comparison

Window capture of the Direct3D 8 window gives black frames. The DLL therefore hooks
`Direct3DCreate8`, `CreateDevice` (asking for a lockable back buffer) and the device vtable:

- **Screenshots.** `Present` copies the back buffer to a PNG at given times. A burst of frames per
  time point covers animations.
- **Draw-call trace.** For a frame, every `Clear`, viewport, transform, render-state and
  texture-stage change, texture binding and `Draw*Primitive*` is written as numbers and hashes only,
  never pointers. Each texture is identified by a hash of its content. Each draw records its
  primitive type, vertex format, bounding box, and position, colour and texture-coordinate hashes.
- **Comparison.** Two runs with no hooks give the reference, and a third with hooks is compared
  against it:
  - **Pixels.** A test pixel differs only if it differs from *every* reference frame. Regions where
    the two references disagree are masked.
  - **Traces.** The test frame's draws are aligned with the reference's and the first differences are
    listed by category: missing, extra, position, colour, texture coordinates, texture, state.
- **Visual bisection** finds the function that makes the picture differ. It needs repeats, because
  start-up timing is not fully deterministic.

### Headless mode (null Direct3D 8)

With the display asleep the real runtime offers the game no usable adapter: `cDisplay::Init` keeps no
adapter after `EnumAdapters` and the game quits cleanly after about 1.5 s with no frame. Headless mode
(`--headless` on any `tools/rt.sh` launching command, env `RT_HEADLESS=1`; the default of
`tools/rtgate.sh`, so of land and ship) makes the `Direct3DCreate8` tap return a null implementation
(`hook/nulld3d8.cpp`, compiled into lr2hook and lr2tap):

- Every adapter answer (count, identifier, caps, modes, display mode, the CheckDevice* grids,
  available texture memory, `ValidateDevice`) is replayed from
  `$LR2_SHARED/build-hook/d3d8_capture.txt`, recorded once on the real device with
  `tools/rt.sh d3dcapture` (display awake; machine-specific, not committed). A query that is not in
  the capture is logged as `ND    UNSEEN` and fails.
- Resources live in system memory, so uploads, `Lock`, `UpdateTexture` and the trace's content hashes
  work. The lockability of DEFAULT-pool resources follows probes recorded on the real runtime. Draws
  and `Present` do nothing, and `CreateDevice` sets the FPU control word as the real runtime does.
- State traces and draw-call traces are identical to the real device's: every gate check was
  compared directly, and the known-bad changes fail identically. Screenshots are black, so the pixel
  oracle needs `--real-display`; headless visual checks use the trace only. The gate runs about 3 to
  4 times faster. Details: notes/workers/nd1.md.

What it found on the main menu:

- The pulsing selected item was invisible. A harness bug redirected a `double` constant onto two
  adjacent original floats.
- Carousel icons were misplaced. Operand pairing had mapped our 0.5 to the original's 1/3. Read-only
  data now pairs only with an original location holding the same bytes.
- One sprite was drawn 1.6 pixels too tall. This was a real source bug, found from the trace's
  bounding boxes.

## Bugs found this way

**Source bugs:**

- A placeholder class with the wrong base meant a whole character-database loader never ran. Found
  by bisection.
- A function annotated as a constructor was really the compiler-generated dynamic initialiser of a
  global: the original had inlined the constructor, and the C runtime called it with a garbage
  `this`.
- An exit-time crash came from an `atexit` destructor written as a member function.
- An empty generated stub stood in for a function that removes bodies from the collision world.

**Harness bugs:**

- reccmp pairs the two images' entry points, so the DLL's own entry was patched to the game's. Every
  new thread then re-ran the game's C runtime start-up.
- Several one-past-the-end and constant-pairing errors, described above.

**Rule of thumb.** When the same configuration fails only sometimes, suspect the harness first.

## Open problems

- With all functions enabled, the player's car leaves the track at high speed: a physics or collision
  difference not yet located.
- Some launches with movies skipped never draw anything, even when the only enabled function is never
  called. This is an unexplained start-up race.
- The menu background colour differed in early visual runs; not yet re-checked after the harness
  fixes.
