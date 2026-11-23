# How this code was written: a portrait of the developers' style

> **Internal page** (decompilation material): not for clean-side readers. See [internal/README.md](../README.md).

This page describes how the original source of LEGO Racers 2 was most likely written, from the
architecture down to instruction-level habits. It is built from three kinds of evidence, and every
claim carries a tag saying which:

| tag | meaning |
|---|---|
| **[S]** | source form proven by byte-identical functions: our C++ compiles to exactly the original bytes, so (where the form changes the generated code) the original source had that form |
| **[B]** | measured in the original binary (instruction statistics, call graph, vtables, link order, strings), independent of our source |
| **[D]** | read from the shipped game data or from strings in the executable: original text written by the developers |
| **[W]** | weaker: inferred from near-matches, from forms that do not change the generated code, or from small samples |
| **[speculation]** | an interpretation of the evidence, offered as such |

Numbers refer to the tree of 2026-11-15: 5,959 functions in the game's own address range, 4,141
implemented, 2,992 byte-identical; statistics over "matched functions" use the 2,903 of them that
lie outside the units dominated by third-party code. The executable has no debug information, so
function, member and file names used here are the decompilation's unless they are quoted strings.
A short version written for people doing matching work is kept in the project notes (the "style
guide for matching"); its rules and their validation are summarised in section 9.

The people who wrote this code shipped a large game on a fixed date. Where this page points at
duplicated code, leftovers or shortcuts, it does so because those are the most informative traces
of how the work was done, not as criticism.

## Summary

1. **Two code bases, cleanly layered.** A game ("Game Code") of about 144 source files was linked
   as objects in project order; the "Saracen II" engine of about 130 files was a **static library**
   whose members appear in the order they were first needed. The engine never calls game code
   directly; it reaches it only through virtual interfaces.
2. **One object model for everything.** Objects are created by class-name string from description
   records, registered in one sorted list, and driven through a 20-slot virtual interface with
   two-phase construction. Managers are objects too.
3. **Plain, C-flavoured C++.** No STL, no exceptions in game code, no `bool` to speak of, integers
   for flags and predicates, fixed-size arrays with a count, 24-character name structs, hand-written
   containers. Floats are single precision throughout.
4. **Header-heavy.** Small vector classes, accessors, and constructors live in headers and are
   inlined; every source file includes a maths header that defines a `2π` constant per file.
5. **Write it out rather than abstract it.** Large functions are large because similar stanzas are
   written out one after another. Whole classes were duplicated and adjusted. Members and globals
   are spelled out at every use rather than cached in locals.
6. **Style differs measurably between the game side and the engine side**, and between
   neighbourhoods of files, in constructor style, loop habits, use of short integers, hand-written
   assembly, and how functions exit. The differences are consistent with several authors, but they
   do not resolve into named individuals and we make no such attribution.

---

## 0. Ground truth: one original source file

The game's data contains, by accident, a snapshot of one original C++ source file: the keyword
tables for the cut-scene script parser, shipped as a text file among the scripts. **[D]** It is
255 lines, carries a version-control header (revision 39, dated late April 2001, about five months
before release; the header format is that of Visual SourceSafe keyword expansion), and ends with
the one function in it. It is the only original source text we have, so it is worth reading
closely. (The author's name in its header is deliberately not reproduced here.)

Its include block has eight lines: the engine's umbrella header reached two levels up in an `Engine` folder (`Liquid Engine.h`), the game's own `LegoRacers2.h` one level up, then one `<Folder> Includes.h` header for each of the game folders `Cinematics`, `NPC`, `Animation Scripting`, `Game Control` and `Effects`, and finally the C string header with a trailing comment naming the one function it is needed for.

Its single function selects a table with a `switch` (one `case ... break;` per table and a `default`), then walks the chosen table with a `while` loop over a pointer until an entry with a null key, comparing the member keyword buffer against each key with `strcmp` and returning the entry's value on a match; if nothing matches it runs a debug-only statement wrapped in a `DBG( ... )` macro and returns a named "invalid key" constant. (The file itself is game data and is not reproduced here.)

**Provenance.** Our version of that function (annotated at 0x47cb60) was written from the compiled code alone and committed on 14 November 2026 (commit 74d44d6); the shipped source snapshot was first noticed a day later, on 15 November 2026, while this page was being researched. The agreement between the two is therefore an after-the-fact check of the method, not the result of consulting the original text. The snapshot has been used only for the facts it reveals (folder and header names, naming conventions, the overall shape of one function); none of its text is reproduced in this repository.

What this one file establishes **[D]**:

- **Tree layout.** `…\Engine\` beside `…\Game Code\`; the engine is included through one umbrella
  header, the game through `LegoRacers2.h`, and each game folder has a `<Folder> Includes.h`
  aggregator. Real folder names: `Cinematics`, `NPC`, `Animation Scripting`, `Game Control`,
  `Effects`. The engine's umbrella header is called `Liquid Engine.h`, although the executable's
  window class is "Saracen II" and the application base class's default window title is
  "NextGen Game": the engine had more than one name over its life.
- **Formatting.** Tabs; braces on their own lines; spaces inside parentheses; unbraced
  single-statement `if`; pointer star attached to the name (`KeyValuePair *pairs;`); banner
  comments with dashed rules; a file header naming the file and its purpose.
- **Naming.** Classes `cPascalCase` (`cEventList`); methods `PascalCase` (`ValueForKey`; a memory
  tag elsewhere names `cEventList::Build`); members `m_PascalCase` (`m_Keyword`); locals and
  parameters `lower_snake` (`token_type`, `pairs`); file-scope tables `PascalCase` without prefix
  (`NPCTokens`); enumerators with a `t` prefix (`tNPCSparky`, `tStoryScriptSandyIntro`); macros and
  constants `UPPER_SNAKE` (`NPC_TOKENS`, `INVALID_KEY`); fixed-width typedefs (`SINT32`; a memory
  tag mentions `UINT16`); `NULL` for null pointers.
- **Debug macro.** `DBG( … )` wraps debug-only statements and compiles to nothing in the shipped
  build (the function in the executable has no trace of the call).
- **Idioms.** A local declared uninitialised at the top and assigned in every `switch` arm; a
  null-terminated table walked with a pointer in a `while` loop; an early `return` from inside the
  loop; a sentinel return value.

It is also an independent check of the matching method. The compiled function (0x47cb60, 168
bytes) had been reconstructed to a byte-identical match before this file was noticed. The
reconstruction has the same structure statement for statement: an uninitialised pointer local, a
`switch` with one `case` per table in the same order as the original (0, 3, 2, 4, 5, 6, 7, then
one added later, `default` last), a `while` loop on the entry's key with `strcmp` and an early
return inside, the pointer increment, and `return -1`. The differences are exactly those that
cannot be seen in compiled code (names, `!strcmp(…)` against `strcmp(…) == 0`, brace placement)
plus one real change between the snapshot and the shipped code (the keyword buffer became a
global, and one table was added). **So a byte-identical match does recover the original's
statement structure**, which is the assumption the [S] tag rests on.

---

# Part I: high level

## 1. Architecture and layering

### 1.1 What the link order says

The original link order is recoverable because every compilation unit begins with a 15-byte
dynamic initialiser for a `2π` constant from the maths header ([S]: reproduced by an ordinary
`static const float` in a header). That gives 276 units **[B]**. Their order has a sharp structure:

| position | units | content | functions | bytes |
|---|---|---|---|---|
| 0-143 | 144 | the game: car builder, managers, front end, HUD, hub area, vehicles and characters, AI drivers, cinematics, effects, events and cut-scenes, weapons, network game layer, bonus games, movie player | about 3,250 | about 590 KB |
| 144 | 1 | the game's application object, followed by the DirectShow base classes (SDK library code) | 308 | 29 KB |
| 145-275 | 131 | the engine: names, files, object list, memory, maths, bodies, models, display, sound, input, network session, cameras, terrain, splines, renderer, device drivers, collision, hulls; with the Ogg Vorbis decoder embedded | about 2,400 | about 460 KB |

Three independent measurements say that the engine was a **library** and the game a set of
**objects listed in a project** **[B]**:

- *Direction of calls.* Counting direct calls between units: game → engine 4,982, engine → engine
  2,812, game → game 2,123, engine → game 257. Of those 257, all but a handful go to the application
  unit or to 26 tiny functions (median 30 bytes) that sit in game-side units but are plainly engine
  header inlines: the type-id constructor (called from 89 units), the vector dot product, the
  vector `*=`, `+=`, `-=` operators, small struct constructors. They are out-of-line copies of
  inline functions, and the linker keeps the copy from the first object that emitted one, which is
  always a game object because those are linked first. Apart from those, **no engine function
  calls a game function directly.** The engine reaches the game only through virtual calls: the
  application object's 38-slot interface, object factories, and the object interface.
- *Order of the engine units.* For each engine unit take the earliest unit (in link order) that
  calls into it. Along the engine's link order that "first needed by" position rises steadily
  (rank correlation 0.84 over 113 units): the engine begins with the name class, the file
  catalogue, the object list, the memory manager and the maths functions (all first needed by the
  very first game file) and ends with the hull-geometry code that only other engine code uses. That
  is how a linker lays out members pulled from a library. The same statistic inside the game side
  is 0.61, and the game side shows a different regularity instead:
- *Order of the game units.* Where original names are known from strings (factory class names,
  manager instance names, the one leaked path), runs of neighbouring units are **alphabetical**:
  `Award Display, Bonus Vortex, Foyer…, Golden Brick, …, MiniFig`; `Flare, …, Reverb`;
  `Lego Brick, Lego Car, …, Lego Terrain, Lego Wheel, …, The Pits, Thruster Mobile`;
  `Berg AI, Bonus AI, Car AI, Mech AI`; `Clouds, Rain, Snow, Sun Flare`;
  `Dust Puffs, Effects Manager, …, Fire Work, …, Geyser, Laser, …, Shooting Stars, Skid Mark, …,
  Wave, Wind`. The runs restart at subsystem boundaries, and the runs themselves are not in
  alphabetical order (the effects run comes long after the front end). That is the shape of a
  Visual C++ 6 project with folders: files sorted inside each folder, folders in the order they
  were created. **[W]** for the interpretation; the runs themselves are **[B]**.

So the engine/game boundary is a real, enforced one: a separately built library with a narrow
virtual interface upwards. **[B]** The application unit sits between the two: the game's
application class derives from an engine base class with no pure virtuals (38 slots, 18 overridden)
and supplies the window title, heap size (25 MiB), simulation rate (30 Hz), settings load/save and
the rendering-options dialog.

### 1.2 Subsystems and their dependencies

Blocks of neighbouring units, with their direct calls to other blocks **[B]** (block boundaries are
ours, chosen at the alphabetical restarts and obvious topic changes):

| block (game side) | units | functions | KB | main targets of its calls |
|---|---|---|---|---|
| car builder | 8 | 122 | 19 | engine core |
| game managers (game, race, battle, attract, pause, start lights, progress) | 8 | 283 | 46 | overlay/sound, engine core, HUD, front end |
| front end menus | 14 | 382 | 96 | overlay (683 calls), engine core, managers, HUD |
| HUD | 13 | 273 | 55 | overlay, engine objects, engine core |
| hub area and characters | 8 | 155 | 17 | engine core |
| LEGO car, bricks, wheels, minifigs, AI world | 14 | 430 | 82 | engine core, engine objects, AI track |
| AI drivers | 4 | 105 | 31 | engine core, AI track |
| cinematics | 10 | 180 | 19 | engine core, engine objects |
| scrolling menus and builder screens | 8 | 174 | 40 | overlay, car builder |
| effects and weather | 23 | 331 | 65 | engine core, engine objects, particle pool |
| events and cut-scenes | 8 | 199 | 21 | engine core, vehicles, cinematics |
| weapons and pickups | 14 | 395 | 70 | engine core, engine objects |
| network game layer and chat | 2 | 59 | 7 | front end |
| bonus games | 7 | 138 | 15 | engine core, overlay |

| block (engine side) | units | functions | KB |
|---|---|---|---|
| core: names, file catalogue, object list, memory, files, maths, bodies | 7 | 180 | 19 |
| model, model instance, object rendering, debug output, display | 5 | 159 | 29 |
| sound manager, network session, timer, overlay (2D sprites and text), window | 6 | 221 | 23 |
| AI track data, localisation, controllers and input polling, random numbers | 6 | 130 | 18 |
| "objects": camera, checkpoints, general mobile, factories, particle pool, lights, textures, skeleton, font, terrain, wheel, car, constraints, waterfall, splines, occlusion, collision bodies | 32 | 543 | 121 |
| renderer: textures, draw submission, render state, layers, profiler, platform, buffers, terrain rendering | 16 | 293 | 77 |
| input devices, sound devices and streaming, network transport, timers | 15 | 236 | 33 |
| collision, animation, water, lighting, debug shapes, hull geometry | 41 | 441 | 87 |

The most depended-on units are all engine units: files (called from 174 units), names (114),
maths (88), object list (84), file catalogue (76), textures (64), factories (61), sound manager
(43), random numbers (43), and the 2D overlay (38 units, 1,484 calls: the whole front end and HUD
are drawn through it). On the game side the hubs are the game manager and the game-flow state
machine, each calling into 49 other units. **[B]**

### 1.3 Reused engine code versus code written for this game

Evidence that the engine predates this game and was carried forward **[B]** unless marked:

- **Genericity.** The engine knows nothing about bricks, minifigs or tracks. Its object classes are
  generic (`cGeneralMobile`, `cGeneralStatic`, `cTerrain2`, `cSpline`, `cWaterFall`, `cCamera`,
  lights, checkpoints, AI sections and quads). The LEGO-specific classes derive from them on the
  game side (`cCar` → `cLegoCar`, `cWheel` → `cLegoWheel`, `cTerrain2` → `cLegoTerrain`).
- **Version suffixes and file magics.** `cTerrain2`; model files `MDL0`, `MDL1` and `MDL2` are all
  still accepted, with an older, smaller material record; geometry chunks `GEO0` and `GEO1`; the
  world-file magic is `RC2W`, which the loader does not check. [speculation] `RC2W` reads like
  "Rollcage 2 world", which would fit the studio's previous racing games; nothing else in the
  executable names an earlier game.
- **Console traces.** The code base was shared with the PlayStation 2 version at source level:
  the executable contains the PS2 disc serial prefixes and numbers for the European and American
  releases, passed to a "disc/save" platform object whose PC implementation does nothing; a
  development-kit host path (`host0:..\`) handed to the sound manager; controller-glyph codes for
  PlayStation buttons in the text system; a memory-card-style save browser. Models may carry a
  `P2G0` chunk that the PC renderer declines; sound effects are named `.vag` (the PlayStation
  ADPCM extension) at every call site and the sound manager rewrites the extension when loading;
  HUD assets for the bonus games live in a `PC` sub-folder. **[D]**
- **A generic application base.** The engine's application class has its own defaults (window
  title "NextGen Game", 60 simulation steps a second, a 28 MiB heap) which the game's class
  overrides (30 steps, 25 MiB, 1,500 objects). **[D]**/[S]
- **The editor was the same program.** One application virtual is an "editor build" flag that
  returns 0 in the shipped game and gates about 60 call sites: a child window for the render view
  (its window text is "I love this editor"), loose files instead of the archive, fatal
  out-of-memory, validation of texture files, drawing of AI track and checkpoint helpers with
  `Game Data\Editor Only\…` models, per-frame object-list rebuilds, terrain and collision
  regeneration. The terrain compiler and the occlusion generator (with a "minutes left" progress
  message) and a texture option-file reader are still in the executable. The level editor was
  this engine run with the flag on. **[D]**/[S]
- **Unused generality.** Three object-interface slots have no override anywhere and one of them
  guards a multi-pass physics relaxation loop that therefore never runs (section 2.2); the factory
  interface has two enumeration slots used by a handful of classes [W: editor support]; factory
  classes exist that no shipped world uses (a vertex-buffer object, two force objects, a merged
  static object, the geyser and laser effects).
- **Special cases by name** in otherwise generic code show where data and code met late: the
  camera factory renames "Camera (2)" to "Camera 2"; the stomper mech picks its type from the
  prefix of its object name (BLUE, BEAST, HOPPER, TREX, STEG) and hard-codes a sound set per type;
  the world loader drops every record of one AI class by string compare (shipped worlds still
  contain them); one default editor world name is special-cased in a script path. **[D]**/[S]
- **The network layer** is engine code (a DirectPlay 8 session class and a lockstep input exchange
  in the controller layer) with a thin game-side page on top; the game shipped without a reachable
  multiplayer menu. See [network.md](network.md).
- **Two debug conventions.** Engine classes report through a message function with strings in the
  style `cFileCat: Too many files`; only the commentary/streaming player uses hard `int 3`
  breakpoints (7 sites in one unit, none elsewhere).

Code that looks written for this game, late, or bolted on **[B]/[W]**:

- The whole game side, obviously; within it the bonus games, the weapons and the network test page
  are the most self-contained.
- **Class duplication.** The mech AI driver is a copy of the general AI controller with different
  constants: six pairs of large functions (up to 433 instructions) are near-identical between the
  two units. The model-select and icon-select HUD pages, rain and snow, the mono and stereo sound
  drivers, and the five bonus-game modes are similar pairs or families (section 5.4).
- **Hard-coded content tables** in code: the credits (159 text items built by one function), the
  car-builder icon table (a 3.8 KB initialiser), per-weapon spawn counts, per-level names.
- Things done carefully: the memory manager (tagged allocations, double-ended heap), the fixed
  30 Hz simulation driven by an input-frame clock (which the lockstep design depends on), the
  factory/description system, the layered world loader, and the profiler scopes around the frame.

## 2. The object model as a design philosophy

### 2.1 The idea

Everything that exists in a running game is an object with a name, created from a **description**:
a plain struct beginning with flags, a 24-character instance name and a 24-character parent name,
followed by class-specific fields. Level files are lists of (class name, description size,
description) records; a **factory** per class, registered at start-up under the class-name string
(`"cCar"`, `"cGeneralStatic"`, `"cWorldRain"`, about 57 of them), turns a record into an object.
The same constructors are used directly by code: managers build a description header on the stack
(`flags, name("Race Manager"), parent name`) and call `new cX(&header)`. **[S]**

Consequences that show the designers' priorities:

- **Data-driven worlds, code-driven managers.** What is in a level is decided by data and resolved
  by name at run time (parents are found *by name string* during initialisation; "failed to find
  the parent object in the list!" is the error). Which managers exist is decided by code.
- **Strings as the universal glue.** Class names, instance names, parent links, events ("HIT A
  RACER", "PLAYER FIRES WEAPON" are delivered as 24-character names and compared by value), memory
  tags ("Rain drops", "Shadow face info"), texture and sound paths at each call site. Lookups are
  linear or binary searches over small arrays. This is a team that preferred being able to read a
  dump over saving a string compare.
- **Size is carried but not trusted.** World records carry the description size and every factory
  ignores it (all 73 factory create functions take it as an unused parameter) **[S]**; most classes
  add one virtual that returns `sizeof` the class, and nothing calls it **[B]**. Both look like
  hooks for tooling (an editor, a memory report) rather than for the game. [speculation]

### 2.2 The base interface

`cObject`'s vtable has exactly 20 slots; 128 vtables belong to the family; 82 classes derive from
`cObject` directly and the deepest chain is five levels. **[B]** What each slot is for, from the
base implementation, all overrides and the callers:

| slot | role | overridden by (of 128) | notes |
|---|---|---|---|
| 0x00 | destructor (scalar-deleting in every table) | 75 | destructor bodies are nearly empty; clean-up is in 0x1C |
| 0x04 | set transform: push a position and rotation into the model instance | 3 | called when interpolating bodies for drawing |
| 0x08 / 0x0C | attached to / detached from a parent | 2 | wheels only |
| 0x10 | **initialise**: second-phase construction; resolves the parent by name, loads resources, marks the object initialised | 110 | called by the object list for new objects and explicitly by creators |
| 0x14 | "re-initialise on restart?" (base returns 1) | 35, all returning 0 | persistent infrastructure opts out |
| 0x18 | **per-tick update** | 84 | called for every object not flagged frozen |
| 0x1C | **release**: drop resources and children while the object still exists | 97 | called at level unload and before `delete` |
| 0x24 | physics: compute forces and accelerations | 20 | runs first, in list order |
| 0x20 | physics: integrate (for a camera: update the rig) | 22 | runs second, in reverse order |
| 0x28 | unused hook | 0 | |
| 0x2C | skeleton pose commit | 6 | one implementation |
| 0x30 | **draw** / submit | 45 | base does visibility test then draws the model |
| 0x34 | deferred draw callback from the render caches | 9 | |
| 0x38 | "needs relaxation pass?" (base returns 0) | 0 | the loop that asks is dead code in this game |
| 0x3C | named event (name, data) | 11 | |
| 0x40 / 0x44 | how a camera should follow this object / let the object place the camera | 9 / 4 | |
| 0x48 / 0x4C | register / refresh the bounding sphere in the occlusion map | 0 / 20 | |
| 0x50 | `sizeof` the class (first slot added by subclasses; present in 81 tables) | n/a | no caller found |

This table corrects two entries of [objects.md](objects.md): slot 0x24 runs *before* slot 0x20
(force computation, then integration), and the base interface ends at 0x4C. **[S]** (the order is
visible in the matched physics step.)

Design reading: the interface is small and stable (most subclasses add nothing, or only the size
slot), four slots carry almost all behaviour
(initialise, update, release, draw), and the rest are specific hooks added when one client needed
them (two camera hooks, one skeleton hook, one wheel pair) rather than a general message system.
The generic event slot arrived as well, and is used by a dozen classes. [W]

Other interfaces follow the same taste **[B]**: device abstractions are small pure-virtual
interfaces with a fixed set of back ends (sound output: 14 pure slots, three drivers; input
device: 4 pure slots, three devices); bonus games use a template-method base with 15 added
virtuals, one of them pure and four more overridden by all five modes; cut-scene events are 4-slot
command objects (20 kinds). Of 455 vtables, 109 have four slots (factories and events) and 148
have 20 or 21 (objects and physics bodies).

### 2.3 Lifetime and ownership conventions **[S]** unless marked

- **Constructor registers, destructor unregisters.** The `cObject` constructor inserts the object
  into the global list sorted by a type id (`category << 8`); the list never owns or deletes.
  Draw order and "is physical" both hang off the category.
- **Two-phase construction and two-phase destruction.** Constructor: set fields. Slot 0x10:
  resolve names, load, create children. Slot 0x1C: release. Destructor: almost nothing. Creators
  call the phases explicitly: `m_x = new cX(&desc); m_x->m_flags |= 0x400000; m_x->Initialise();`
  and later `m_x->Release(); delete m_x; m_x = 0;` (84 explicit initialise and 87 explicit release
  call sites; the "persistent" flag 0x400000 is set by hand at 59 sites).
- **The creator deletes.** World objects belong to the world's layer frame and are deleted when the
  frame is popped; manager-created objects are deleted in the manager's release.
- **No checks after `new`.** Allocation failure is not handled anywhere in game code; the memory
  manager is assumed to succeed (it reports, rather than recovers).
- **Multiple inheritance for physics.** Anything with a body is `class X : public cObject, public
  cMobilePhysics` (28 classes) or with the static body (10); the object stores a pointer to its own
  body half. Code reaches the body half without the null check a compiler-generated cast would
  add, which means the original used an accessor or a member, not casts **[S]** (dozens of
  matches depend on it).
- **Managers and singletons, three ways:** (1) the game manager is a global object whose members
  are the twenty sub-managers; other code reaches them through global pointers into it; (2) engine
  services are function-local static singletons behind an accessor (`GetInstance()` style: memory
  manager, random numbers, application, file catalogue, object list, timer; 26 such accessors, the
  memory manager's is called from about 280 sites); (3) world-specific supervisors are found by name in
  the object list (`"KillSphereSupervisor"`). The three mechanisms line up with the three origins
  of an object: code, engine, data.

### 2.4 How game state flows

A global game manager holds a mode (0 front end, 1 set up, 2 unload, 3 hub area, 4 race, 5
battle, 6 bonus game) and switches on it in its per-tick update; a "Secondary Manager" (the
game-flow state machine) runs menus, loading and saving; the race manager has its own state
member; the start lights below it have theirs. **State machines are integer members switched on
in the update slot, nested by ownership**, each level setting its child's state directly
(`m_child->m_state = 0;`). There is no generic state-machine class, no table of state functions
(with one exception: the cinematic cameras use tables of pointers to member functions), and no
message queue. Loading a level is: create the world object for a level name, create the layer
manager from the file, create every record of the wanted layers through the factories, sort,
initialise layer by layer while advancing the loading bar. **[S]**

## 3. Team fingerprints

### 3.1 Method and an honest result

Each unit was profiled from the original binary (rates per 1,000 instructions: x87 use, 16-bit
loads, unsigned compares, back jumps, multiple returns, frame size, virtual calls, memory-manager
calls, struct copies, inline string code, member reloads, byte operations, `setcc`, calls, median
function size) and the 194 units with enough code were clustered (k-means, k = 3 to 5, on
standardised features). **The clusters mostly separate kinds of work, not hands**: a
"geometry maths" cluster (13 units: maths, bounding boxes, spheres, hull triangles, contact
response; few calls, heavy x87, several returns), a "renderer and data" cluster (24 units, 21 of
them engine: model, texture, terrain, occlusion, draw submission; short integers, long functions,
member reloads), and two large mixed clusters that differ mainly in how float-heavy they are.
Neighbouring units fall in the same cluster 51% of the time against 36% expected by chance: there
is neighbourhood coherence, but it is modest. **[B]** We therefore do not claim to have separated
authors by clustering.

Discrete habits are more telling than the continuous features. The following differ sharply and
do line up with link-order neighbourhoods.

### 3.2 Game side versus engine side

| habit | game side | engine side | tag |
|---|---|---|---|
| constructors that initialise members in an initialiser list | 61% of 121 non-empty matched constructors; 308 members in lists, 249 assigned in bodies | 36% of 67; 136 in lists, 187 in bodies | [S] |
| functions with more than one `ret` | 17% | 31% | [B] |
| 16-bit integer traffic (sign-extending loads and word operations per 1,000 instructions) | 1.4 | 6.9 | [B] |
| direct memory-manager calls per 1,000 instructions | 0.3 | 1.8 | [B] |
| `memset` in matched functions | 0 of 1,570 | 22 sites in 16 of 1,333 | [S] |
| hand-written `__asm` in matched functions | 0 | 38 blocks in 20 functions | [S] |
| jump tables (dense `switch`) per 1,000 instructions | 0.77 | 0.26 | [B] |
| `-1` as a "none" sentinel (compares with −1 per compare) | 4.9% | 1.8% | [B] |
| struct copies (`rep movsd`) per 1,000 instructions | 5.5 | 2.4 | [B] |
| `sprintf` per 1,000 instructions | 0.31 | 0.10 | [B] |
| average stack frame | 19 bytes | 36 bytes | [B] |
| in functions of 1 KB or more: members re-read without an intervening call | 6.5% of member loads | 20% | [B] |
| in functions of 1 KB or more: exactly one `ret` | 67% | 44% | [B] |

Reading: the engine is older-style C++ (assignments in constructor bodies, early returns, `short`
indices and counts in data structures, `memset` and assembly helpers, explicit allocator calls);
the game side is written against the engine in a more declarative style (initialiser lists,
description structs, state switches, struct assignment, sentinel ids). [W] for "older"; the
differences themselves are measured.

### 3.3 Neighbourhood fingerprints inside each side

Per block of neighbouring units (matched functions only, so samples are small; treat as [W]):

| block | constructors with init list | count-down `for` loops | `do`/`while` share of loops | other |
|---|---|---|---|---|
| events and cut-scenes | 20 of 21 | 65% | 43% | 13 switches, 9 with `default` |
| game managers | 5 of 6 | 2% | 7% | `== 1` tests common |
| HUD | 7 of 9 | 25% | 23% | |
| effects | 12 of 18 | 26% | 8% | 11% of functions have a frame pointer (assembly float-to-int) |
| LEGO car and characters | 10 of 15 | 24% | 22% | index-plus-pointer loops 24% |
| front end menus | 4 of 11 | 22% | 20% | |
| car builder | 3 of 9 | 38% | 41% | 29% unsigned compares |
| weapons and pickups | 3 of 7 | 57% | 10% | median function 21 bytes (many tiny virtuals) |
| bonus games | 1 of 7 | (3 loops) | 63% | |
| engine "objects" block | 13 of 19 | 18% | 27% | closest to game-side style |
| engine renderer | 0 of 4 | 8% | 10% | `== 1` tests 20 per 100 functions; 12% frame pointers |
| engine collision / hulls | 2 of 18 | 17% | 4-45% | 31% x87; 40% multi-return |
| engine sound devices, network | 1 of 5 | 0-13% | 33-60% | 38-44% multi-return; `== 1` tests 12-32 per 100 functions |
| engine input devices | 1 of 3 | 0% | 0% | 20% of functions have a frame pointer; float-to-int by assembly 8 per 1,000 instructions |

Patterns that hold up **[W]**:

- An **"initialiser-list" hand** in events/cut-scenes, game managers, HUD, hub area, vehicles and
  effects, and in the engine's object classes; a **"body-assignment" hand** in the bonus games, car
  builder, front end, and the engine's renderer, collision, sound and input code.
- The **network session, sound drivers and input devices** share a status-code style: functions
  return 0/1, callers test `== 1`, failure exits come first (`if (Create() != 0) return 0;`), and
  loops are frequently `do`/`while`. The same units contain the long COM call sequences.
- **Renderer and joystick code** is where the hand-written assembly lives (fill and copy macros,
  float rounding, x87 control word, `rdtsc` in the timer).
- The **two UI areas** (front end menus; scrolling menus and car-builder screens) differ from each
  other: the scrolling-menu block contains 11 of the 29 `goto`s in all matched code.
- [speculation] The engine "objects" block resembling the game side fits a picture in which the
  engine's gameplay-facing classes (cameras, checkpoints, general mobiles, waterfalls, splines)
  were written or extended by the same people who wrote the game, on top of an older core.

What we could not find: any consistent difference in naming visible in strings (class names use a
`c` prefix and instance names are capitalised phrases on both sides), or any per-unit difference
in compiler options (a sweep of 37 flag variants found none).

## 4. File organisation, headers and build

### 4.1 Files

- **One class (or one small family) per file.** Units are small: the median game-side unit has 17
  functions and 2.5 KB of code, the median engine unit 12 functions and 1.8 KB; the largest are the
  front end (29 KB), the HUD (22 KB), the LEGO car (21 KB) and the draw-submission unit (21 KB).
  A class plus its factory plus its description share a file; tiny files exist for a single
  class's glue (15 units have one or two functions). **[B]**
- **File names were descriptive phrases with spaces** (`Dust Puffs.cpp`), organised in folders by
  feature (`Game Code\Effects\`). **[B]** (one leaked assertion path; the alphabetical runs above
  are consistent with it.)
- **Functions inside a file** come in the order constructor, destructor, initialise, release,
  update, draw, then helpers, in most matched units [W]; dynamic initialisers of file-scope objects
  appear in declaration order [S].
- **File-scope data.** Tuning constants are `static const float` objects at the top of the file
  when they are named at all; description structs for objects a manager creates are file-scope or
  function-local statics filled by constructor; sound descriptors are function-local statics of the
  function that loads them (hence many guard flags and `atexit` registrations). **[S]**

### 4.2 Headers

What must have been in shared headers, given what is inlined or duplicated everywhere:

- A **maths header** included by essentially every file: 2-, 3- and 4-float vectors, quaternion,
  matrix, `pi` and `2π` as per-file `static const float`s (the `2π` initialiser is the unit
  marker). The 2-float vector had an empty default constructor, an `(x, y)` constructor with an
  initialiser list, `+=`, `-=`, `*=`, and compiler-generated copy; the 3-float vector existed both
  as a plain aggregate and as a variant with constructors used for constant temporaries. No vector
  constructor taking floats exists out of line anywhere. **[S]** (rules V1-V5 of the matching
  notes.) Dot, length-squared and cross products are header inlines; out-of-line copies of dot and
  the compound operators exist only because some call sites exceeded the inliner's budget.
- **Umbrella includes.** The surviving source file includes the whole engine through one header
  and the game through a second, plus one aggregator header per game folder (section 0) **[D]**.
  That is why every unit has the maths constants, and why every game unit also has the same
  "noname" name object and three computed float constants as dynamic initialisers at its top
  **[S]**: they are file-scope statics defined in headers that everything includes. It also
  explains the heavy inlining across subsystem boundaries: every class body was visible everywhere.
- The **object header**: the base class with its trivial virtuals defined in the class body (the
  linker folded them into seven shared one-instruction functions; 206 annotated functions are
  folded copies), the type-id class, the description header, the factory base. **[S]**
- **Accessors in class bodies.** Out-of-line getters and setters are rare (23 functions of the
  shape `return m_x;` and 22 of the shape `m_x = p;` in the whole game); everything else that
  reads a member of another class does so inline. **[B]** Our matched source uses 127 distinct
  inline helpers at 506 sites in 267 functions [S for their existence, W for their original names].
- A **float-to-int helper written in assembly** (`fld` / `fistp`) and **fill/copy macros** in
  assembly, in engine headers (section 8).

### 4.3 Build configuration **[B]** / **[S]**

- Visual C++ 6.0 Service Pack 5; the executable's tool stamp shows 281 C++ objects and 20 C
  objects from that compiler build. The 20 C objects are the Vorbis and Ogg sources.
- Optimised for speed with inlining and frame-pointer omission, default (Pentium) scheduling,
  string pooling, **no function-level linking** for the game's code, linker default dead-code
  elimination and identical-COMDAT folding (so only inline and compiler-generated functions were
  folded), static multithreaded C runtime, no debug information, no RTTI, and no exception handling
  in game code. A sweep of 37 option variants over 139 units
  found no unit that was compiled differently from the rest.
- Libraries: the engine (inferred above), the DirectShow base classes, D3DX 8, the C runtime, and
  the Vorbis decoder (compiled from the 1.0rc1-era sources; whether as part of the engine library
  or separately is not determinable).
- Assertions compiled in embed the source path and line (one survives, which is where the leaked
  path comes from); elsewhere checks call a message function with a literal string. So at least
  one file was built with its assertion macro active in the release configuration. [W]

### 4.4 A proposed source tree (reconstruction)

Real **[D]**: the root `C:\Dev\Lego Racers 2\`, the folders `Engine` (with `Liquid Engine.h`) and
`Game Code` (with `LegoRacers2.h`), the game folders `Effects` (with `Dust Puffs.cpp`),
`Cinematics`, `NPC`, `Animation Scripting` (the folder of `Script Key Value Pairs.cpp`,
[W: inferred from where its function sits in link order]), `Game Control`, and the convention of a
`<Folder> Includes.h` per folder. Everything else below is a **reconstruction** from link order,
the alphabetical runs, class-name strings and instance names; folder names not listed above are
guesses, and file names are in the style of the two known ones.

```
C:\Dev\Lego Racers 2\
├─ Engine\                                  (real) Liquid Engine.h + the engine library's sources;
│                                           internal folders unknown (library members link in
│                                           order of first use, not in project order)
└─ Game Code\                               (real) LegoRacers2.h
   ├─ Car Builder\        Car Builder, …Collision, …Brick, …Wheel, Unique Bricks, Unique Brick Models
   ├─ Game Control\       (real name; placement guessed) Battle Manager, (attract mode),
   │                      Game Manager, (pause), Race Manager, Start Lights Manager, (progress / save)
   ├─ Front End\          menu pages, control configuration, cheat input, tip box, menu items,
   │                      name entry, backdrop, game flow ("Secondary Manager")
   ├─ HUD\                model and icon selectors, font set, Map Marker, HUD Positions,
   │                      HUD Manager, HUD graphics, Text Box Manager
   ├─ Foyer\              Award Display, Bonus Vortex, Foyer Manager, Golden Brick, Hot Spot, …
   ├─ (sound helpers)     Flare (?), impact sounds, Reverb
   ├─ NPC\ or Lego Objects\  (NPC is a real name; which block it covers is guessed) Berg,
   │                      Lego Brick, Lego Car, Lego Mech, Lego Terrain, Lego Wheel,
   │                      character database, MiniFig, The Pits, Thruster Mobile, skeleton mobile
   ├─ AI\                 Berg AI, Bonus AI, Car AI, Mech AI
   ├─ Cinematics\         (real) Cinematic Camera, Cinematic Manager, controllers, slots, splines
   ├─ (menus)             material effects, screen printer, voice player, scrolling menu,
   │                      car builder screen, brick display
   ├─ (weather)           Clouds, Rain, Snow, Sun Flare
   ├─ Effects\            (real) Boulder Spitter, …, Smoke, Dust Puffs.cpp, Effects Manager, …,
   │                      Fire Work, Flame, Flare list, Geyser, Laser, …, SecondaryFX Manager,
   │                      Shooting Stars, Skid Mark, Star, Wave, Wind
   ├─ Animation Scripting\ (real) shared characters, camera rig, Script Key Value Pairs.cpp,
   │                      event list, Script Trigger, cut-scene, events
   ├─ Weapons\            (base pickup), Bloodhound, Corkscrew, Ice Crystal, Nemesis (?), Oil Slick,
   │                      (weapon pickup), Shockwave, Slizer Disk, Stealth, TB Weapon, Weapons Manager
   ├─ Network\            Network App Layer, chat box
   ├─ Bonus Games\        the five modes, Bonus Pickup, bonus game base
   └─ (root)              movie renderer and player, factory references, application
```

### 4.5 Naming conventions, for the naming pass **[D]**

From the surviving source file, factory keys, memory tags and messages:

| thing | convention | examples (original) |
|---|---|---|
| class | `c` + PascalCase; game subclasses of engine classes add `Lego` | `cFileCat`, `cEventList`, `cLegoCar`, `cSpotLightLinker` |
| plain struct | `s` + PascalCase (one lower-case exception) | `sFileName`, `sHMapPoint`, `sCompressedChunkInfo`, `scList32` |
| method | PascalCase | `ValueForKey`, `Build` |
| member | `m_` + PascalCase | `m_Keyword` |
| local, parameter | lower_snake | `token_type`, `pairs` |
| enumerator | `t` + PascalCase | `tNPCSparky`, `tSF_FadeUp` |
| macro, constant | UPPER_SNAKE | `NPC_TOKENS`, `INVALID_KEY`, `DBG` |
| integer types | sized typedefs | `SINT32`, `UINT16` |
| file-scope table | PascalCase, no prefix | `NPCTokens`, `PrimaryTokens` |
| object instance name | capitalised phrase with spaces | "Race Manager", "Pause Detector", "Lap Timer %d" |
| memory tag | English phrase, sometimes `cClass:` or `cClass::Method -` prefix | "cFileCat: File entry list", "cEventList::Build - temp mem buffer", "Memory for New" |
| free functions | PascalCase, plain words | `Fatal`, `MyPrintf`, `ScreenPrinter` (from their own overflow messages) |

The decompilation's own names use `m_camelCase` members and `p_` parameters by project convention;
the table above is what the original used.

## 5. Traces of the development process

### 5.1 Debug and development facilities left in **[B]**

- **Profiler.** The frame function wraps its phases in named scopes ("Total Time", "Move All
  Time", "Update All Time", "Update Sound Time", "Begin Rendering", "Rendering Time", "Finish
  Rendering"); the profiler draws on-screen bars with marker lines at 1/60, 1/120 and 1/240 s.
  It is compiled in but a configuration function returns "disabled", so it never appears.
- **Command-line switches.** Display (`/width /height /bpp /hz /device /windowed /windowx
  /windowy /wireframe /overdraw /options`), sound (`/highqualitysound /lowqualitysound /nosfx
  /nomusic`), `/backlevel` (run from the parent directory, for a build folder beside the data),
  and shortcuts into the game: `/foyer`, `/explore`, `/track`, `/levelname` (load a named saved
  world), `/racers`, `/cars`, `/startpos`, `/script` (play a named cut-scene). They are tested by
  substring search on the lower-cased command line, each where it is needed rather than in one
  parser. The shortcuts take effect after the first input screen.
- **Data-source mode.** One function selects loose files (development), archive building, or
  archive reading; the shipped build returns the last. **The archive was built by running the
  game**: in building mode the file catalogue records every file the game opens and writes the
  file list and the packed data. In the other modes a log file named `DBUG` is appended to by the
  message functions; in the shipped mode they write nothing, and the application's log sink is an
  empty virtual, so every diagnostic message in the game is silent at retail.
- **Fatal errors** format a message, show a message box and execute a breakpoint. The formatter
  checks for overflow of its 256-byte buffer after writing into it ("TempString too small in
  Fatal()").
- **Input recording.** Each controller record keeps a 64 KiB history; `/savecontroldata` and
  `/loadcontroldata` write and replay it (`ControlData.dat`). With the fixed-step simulation this
  gives deterministic replays: a test tool that the design made nearly free.
- **Screenshot key** (F10), debug visualisation classes (wireframe shapes, a "visualise" unit),
  wireframe terrain, on-screen progress text for the occlusion generator ("Generating occlusion
  information …" with minutes remaining: this tool-like step lives in the game executable).
- **Cheat table.** A controller-sequence matcher with 16 sequences (mostly direction patterns)
  in a table whose end is detected by the address of the next global, a layout dependency between
  two variables. Four of the sequences are matched and then do nothing (their handlers are gone),
  and one works only with an undocumented word on the command line.
- **Network test page** with developer strings ("TESTNAME", "Server thinks there are %d laps").
- **Leftover files in the data.** Besides the source file of section 0: superseded revisions of
  the brick lists, notes between team members, test strings in the string table, and one
  end-of-world movie slot that names a test movie which is not on the disc. **[D]**
- **Messages** are plain and direct, written for colleagues: "Thread overlap, make this wait till
  its ok", "MaxQuads in Skidmark should be power of 2.", "Trying to allocate Too many Geysers",
  "Not enough Particals to generate the Geyser effect", "Terrain should have a collision shell.",
  "Regenerate Collision for Model %s.", "Too Many Strings in credits.", "Object Already
  Initialised", "cCarShellManager Is Not Shutdown.", "Exiting function without entering???",
  "Negative y?", "FPU precision prob %f", and a sound-manager consistency report that begins
  "Monkeys on fire:". Engine messages carry a class prefix (`cFileCat: …`). There are no "TODO"
  or "FIXME" strings.

### 5.2 Dead and vestigial code **[B]** / **[S]**

- Unused parameters are kept in signatures (functions that pop an argument they never read; eight
  member functions that never use `this`); dead stores and dead computations survive (a
  float-to-int conversion whose result is unused, zeroed vector temporaries never read, a
  multiplication by zero kept in a UV calculation); a float table nobody reads.
- Interface slots with no overrides and a relaxation loop that cannot run (section 2.2).
- A provider-selection routine in the network session validates its address parameters and never
  applies them.
- A CRC table "ready" flag is cleared after initialisation, so the table is rebuilt on every call.

These are normal for shipped code. For matching they matter: **the original was not tidied, so
neither should a reconstruction be.**

### 5.3 Data-driven versus hard-coded

Data-driven: worlds and layers, object descriptions, cut-scene scripts and event lists (keyword
tables parsed from text), HUD positions (a positions file), character parts
(`heads.txt`, `torsos.txt`, `legs.txt`, `faces.txt`), localisation strings, AI track sections,
jump points per level. Hard-coded: texture and sound paths at each use (literal strings, hundreds
of them), credits, weapon pool sizes, front-end layouts (positions as float literals), the
car-builder brick tables, level names, per-mode rules. The split follows who edits what: designers
and artists got files; anything a programmer tuned stayed in code. [W]

### 5.4 Copy, paste, adjust

Clone analysis of the original binary (instruction-sequence similarity ≥ 0.90 among functions not
yet matched) finds 48 clusters with 170 functions **[B]**. The informative ones:

- AI controller versus mech AI driver: six pairs, 122 to 433 instructions each.
- HUD model-select versus icon-select pages; rain versus snow; mono versus stereo sound driver
  constructors; two routines in the sorted-list code; two bounding-box routines.
- Families of five or six: five near-identical 60-instruction functions in the weapon and event
  code, six 94-instruction description builders across vehicles and characters, five small
  functions in the debug-shapes unit.
- Four function-local-static singleton accessors of identical shape in four units.

Within functions the same habit appears as written-out repetition (section 6.9). The duplicated
AI class even carries its own copies of the tuning constants. A side effect visible in behaviour:
when a fix was made in one copy and not the other, the copies differ in small ways (the mech
driver "respawn raises the track position by 10 instead of 2"). [W]

### 5.5 Careful work and late shortcuts

Careful: allocation tags on every allocation; the double-ended heap with a temporary end for load
buffers; deterministic fixed-step simulation; explicit float expression grouping in physics code;
checks with clear messages at capacity limits. Shortcuts that look late [speculation]: constant
content in code (credits), special cases keyed on level or character ids in generic paths, the
mech AI as a copied class, unreachable multiplayer front end with its test page still in, the
re-entry check in the memory manager that reports instead of locking.

---

# Part II: low level

Statistics in sections 6 and 7 are over byte-identical functions (1,570 game side, 1,333 engine
side). A form is evidence of the original only when it changes the generated code; where it does
not, that is said.

## 6. Statement-level idioms

### 6.1 Loops **[S]**

| form | count | note |
|---|---|---|
| `for` | 720 | 76% with `<`, 11% `>=` (count down to 0), 5% `!=`, 3% `>`, 1.7% `<=` |
| `do { } while` | 121 | |
| `while` | 72 | |

- Of the 608 `for` loops whose variable is used in the body, **83% index an array** (`a[i]`),
  14% step an index and a pointer together in the loop header (`for (; i < n; i++, p++)`), 3% walk
  a pointer alone. The compiler turns indexed loops into pointer walks, so a decompiler shows
  pointers nearly everywhere; rewriting those as indexed loops is the single most productive
  matching edit (the fix ledger records 137 winning edits that added a `for` against 15 that
  removed one, and 106 that removed a `do`/`while` against 21 that added one).
- The index-plus-pointer form is a real second habit, concentrated in search loops ("find the
  free slot", "find by id") in the sound manager, the network session and the hull code, written
  with the counter declared before the pointer and the result returned from inside or through a
  result variable.
- Count-down loops are 26% of game-side `for` loops and 10% of engine-side ones. Part of this is
  the compiler's own loop reversal reproduced in our source, so the split is [W].
- Loop bounds that are members or globals are often re-read each iteration in the binary: the
  source compared against `m_count` or `g_p->m_count` directly, not against a local copy. [W]
- Runs of two to five identical stores in constructors were loops in the source (about ten
  confirmed cases).
- Walking a null-terminated table with a pointer in a `while` loop, returning from inside, is
  attested in the surviving source file (section 0); pointer walks are the natural form when
  there is no count.
- `goto`: 29 uses in 19 of 2,903 functions. `continue`: 9 uses. `break` out of a search loop
  followed by a test of the index is the common exit.

### 6.2 Comparisons and booleans

- **Constant on the right** in 2,250 of 2,285 comparisons with a literal (98.5%). [W: operand
  order of an integer compare with a constant does not change the code; for float compares and
  variable-against-variable compares it does, and there the confirmed fixes put the *varying*
  quantity on the left and the bound on the right.]
- Bounds are written inclusively when natural: `x >= 8` rather than `x > 7`, `number >= 0` rather
  than `number > -1`. About a dozen matches turned on exactly this. [S]
- **Booleans are `int`.** No matched function returns `bool`; 230 return only 0 or 1 as `int`;
  the whole tree needs `bool` for seven local flags. [S] (a `bool` return uses a byte register.)
  Callers often test `== 1` (151 sites): `if (IsX() == 1)`. Flags are bit masks in an
  `unsigned int m_flags` tested with `&`; some classes use real bitfields (merged read-modify-write
  sequences). [S]/[W]
- `-1` is the universal "no handle / none" value (137 comparisons); 0 is the null pointer (the one surviving source file writes `NULL`; our source mostly writes
  `0`, which compiles the same).
- Signed is the default: of the integer conditional jumps in the binary 87% are signed forms;
  unsigned compares are concentrated in the car builder, engine core, model/display, network and
  input-device units (29-38%). [B]
- Ternaries are rare (59 in 50 functions) and only select a value; they do appear and sometimes
  are the only form that matches. `if`/`else` assigning both ways is the default. [S]

### 6.3 Returns and exits

- Non-void functions: one `return` in 61%, several in 39%. Void functions with an early `return;`:
  8.5%. A result variable returned at the bottom (`int result = 0; … return result;`) is used in
  13% of single-return functions; `found = 0; for (…) if (…) { found = x; break; } return found;`
  is the search idiom. [S]
- In the binary, 83% of game-side and 69% of engine-side functions have a single `ret`; among
  functions of 1 KB or more the median is still one. [B] The style is guard clauses at the top,
  then a single-exit body.
- Branch polarity follows meaning: the "do the work" branch comes first
  (`if (name[0] != 0) { find } else { p = 0; }`, `if (p) { return p->Lock() == 0; } return 0;`).
  Several matches required swapping to this order. [S]

### 6.4 `switch`

103 switches in 94 matched functions; 42 have a `default`. One `case` per label with its own
`break`; identical arms are written out again rather than shared with fall-through or `goto`
(the compiler merges the tails). Case labels are sometimes in descending order, and the jump table
reproduces only with the original order. State machines switch directly on an `int` member; chunk
loaders switch on four-character tags. Constant vector selection by style or corner is a `switch`,
not an `if` chain. [S]

### 6.5 Casts, integers and bits

- C-style casts only (1,079 pointer casts in matched code; this is the only form the compiler
  version makes natural).
- `short` and `char` members exist mainly in engine data structures: the binary has 584
  sign-extending 16-bit loads against 2 zero-extending ones, and 61 against 48 for bytes: **16-bit
  fields are signed `short`; bytes are mixed** (colour components unsigned, small counters signed).
  The 16-bit traffic per instruction is 3.7 times higher on the engine side. [B]
- Shifts of signed values are written as signed (`(int) rgb >> 8`); shift counts are not masked;
  flag clears are `m_flags &= ~4;`. Division by two is a shift only where the original wrote one:
  128 integer divide instructions remain in the game. [B]
- Colours are four-byte structs filled component by component (in b, g, r, a order) and then
  passed as one 32-bit value. [S]

### 6.6 Floats

- **Single precision everywhere.** Of 5,477 x87 operands that are read-only constants, 10 are
  doubles; matched code has no `double` local at all. Calls to `sin`/`cos`/`sqrt` are cast back
  to `float` at once. [B]/[S]
- **Literals, not named constants.** 70% of float-constant operands refer to a constant that sits
  in an *earlier* unit's data, 30% in the function's own unit, and exactly one in a later unit:
  that is the footprint of anonymous literals pooled by the linker, each placed where it was first
  used. Named `const float` objects exist (they are recognisable because the code loads them
  through memory where a literal would have been folded or made an immediate) but are the
  exception. The most used values: 1.0 (971 sites), 0.0 (732), 0.5 (551), pi (402), 0.25, −1.0,
  0.8, 3.0, 0.1, 0.05; 1/255 appears 50 times. [B]
- **Multiply rather than divide by constants:** `* 0.5f` 43 times and `/ 2.0f` never in matched
  code; multiplication by a literal 159 times against division by a literal 7 times; reciprocals
  are taken once (`inv = 1.0f / len;`) and multiplied in. In the binary, divisions are 22% of
  multiply-or-divide operations on the game side and 8% on the engine side: the game side divides
  by variables more freely. [S]/[B]
- **Explicit grouping.** The compiler re-associates unparenthesised sums, so groupings visible in
  the binary reflect either parentheses or that re-association; physics and geometry code shows
  consistent hand-chosen groupings such as `(z*z + y*y) + x*x`, and reproducing them matters for
  behaviour because the game runs the FPU at 24-bit precision. Constant sub-expressions are
  frequently left unfolded by the authors (`pi * (1.0f / 180.0f) * 90.0f`). [S] for individual
  functions, [W] as a general rule.
- **Float to int goes through a hand-written assembly helper** (`fld` / `fistp`, i.e. round to
  nearest under the current mode) at 256 sites; the compiler's truncating conversion is used at
  34 sites, eight of them in the controller unit. [B] Absolute value is often done on the bit
  pattern (`& 0x7fffffff`), with two different helper shapes in UI code and engine code. [S]
- Angles are in radians with degree conversions written inline; timers count down in seconds as
  floats (`m_timer -= dt; if (m_timer <= 0.0f)`). [W]

### 6.7 Locals and temporaries

- **Declared at first use**: 60% of initialised local declarations in matched functions come after
  the first statement, 31% inside a nested block. [S: the position of an initialised declaration
  changes instruction order.] Loop counters and scratch pointers are declared once and reused by
  consecutive loops.
- **By-value temporaries are everywhere on the game side**: a vector is assigned as
  `m_v = sVec2(0.0f, 0.0f);`, zero vectors are built per assignment rather than shared, names are
  passed as `&sName24("…")`, descriptions are built in argument lists. The binary shows the stack
  round trips. [S]
- **Whether a member is cached in a local is not predictable from style.** The binary re-reads
  members and globals freely (in one 1.4 KB dialog procedure a global pointer is loaded 32 times;
  in a 1.4 KB set-up function another is loaded 23 times and a loop bound re-read in five loops),
  which argues for writing the member at each use; but individual matches needed a local added
  about as often as removed (fix ledger: 436 winning edits added a local, 260 removed one). The
  dependable signals are in the code itself: a value held in a callee-saved register across a
  call was a local; a member re-read after a call or store was not.
- Parameters are sometimes reused as locals (the compiler stores spilled values in the parameter's
  slot, which our source reproduces by assigning to the parameter); where tested, the original
  more often used a fresh local. [W]

### 6.8 Errors, memory, strings, containers

- **Errors**: status `int`s that callers mostly ignore above the device layer; messages through a
  print function; hard stops only in the streaming player. No exceptions, no error codes threaded
  through game logic. Null checks appear in lookup helpers and are otherwise sparse: results of
  `new`, of find-by-name on objects expected to exist, and of resource loads are used unchecked.
  [S]/[B]
- **Memory**: `new`/`delete` for objects (global operators route to the memory manager with the
  tag "Memory for New"); for buffers the manager is fetched into a local first
  (`cMemManager* mm = cMemManager::GetInstance(); p = mm->Alloc(size, "tag");`, 67 matched sites,
  against 44 chained calls, a difference that is visible in the code because arguments are
  evaluated before the object expression). It is not universal: the image loader pushes the
  arguments before fetching the manager, i.e. the chained form (0x4f54a0), so each site is read
  from the code. Temporary load buffers come from the far end of the
  heap. `delete` of a member is followed by zeroing it. [S]
- **Strings**: fixed 24-character name structs compared by value; 128-byte file-name structs;
  wide-character fixed buffers for player-visible text; `sprintf`, `strcpy`, `strcat` compiled as
  intrinsics; paths as literals with backslashes and inconsistent case (`Game Data\…`,
  `game data\…`, `Game data\…`), which is harmless because the file catalogue compares without
  case and is itself a trace of many hands. [B]
- **Containers**: all hand-rolled and mostly fixed-capacity: arrays with a count, swap-with-last
  removal, ring buffers, a sorted pointer list, a 32-bit sorted list for the broad phase, free
  lists in pools, a bit set. No STL in game or engine code. [S]/[B]

### 6.9 How large functions are written

159 functions of 1 KB or more hold 318 KB, nearly a third of the code; only one is matched, plus
34 between 512 and 1,023 bytes. From those and from the disassembly of the rest **[B]**/[S]:

- **They are long, not deep.** Tags (not exclusive) over the 159: four or more loops 72; a jump
  table 36; x87-dominated 32; frame of 256 bytes or more 25; almost branch-free straight line 23;
  call-dominated 22. Medians: 24 calls, 26 conditional jumps, 3 loops, one `ret`, 80 bytes of
  frame.
- **Repetition is written out.** The one matched function over 1 KB (a 1,394-byte dialog
  procedure) is eight registry reads, eight check-box sets, eight check-box reads and eight
  registry writes, each written as its own statement with the option name as a literal. A
  736-byte weapon-pool function is nine consecutive four-line spawn loops differing in class and
  count. A 795-byte HUD initialiser is 37 calls in a row. The model loader computes a bounding
  box with six `if`s per corner and three statements per axis. No helper functions, no tables, no
  macros that expand to code we can see. When a large unmatched function shows K similar blocks,
  the source had K similar stanzas.
- **Inlined helpers account for much of the rest.** Vector operators, accessors and small
  constructors expand in place; the compiler's inlining budget is per caller, so in a very large
  function the same helper is inlined at early call sites and called at later ones. A call to a
  tiny helper late in a big function does not mean the helper was out of line in the source.
- **A frame pointer means assembly inside.** 219 functions set up `ebp`; 202 of them contain the
  assembly float-to-int helper, an assembly fill/copy, or both (the compiler keeps a frame pointer
  in any function containing inline assembly). A third of the 1-2 KB functions have one, 42% on
  the engine side.
- **Per kind:**
  - *Initialisers* are straight-line: `m_x = new cX(args);` per line, literal paths at each
    resource load, flags set after creation, no checks.
  - *Per-tick updates* are a `switch (m_state)` whose arms are short and call helpers, or a guard
    followed by a sequence of timer and flag updates, ending in the base-class call.
  - *Loaders and parsers* are a `while (ReadChunk(…)) switch (tag)` or a chain of
    string compares, with locals declared inside the arm that uses them.
  - *Draw functions* fill local vertex or sprite descriptors field by field and submit; they are
    where the big frames and the frame pointers are.
  - *Maths-heavy functions* (physics, splines, collision) are component-wise statements or
    vector-operator statements with explicit grouping, and (on the engine side) early returns for
    rejection tests: none of the six hull-geometry functions over 1 KB has a single exit.
- **Game-side and engine-side large functions differ** in the same directions as small ones:
  single exit 67% against 44%; frame pointer 17% against 42%; member re-reads 6.5% against 20% of
  member loads.

### 6.10 What the large-function rewrites added (2026-11-16)

A day of structural rewrites of large functions (a few dozen of 1-2 KB, most raised by tens of
points but few to byte identity), the compiler investigations behind them (register allocator,
inliner) and the runtime traces refined the picture above. Tags as before: most of these functions
are near-matches, so their observations are **[W]** unless a cited function is byte-identical;
addresses are the original's.

- **More code went through small inline helpers than a decompiler suggests.** The inliner's budget
  arithmetic, read from the compiler and reproduced on it, lets the original's cuts be inverted:
  where the original stops inlining a helper (calls a vector-constructor iterator, loops over
  direct constructor calls, or calls a header helper at a late site) the original function must
  have contained more inline call sites than a hand-expanded reconstruction - about six more after
  one helper in a draw-state function (0x4dd460), ten to twenty in an occlusion loader (0x4c84c0),
  thirty to forty in a water-course constructor (0x500580). Empty inline calls and locals of types
  with empty inline constructors count as sites. So vector operators, accessors, small setters and
  "Set"-style helpers taking floats by value were used throughout, including in engine code, and
  the same helper is inlined early in a long function and called late (render-state setter: 19
  sites expanded, then calls, 0x4adba0; a source-setting helper expanded in one case and called in
  the next, 0x4e0560). **[S]** for 0x4adba0, whose cut now matches exactly; **[W]** for the counts.
- **One temporary per assignment.** Vector, colour, name and description values are built as
  by-value temporaries at each use, including inside argument lists, and each such temporary has
  its own stack slot; frame sizes of the original are reproduced only with that (0x40bb20, 0x4060b0,
  0x46f130). Description records are built from one header temporary and copied wholesale into
  their own slot (0x407250, 0x408bf0, 0x409950). [W] here; the same habit is [S] in section 6.7.
- **Scope shapes the frame.** Locals are declared in the block that uses them; inner blocks sit
  below the enclosing scope and sibling blocks overlap, and several originals only reproduce with a
  stretch of code in its own `{ }` or `else` block (0x46f130, 0x4c6fe0, 0x4de990, 0x4525b0).
  Declaration order inside one scope does not show in the code. [W]
- **Shared exits.** Long state functions keep a result variable and leave through one exit; in some
  the result is reloaded from its stack slot at every exit (front-end accept handler 0x420d30, HUD
  update 0x430300). In our reconstruction that reload appears when every return jumps to one shared
  `return result` at the bottom; what the original wrote is unknown (`goto` is rare in matched code,
  section 6.1), so this is a reconstruction device, not a claim about their text. [W] Pairs of calls
  differing in one argument are written as two calls in an if/else that the compiler tail-merges,
  not as one call with a conditional argument (0x41b0d0). **[S]** In at least one AI function a
  branch jumps into the middle of another branch's tail, which our first transcription got wrong
  (0x456a00). **[B]**
- **Switch layout.** Case bodies were written in an order of their own, not sorted by value, and the
  jump tables follow the written order (0x428650, 0x41d360, 0x4b86f0); labels are written one per
  case even when bodies are equal; the default is often absent, and in one renderer function an
  unassigned local is read for the missing default (0x4deff0, **[S]**). Two-way choices between
  constants are switches with an empty case and a default (0x4f54a0). [W] for the rest.
- **Loops share counters.** One counter is declared at the top and reused by consecutive loops;
  a later loop often continues from where the previous one stopped (0x428650). Loop bounds are
  members or globals re-read every iteration. [W] (0x428650 is at 98%)
- **Globals and members are never cached.** The rewrites confirmed the earlier statistic directly:
  a 1 KB set-up function reads one global pointer 23 times, and caching it in a local makes the
  match worse (0x428650, 0x420d30, 0x46f130). **[B]** for the loads, [W] for the source form.
- **Assembly copy and fill blocks.** Besides the float-to-int helper, engine functions contain
  hand-written copy and zero-fill blocks (a dword `rep movs`/`rep stos` guarded by `jecxz`,
  followed by the byte remainder), written as small macros used inline; they account for the frame
  pointer in functions without any float conversion (0x4c9fa0, 0x4da5e0, 0x4f3100, 0x500580). **[B]**
  for the instructions, [W] for the macro form.
- **Function-local statics** hold constant tables built by small constructors (a 21-entry colour
  table in the sun-flare unit, 0x46ec10, with an empty destructor registered at exit) and scratch
  quaternions in the minifig code (0x43f9b0). [W]
- **Per-unit definitions.** A small destructor is inline in every unit except the car unit, where
  it is compiled out of line (0x440980); a mesh constructor is called out of line from array `new`
  in three units (model, AI track, spline) and inlined elsewhere. The original evidently compiled
  one definition two ways, by a unit-level setting or by the inliner's budget. [W]
- **Floats: grouping was chosen by hand and matters.** About forty physics, wheel, AI and
  collision functions on the race path needed the original's exact grouping of sums (for example
  `(z*z + y*y) + x*x` in one function and `(x*x + z*z) + y*y` in its neighbour); with them in place
  a traced race and the attract-mode demo run identically to the original for their whole length.
  The grouping differs from function to function, so it reflects the authors' writing, not a
  macro. Window macros `max`/`min` are nested with their arguments re-evaluated (0x46f130).
  **[B]** (traced behaviour) / [W] (source form)
- **Data is bigger than its first use suggests.** Several tables and objects turned out longer than
  the code first seen implied (an AI tuning table of eight rows, a save buffer whose "separate
  globals" are fields, an object four bytes larger than its constructor writes). **[B]**
- **Leftovers are real.** Dead accumulators, arrays written and never read, a stack array's address
  stored in a long-lived object (0x408bf0), and explicit null tests of an element's address that
  can never fail (0x4b1150, **[S]**) are all in the shipped code. [W] for the others.

## 7. Class-level idioms

- **Constructors.** The position of the vtable-pointer store in a compiled constructor separates
  members initialised in the initialiser list (before it) from members assigned in the body
  (after it), so the split is recoverable exactly. [S] Observed rule: scalars, pointers and ids
  that come straight from a parameter or are constants go in the list on the game side; arrays,
  anything needing a loop, and values computed from other members go in the body; engine classes
  more often assign everything in the body, sometimes in reverse declaration order. Mixed
  constructors are normal (36 of 188).
- **Destructors** are empty or absent in most classes; the scalar-deleting destructor is in slot
  0 of every object class. Classes whose destructor is identical to a base's share it through the
  linker's folding. Helper structs with user-declared (even empty) destructors exist and show up
  as `atexit` registrations for function-local statics. [S]
- **Virtual interface use.** Overrides call the base implementation explicitly, usually last in
  initialise and first in release. Virtual calls are 20% of calls on the game side and 24% on the
  engine side; device and renderer back ends are reached through global interface pointers.
  [B]/[S]
- **Accessors** are inline and return by value (pointers, ints, floats); a member read through a
  float-returning accessor is re-evaluated at each use, which is one reason the binary re-reads
  members. Setters taking one value are also inline; a few take an unused extra parameter. [S]
- **`struct` versus `class`** cannot be seen in the binary. What can be seen is the two-tier design:
  plain data records (descriptions, vertices, colours, vectors: no vtable, constructors inline or
  none, copied by assignment) and objects (vtable, created by `new`, never copied).
- **Arrays of one.** Several classes hold what behaves like `T m_x[1]` of a struct containing a
  class with a constructor (the compiler emits an array-construction helper call that a plain
  member would not). [W] for the source form, which is unknown; the effect is reproducible.
- **Embedded sub-objects versus pointers.** Small fixed parts are embedded (a camera's rig data,
  a wheel's link, name and vector members, arrays of slots); anything optional, shared or
  polymorphic is a pointer created in initialise and deleted in release.
- **"Optional" is expressed three ways**: a null pointer for objects, −1 for handles and indices
  (textures, sounds, sprites, slots), and a flag bit for behaviours; an empty name string means
  "no parent" or "no target".
- **Maths types** are passed by pointer to functions that are out of line, by value into inline
  helpers and constructors, and returned through an output pointer or by assigning a temporary;
  colours are passed by value as 32-bit or as 8-byte structs. References are rare outside
  operators. [S]/[W]

## 8. The per-instruction view

What the compiled code shows that source-level views miss **[B]**:

- **Prologues.** Of functions of 32 bytes or more, 32% need no prologue at all, 15% save one
  register, 9% only reserve stack; 6% set up a frame pointer. 80% of all functions have no local
  stack frame; 458 have 17-64 bytes, 249 have 65-256, 75 more than 256. Large frames on the game
  side come from by-value temporaries, on the engine side from local buffers and API structures.
- **Register pressure.** Functions of 1 KB or more save, in the prologue, no callee-saved register
  in 36 cases, one in 28, two in 42, three in 28, all four in 24. Even large functions are often
  simple enough to live in scratch registers plus stack temporaries: again long rather than deep.
- **Member re-reads.** The same `[register + offset]` is loaded again with no call in between in
  9% of member loads on the game side and 13% on the engine side (unit means) (up to 25% in the water, lighting
  and collision units). The compiler cannot keep a member in a register across a store through
  another pointer, so code that updates members in place, as engine code does (`m_x += …` on
  several members in turn), re-reads them; a source-level local would have prevented the reload.
- **Sign and width.** 16-bit loads are sign-extended 584 times and zero-extended twice; byte loads
  61 to 48. 2,300 instructions use a 16-bit operand prefix, almost all in engine data handling.
- **Float-to-int sites per unit.** Assembly helper: joystick force-feedback 21, waterfall 16, draw
  submission 15, terrain rendering 14, particle clients 13, brick models 11, then a long tail of
  one to eight per unit across 68 units; compiler conversion: controller 8, terrain 4, stereo
  sound 3, and one or two in 16 other units. The helper was the project convention and the cast
  the exception.
- **Inline expansion frequency.** The array-construction helper is called 81 times for arrays of
  small classes, with an empty shared constructor: default constructors of the vector types are
  empty inline functions. Struct assignment compiles to `rep movsd` 1,269 times in game code
  (descriptions and matrices copied by value). Inline `strlen`/`strcpy`/`strcat` appear 188
  times. The memory-manager accessor is called 281 times, almost always immediately before the
  allocation it serves.
- **Hand-written assembly.** Besides the float helper: zero-fill and copy macros (`rep stosd` /
  `rep movsd` with registers loaded by hand, one of which names a global directly), x87
  control-word changes (the frame function sets 24-bit precision), `rdtsc` in the timer, two
  vertex transform loops in the draw-submission unit, and `int 3` in the streaming player. All of
  it is on the engine side.
- **Trivial functions.** 1,074 functions are 16 bytes or less: 272 are the per-file `2π`
  initialisers, 218 are bare `ret` (empty virtuals and empty destructors registered with
  `atexit`), 86 register a static object's destructor, 69 return a constant (the size slot and
  "kind" queries), 44 are adjustor thunks for the second base class.
- **Padding and layout.** Functions are padded with `nop`s to 16-byte boundaries; structures use
  default packing with a few 4-byte-packed exceptions around 8-byte members; global objects are
  laid out in declaration order within a file, and at least one piece of code depends on that
  order (the cheat table).

## 9. A predictive style guide, and how well it predicts

The working guide for matching lists defaults per situation with the measured frequency behind
each. Its core rules:

1. Loops over arrays: indexed `for (i = 0; i < n; i++)` (83%); index plus pointer for search loops
   in sound, network and hull code; never `goto`.
2. Literals for float constants (0.0f, 1.0f, 0.5f …); a named `const float` only where the code
   loads the constant through memory in a way a literal cannot produce.
3. Comparisons with the varying quantity on the left; inclusive bounds; `int` booleans; `== 1`.
4. "Work first" branch polarity; guards at the top; one exit for the body.
5. Constructors: initialiser list first on the game side, body assignment first on the engine
   side; then move members across the vtable store as the binary dictates.
6. Vectors, colours and names as by-value temporaries per assignment; struct assignment for copies.
7. Memory manager fetched into a local before the call (the more common form, not a rule: the
   argument push order shows which one each site used).
8. Float to int through the assembly helper, always when the function has a frame pointer.
9. Repeated blocks are written out; get one right, then clone.
10. Do not tidy: keep dead stores, unused parameters, repeated member reads.

**Validation.** Forty functions were drawn at random (fixed seed) from the fix ledger's late
successes: functions that went from 60-99.9% to byte-identical through a small edit to their own
source. For each, the pre-fix source was read with the fix hidden, the guide's prediction written
down, and then compared with the winning edit.

| outcome | functions |
|---|---|
| the guide's default predicted the winning form | 16 |
| new constructors (no pre-fix form): the game/engine constructor rule was right in 4 of 5 | 4 right, 1 wrong |
| the guide's default pointed at the pre-fix form or another wrong form | 6 |
| only a reading rule from the matching rule book applied (constant loaded first → named constant), contrary to the default | 1 |
| the guide had nothing to say (operand order, a float temporary) | 2 |
| not a style question (class identity, naming, indirect fixes from header changes) | 10 |

Of the 25 cases where a style choice between a "before" and an "after" form existed, the defaults
alone predicted the winning form in 16 (64%) and the losing form in 6 (24%). The hits were
indexed loops (5), literals for pooled constants (2), compare direction and inclusive bounds (2),
work-first branches (2), temporaries for vectors and colours (2), removing an invented local (2),
and the memory-manager local (1). **Five of the six misses, and both silent cases, were about
adding a local for a member or float** (the sixth was an engine constructor that used an
initialiser list): the one axis on which the team's habit does not predict the individual case.
That is why the guide now treats locals as something to read from the binary rather than to
default. The sample is small; the hit rate should be read as "about two in three", not as 64%.

## Method and limits

- Counts over our source measure our reconstruction. They are evidence of the original only for
  forms that change the compiled code, and only in byte-identical functions; matched functions are
  biased towards small ones (56% of functions under 64 bytes are matched, 11% of those between
  512 and 1,023 bytes, under 1% above), so habits specific to large functions rest mostly on
  the binary.
- The fix ledger over-represents edits away from decompiler-shaped code, which inflates every
  "the natural form won" count.
- Unit boundaries come from a marker that every file including the maths header has; a file that
  did not include it would be invisible and merged into its predecessor.
- Section 0's file is one file by one author at one date; its formatting and naming conventions
  are taken as the project's because strings elsewhere agree with them, but brace style and
  spacing are attested only there.
- Clustering cannot separate people from kinds of work; the neighbourhood differences in section 3
  are small-sample and are offered as fingerprints of habits, not of individuals.
- Scripts and raw tables are kept with the project notes.
