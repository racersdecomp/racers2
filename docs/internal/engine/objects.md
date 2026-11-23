# Objects, factories and the class hierarchy

> **Internal page** (decompilation material): not for clean-side readers. See [internal/README.md](../README.md).

Saracen II is built around one object model. Almost everything in a running game is a `cObject`:
managers, cars, scenery, cameras, effects and the HUD. These objects live in one sorted object list,
are created by name through registered factories, and receive the same virtual calls every frame.

## Where the class names come from

The executable has **no RTTI and no debug information**, so there are no compiler-recorded class
names. Names in this documentation come from three places:

| kind | example | how reliable |
|---|---|---|
| class names registered with the object factories (about 75 strings such as `cCar`, `cGeneralMobile`, `cTerrain2`, `cLayerManager`) | `cGeneralStatic` | real: these strings are in the binary and are the keys world files use |
| names passed to the tagged memory allocator, object instance names, log messages | "Game Manager", "Main Object List", `cFileCat: File entry list` | real names of *things*, sometimes of classes |
| names chosen by the decompilation | `cObject`, `cObjectList`, `cGameFlow`, `cSkelMobile`, `cFrontEnd` | descriptive guesses, chosen to fit the evidence |
| placeholders | `cUnk0x5308d0`, `FUN_004a2f10`, `VTable0x18`, `m_unk0x58`, `g_unk0x554450` | named after an address or offset because nothing better is known |

A placeholder `cUnk0xNNNNNN` is usually named after the class's vtable or the global holding its
instance. `VTable0xNN` is a virtual method named by its byte offset in the vtable.

## `cObject`

The base class (vtable 0x535240, 0x58 bytes). Its members include:

- a **type id** used as the sort key of the object list; its high byte is a category;
- flags;
- the object's **name** and its **parent's name** (24-byte name buffers);
- a parent pointer;
- a pointer to the object's **description** (the record it was created from);
- a model instance;
- a physics or collision body.

Virtual methods with an established role:

| slot (byte offset) | role | notes |
|---|---|---|
| 0x00 | destructor | |
| 0x08 / 0x0C | attached / detached notifications | |
| **0x10** | initialise | resolves the parent by name and marks the object initialised. Subclasses load their resources here. Called by the object list for newly added objects |
| 0x14 | "restart?" query | [inferred from its caller] |
| **0x18** | per-tick update (time step) | called every simulation step for every object not flagged frozen |
| 0x1C | release / shut down | |
| 0x24 | physics: compute forces and accelerations | runs after contact collection, before 0x20 |
| 0x20 | physics: integrate (for a camera: update the rig) | runs after 0x24, in reverse list order |
| 0x30 | draw | |
| 0x3C | event / message (name, data) | |
| 0x48 | bounding sphere for occlusion | |
| 0x50 | object size | not in the base table (which ends at 0x4C); the first slot subclasses add. E.g. the game manager returns 0x9BE0 |

