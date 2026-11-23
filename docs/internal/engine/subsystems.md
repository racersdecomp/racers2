# Subsystems

> **Internal page** (decompilation material): not for clean-side readers. See [internal/README.md](../README.md).

A tour of the engine's main subsystems as far as the decompiled code establishes them. Addresses
are original virtual addresses. Purposes marked [inferred] are guesses from use. Class names follow
the conventions in [objects.md](objects.md#where-the-class-names-come-from).

## Memory

`cMemManager` is a lazily constructed singleton (0x4a3ed0).

- **The heap.** At start-up it takes one `GlobalAlloc` block of the size the application asks for
  (25 MiB in this game), 16-byte aligned. If the allocation fails it retries with 0x2000 bytes less
  each time.
- **Free list.** Kept in address order. Allocation units are 16 bytes, with a 16-byte header per
  block.
- **API:**
  - `Alloc(size, tag)` (0x4a4050) searches from the front of the heap;
  - a second allocator (0x4a40d0) searches from the back. It is used for temporary buffers, such as
    the copy of a whole world file during loading. A log string calls the arrangement a "double
    ended memory system".
  - `Free` is at 0x4a4150.
  - Global `operator new` and `delete` route here with the tag "Memory for New".
- **Tags.** Every allocation carries a descriptive tag string. The tags are ignored at run time, but
  they are one of the decompilation's best naming aids.
- **CRT mode.** A flag switches all allocation to the C runtime's `malloc` and `free`. It is used
  while movies play and while sound drivers are destroyed.
- **Re-entry check.** Entry and exit check a plain (non-atomic) busy flag and only *report* re-entry
  ("Thread overlap, make this wait till its ok"). There is no lock.
- **Pre-faulting.** One function touches every byte of the heap [inferred: to fault the pages in].

## Timing

- **`cTimer`** (a function-local static, accessor 0x4b2960) is based on the CPU's time-stamp
  counter.
  - Its constructor raises the process to high priority. It measures 250 ms with
    `QueryPerformanceCounter` (falling back to `timeGetTime`) and counts `RDTSC` ticks over that
    interval to calibrate.
  - It then runs a short floating-point benchmark [inferred: a CPU speed rating used for detail
    defaults].
- **Multimedia timers.** A wrapper (`cMMTimer`) around `timeBeginPeriod` and periodic `timeSetEvent`
  timers also provides named-mutex helpers.
- **Simulation clock.** A fixed 30 Hz step driven by the controller manager's clock; see
  [boot-and-main-loop.md](boot-and-main-loop.md#timing-model).

## Display and rendering

- **`cDisplay`** is one very large global object (vtable 0x535554, 0xC7F2C bytes) that wraps a
  Direct3D 8 HAL device. D3DX8 is linked statically.
- **Renderer view.** Set up at 0x4be0a0. It holds:
  - tables for 0x7D materials, 0x340 texture entries and 0x20 animated texture sequences;
  - three render-group caches [inferred: batching by material and state].
- **Textures** are loaded as described in [spec/formats/textures.md](../../spec/formats/textures.md).
  Animated textures (`.IFL`) and video textures are separate texture classes.
- **Models** ([spec/formats/models.md](../../spec/formats/models.md)) are drawn through model instances held by
  objects.
- **Draw order.** The draw pass (0x4aa8e0) runs once per frame over the object list.

## Sound

- **Sound manager.** `cSoundManager` has 12 voices.
- **Output device.** An abstract output device has three implementations: mono, stereo and 3D. Each
  creates its own DirectSound 8 object. The quality mode chooses between them.
- **Effects** are loaded from `.aif` (or RIFF WAVE) files, as described in
  [spec/formats/audio.md](../../spec/formats/audio.md).
- **Music** comes from MS-ADPCM WAVE streams decoded on a worker thread, or from CD audio through
  MCI.
- **The Ogg Vorbis player** feeds a streaming buffer. The source calls it the commentary player
  [inferred].
- **Reverb** is controlled by an object of its own (the "ReverbManager").

## Input

- **Devices.** An input manager (vtable 0x535914) owns DirectInput 8 keyboard, mouse and joystick
  devices; joysticks get force-feedback effect objects.
- **Controllers.** Game-side input goes through **controller records** held by a controller manager
  (vtable 0x535f84). Each record maps device inputs to game controls through bindings. Each record
  also has a 0x10000-byte history buffer, which can be saved and loaded with command-line switches
  [inferred: input recording for replay or debugging].
- **Polling.** The poll does not run on the main thread. A periodic multimedia-timer callback, every
  28 ms (1000/30 − 5), try-locks a named mutex, `ATDControlInterfacePollMutex`, and samples the
  devices for each new input frame (0x4b9500, 0x4b95b0, 0x4b85a0). The input frame count is the
  clock the fixed-step simulation follows.
- **[run]** The mutex is named session-wide. Two game instances therefore contend for it: one
  instance's poll then saw a half-built timer and crashed. The runtime harness gives each instance
  its own mutex name. The front end and the races read the keyboard through DirectInput; only the
  movie skip uses `GetAsyncKeyState`.

## AI

- **Track data.** An AI supervisor with sections and quads, plus kill spheres and kill boxes
  (volumes that reset racers [inferred]). The names come from factory strings.
- **Drivers.** AI agents drive the cars. Mech and character variants exist, and per-mode AI exists
  for battle and bonus games.
- **Unsettled naming.** Two AI base-class names in the source, `cAIController` and `cAIObject`, have
  not yet been reconciled with the factory name `cBergAIObject`.

## Physics and collision

- **Per step.** Each simulation step calls a physics method on every physical object (0x4e6a00).
  Then 0x4e67c0:
  1. runs the AI manager's tick;
  2. synchronises the collision bodies;
  3. collects contacts;
  4. applies a global list of constraints and forces;
  5. calls each object's post-physics hook.
- **Collision services.** Three singletons, created by the game manager: a collision interface, a
  collision world (a grid of 0x20 cells per side with a half-size of 725 units), and a contact
  buffer.
- **Broad phase** is a sweep-and-prune over sorted lists ("scList32").
- **Narrow phase.** There are collision grids (`cCollisionGrid`) and collision trees loaded from
  models (`COLD` chunks).
- **Rigid bodies.** `cMobilePhysics` (constructor 0x4a6070) is a rigid body that can be attached to a
  parent body. Cars, wheels, skeletons and cameras derive from it.
- **[run]** With all of the project's functions substituted, the player's car leaves the track at
  high speed. Some physics or collision function in our code still behaves differently, and it has
  not been located yet.

## Cameras

`cCamera` is both an object and a rigid body (a `cObject` and a `cMobilePhysics`). The game manager
holds three. Cinematic cameras and targets, and a camera director, drive cut-scenes.

## Game flow, front end and HUD

- **Game flow.** A game-flow object ("Secondary Manager") runs the top-level sequence. Its states:
  start, disc wait, menus, load/save/settings states, car builder and set-up, restart, idle.
- **Front end.** The "Menu Manager" keeps a stack of screens built from menu-item widgets: choices,
  sliders, toggles, numbers, name entry and so on.
- **HUD.** The HUD manager draws the race overlay from a sprite table and text slots.
- **[run]** The runtime harness drives the front end with scripted keys from the main menu to an
  arcade race.

## Network

See [network.md](network.md).
