# Boot sequence and main loop

> **Internal page** (decompilation material): not for clean-side readers. See [internal/README.md](../README.md).

What the executable does from process start to the first rendered frame, and what happens in each
frame afterwards. Everything here is read from the decompiled code (addresses given). The runtime
harness ([../tooling/runtime-hooking.md](../tooling/runtime-hooking.md)) confirmed the order by running
the game with our code substituted. Where it observed something, that is marked **[run]**.

## 1. Static initialisers

The C runtime's start-up runs the C++ dynamic initialisers of every unit before `WinMain`. In this
game they do real work:

- **Constants.** Almost every unit has its own initialiser for a copy of the maths header's `2π`
  constant.
- **Factory registration.** Every object-factory global registers itself in a factory table of 80
  entries, sorted by class name with a case-insensitive comparison (constructor 0x4bd200, insertion
  0x4bd0d0).
- **The game manager.** The game manager object (0x5543f8) is a global, constructed here. Its base
  constructor already inserts it into the object list.
- **The object list before the heap.** The object list can accept objects before any heap exists
  because it starts on a static 32-entry array. Once the memory manager is valid, it moves to a heap
  block ("Main Object List") sized by the application object (1,500 entries).

**[run]** The initialiser order matters: when a harness bug made the start-up code run twice, the
factory table overflowed.

## 2. The application object

An accessor (0x49a760) returns a function-local static application object (vtable 0x534994). It
derives from an engine base class (vtable 0x534a2c). Its virtual methods supply the per-game
configuration:

- the window title;
- the heap size: 0x1900000 bytes = 25 MiB;
- the simulation rate: 30 per second;
- loading and saving the settings file;
- a rendering-options dialog backed by the registry;
- a flag that is clear in the shipping game [inferred: development build; when set it opens an
  extra editor child window and bypasses the archive].

## 3. `WinMain` (0x4c3040)

In order:

1. **Single instance.** It creates the named mutex `"Saracen II"`. If that fails, or the mutex already
   exists, it finds the window of class `"Saracen II"`, restores it and brings it to the front, then
   exits.
2. **Process set-up.** It installs an unhandled-exception filter and calls `CoInitializeEx`.
3. **Heap check.** It checks that the memory manager obtained its whole heap; if not, it exits.
4. **Application hook.** It calls an application hook, then stores the instance handle, the window
   procedure and the lower-cased command line (0x4b4690).
5. **`/backlevel`** changes the working directory to the parent.
6. **Devices.** It starts the engine's devices (0x4f6310, below), then another application hook.
7. **Sound manager.** It creates the sound manager. `/highqualitysound` or `/lowqualitysound`
   selects its quality mode.
8. **The main loop.**

## 4. Device start-up (0x4f6310)

1. **Renderer.** The renderer's set-up (0x4be0a0) ends with `cDisplay` initialisation (0x4ac130).
   That function:
   - creates the window (class `"Saracen II"`; a top-most popup when full-screen);
   - calls `Direct3DCreate8`;
   - creates a HAL device.

   Display switches are read here: `/width /height /bpp /hz /device /wireframe /windowed /options`.
2. **Input.** `DirectInput8Create`, then keyboard and mouse devices (foreground, non-exclusive), then
   joystick enumeration (0x4aed30).
3. **Controller manager.** It starts with a rate of 30 (0x4b7c50). This starts the input poll timer
   ([subsystems.md](subsystems.md#input)).

DirectSound is created last, by the sound manager's constructor in `WinMain`. It creates one of
three output drivers (mono, stereo, 3D) according to the configured mode.

On exit, the shutdown function (0x4f6360) releases these in this order: memory, object list, sound,
controllers, input, renderer.

## 5. The disc check and the intro movies

These run as the first states of the game-flow object, not in `WinMain`.

- **Disc check (0x40a6d0).**
  - It reads `CDpath` from the registry and requires `<CDpath>language\export.Swe` to exist on a
    drive of type CD-ROM.
  - It is always active in the shipping build.
  - **[run]** Without the disc, the game waits at the insert-disc screen in game-flow state 1.
- **Intro movies (0x40a440).**
  - Three MPEG-1 splash movies play from the movies path; only the first cannot be skipped.
  - The player (0x499500) builds a DirectShow graph: the system MPEG-1 splitter, a DirectSound
    audio renderer, and the game's own video renderer derived from the DirectShow base class
    `CBaseVideoRenderer`, which draws into a texture.
  - Escape (polled with `GetAsyncKeyState`) skips a movie.
  - While a movie plays, the memory manager is switched to the C runtime's `malloc` and `free`.
  - **[run]** Confirmed with our DirectShow and movie-renderer code substituted.

## 6. The main loop

`WinMain`'s loop:

- **Message handling.** It uses `PeekMessage`; the application can ask for `GetMessage` instead,
  but the game does not. Messages are passed through an application filter before
  `TranslateMessage` and `DispatchMessage`. **[run]** Because the loop always peeks, the game keeps
  running when its window is in the background, which the harness relies on.
- **Frame step.** When there is no message (or the application asks for a frame) and the window is
  active, it checks F10 (screenshot) and runs one frame step (0x4a3aa0).

## 7. One frame (0x4a3aa0)

Profiler scopes named in the code are given in quotes.

1. "Total Time" scope opens.
2. The x87 precision is set to 24 bits (single precision, 0x4e7b10). This is the same setting
   Direct3D uses by default.
3. **Fixed-step simulation loop.** It runs while the frame timer (0x4a3840) says the simulation is
   behind the input clock:
   - "Move All Time": the per-object physics step (0x4e6a00), then collision and constraint
     resolution (0x4e67c0);
   - "Update All Time": every object that is not frozen receives its per-tick virtual update
     (0x4a36c0);
   - the simulation tick counter is incremented.
4. "Update Sound Time": the sound manager's update.
5. Pause handling. The physical and collidable object lists are rebuilt if invalid.
6. **Render** (0x4aa8e0), once per frame whatever the number of simulation steps, then an
   application hook.

### Timing model

- **Fixed simulation step.** The simulation advances in fixed steps of 1/30 s. The frame timer
  compares the number of simulated ticks with the controller manager's clock, which the input poll
  advances. It returns "run another step" while the simulation is behind. The game therefore catches
  up after slow frames, with `dt` capped at about one second.
- **Variable-rate rendering.** Rendering happens at whatever rate the machine achieves.
- **Determinism.** This structure, a fixed step driven by an input-frame clock, is what the
  unreleased network mode's lockstep relies on ([network.md](network.md)).