The full slot-by-slot table, with override counts, is in
[developer-style.md](developer-style.md#22-the-base-interface).

The placeholder names `FUN_004a2f10` (slot 0x10) and `FUN_004a2fe0` (slot 0x1C) appear on many
classes in the source. They are the overrides of these two slots, named after the base class's
implementation addresses.

## The object list

A single list holds every object, sorted by type id (insert 0x4a3290, remove 0x4a3350). Parents are
reordered ahead of their children, and the log message "failed to find the parent object in the
list!" exists for the failure case. Separate sub-lists of physical and collidable objects are
rebuilt when they are invalidated (0x4a34a0). Lookup by name (0x4a3780, 0x4a37f0) can be restricted
by a layer mask.

## Factories

A factory (`cObjectFactory`, vtable 0x536318) has a name and a `create(descSize, desc)` method,
plus two further methods [inferred: a validity query and a description fix-up].

- **Registration.** Each factory is a global object whose constructor registers it, sorted by name.
- **Lookup** is a binary search with a case-insensitive comparison (0x4bd150). Creation by name
  (0x4bd1b0) reports "Unknown object class name '%s'" on a miss.
- **Anchoring.** Two functions (0x49a490 for the game's factories, 0x4e7080 for the engine's) touch a
  method of every factory [inferred: references that keep the linker from discarding factories that
  nothing else refers to; the split suggests 31 game and 25 engine factories].

World files are lists of (class name, description) records; see
[spec/formats/world.md](../../spec/formats/world.md).

## The game manager

A global object at 0x5543f8 (vtable 0x52f528, 0x9BE0 bytes), a `cObject` named "Game Manager".
Many addresses that look like separate globals (0x554450 to 0x5544d4) are really its members.

**Game mode.** The member at 0x554450 is a mode switch handled in its per-tick update (0x4082a0):

| mode | meaning |
|---|---|
| 0 | front end / start-up |
| 1 | set up the chosen game type |
| 2 | wait for the disc, then continue |
| 3 | the hub area ("foyer"; the `/foyer` switch) |
| **4** | racing |
| 5 | battle mode |
| 6 | bonus game |

**Sub-managers.** Its initialise method (0x407250) creates the sub-managers, each an object with an
instance name:

| offset | instance name or class |
|---|---|
| 0x6C | Pause Detector |
| 0x70 | pause screen |
| 0x74 | localisation ("Lego Strings") |
| 0x78 | "Secondary Manager" (the game-flow state machine) |
| 0x7C | Race Manager |
| 0x80 | Battle Manager |
| 0x84 | Foyer Manager |
| 0x88 | HUD Manager |
| 0x8C | save game |
| 0x94 | Text Box Manager |
| 0x98 | NPC Text Manager |
| 0x9C | Bodypart Manager |
| 0xA4 | Effects Manager |
| 0xA8 | SecondaryFX Manager |
| 0xAC | Weapons Manager |
| 0xB0 | Menu Manager |
| 0xB8 | Network App Layer |
| 0xC0 | KillSphereSupervisor |
| 0xC4 | ReverbManager |
| 0xC8 | attract mode |
| 0xCC | font set |

It also creates the collision singletons and eight controller records. A settings block (at +0x130)
and a game-state block (at +0x80EC) are reached elsewhere through two global pointers.

**The Race Manager** (vtable 0x52f740) owns the checkpoint supervisor, the AI supervisor and the
start lights. Its state member has these values: 0 set-up, 1 start lights, **2 racing**, 3-4 finish
sequence, 5 waiting for the network, 6 finish, 7 cut-scene, 8 leave, 9 fade, 10 shut down, 12
restart.

**[run]** The runtime harness uses "game mode 4 and race state 2" as its test for "in a race".

## Class hierarchy

These derivations are established: they are declared in the source with annotated vtables, and the
constructors reproduce the original's vtable stores. Names in `cUnk...` form are placeholders.

```
cObject                                    (123 direct subclasses declared, including all managers)
├─ cGeneralMobile : cObject, cMobilePhysics   (factory "cGeneralMobile")
│  ├─ cUnk0x5308d0
│  │  ├─ cCar ─ cLegoCar
│  │  ├─ cWheel ─ cLegoWheel
│  │  └─ cSkeleton
│  │     └─ cSkelMobile ─ cMiniFigPart, ...
│  └─ cPickup ─ ...
├─ cGeneralStatic : cObject, cUnk0x54      (static scenery: checkpoints, pickups' bases, ...)
├─ cTerrain2 : cObject, cUnk0x54
├─ cCamera : cObject, cMobilePhysics
└─ cBonusGame ─ the bonus game modes

cMobilePhysics       rigid body, also used on its own (car body, weapon bodies)
cObjectFactory    ─ 56 factory classes declared
```

Smaller trees: the application base class and the game's application; the sound output device and
its mono, stereo and 3D drivers; the input device and its keyboard, mouse and joystick classes; the
menu item and about ten widget types; and DirectShow's `CBaseVideoRenderer` with the game's movie
renderer.

Two parts of the tree are acknowledged as unsettled in the source:

- **AI classes.** Two unrelated AI base classes exist, named `cAIController` and `cAIObject` in the
  tree. Which of them corresponds to the factory name `cBergAIObject` has not been settled.
- **Character body parts.** The body-part classes are not yet all moved onto `cSkelMobile`.

## Open questions

- The roles of several `cObject` slots not listed above.
- The placeholder class `cUnk0x5308d0` (the common base of cars, wheels and skeletons) and the
  static-body class `cUnk0x54` have no evidence-backed names.
