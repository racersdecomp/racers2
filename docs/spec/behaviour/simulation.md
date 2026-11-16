# Simulation: objects, levels, physics, AI, cameras

## Objects

- Nearly everything in a running game is an *object* of a named class: managers, cars, scenery,
  cameras, effects, the HUD. [DERIVED; no black-box check known: an implementation may organise
  its world differently as long as the behaviour matches.]
- Objects in a level are created from world records by **class name**
  ([../formats/world.md](../formats/world.md)). The class names are strings in the world files;
  the five shipped worlds use 61 distinct names between them, for example `cGeneralStatic`,
  `cGeneralMobile`, `cCheckPoint`, `cKillSphere`, `cSkyBox`. [OBSERVED: obtain the full list by
  walking the records of each world file.] The executable registers roughly 80 object classes by name.
  [DERIVED; no black-box check known beyond finding the names as strings in the executable.]
- Each object has an instance name, an optional parent named by instance name, a position and a
  rotation from its record, and class-specific data. [DERIVED for the semantics; the record layout
  is OBSERVED]
- **Per tick**, every object that is not frozen receives one behaviour update, after the physics
  of that tick ([timing.md](timing.md)). The order in which objects are updated within a tick is
  fixed: objects are ordered by a per-class type code, and a parent always comes before its
  children. [DERIVED; no black-box check known for the exact order. It matters only where objects
  read each other's state within one tick.]
- An object can be found by instance name, optionally restricted to the active layers. [DERIVED;
  verify: `/startpos` with a start-position object's instance name ([../interfaces.md](../interfaces.md)).]

## Levels

A level is a world file plus a choice of **layer sets**: a static set and the sets for the
situation (a particular track, the hub area, a battle arena). Changing the situation adds or
removes layers without reloading the world ([../formats/world.md](../formats/world.md#layers)).
[DERIVED for the mechanism; OBSERVED for the set names in the files.]

## Physics and collision

Default for this section: DERIVED, no black-box check known for the order of the steps within a
tick (state traces show only its result). These are the parts known so far; the rules of motion
themselves are not yet specified.

- Each tick, in order: every physical object's motion step; then the AI's decision step;
  synchronisation of collision bodies with the moved objects; collection of contacts; application
  of a global list of constraints and forces; and a per-object post-physics step.
- Cars, wheels, skeletons and cameras are rigid bodies; a body can be attached to a parent body.
- Collision geometry comes from the `COLD` chunks of models ([../formats/models.md](../formats/models.md))
  and from collision grids. Candidate pairs are found by sorting objects along axes and comparing
  their extents (sweep and prune).
- The collision world is organised as a grid of 32 cells per side covering ±725 world units around its
  centre. [UNKNOWN: what happens to objects outside it.]
- **Measured quantities** to be taken from recordings of the original (state traces,
  [../oracles.md](../oracles.md)): acceleration and top speed per car, turning response,
  behaviour on contact with walls and other cars. [UNKNOWN until measured.]

## AI

- Track data for the AI is a supervisor object with sections and quads (`cAISupervisor`,
  `cAISection`, `cAIQuad` in the world files [OBSERVED]); the quad records are discarded at load
  ([../formats/world.md](../formats/world.md#loading)) [DERIVED].
- Kill spheres and kill boxes (`cKillSphere`, `cKillBox` [OBSERVED in the world files]) are volumes
  that reset a racer who enters them. [DERIVED; verify: drive into one.]
- AI drivers steer the cars; there are AI variants for walking machines, for characters, and for
  the battle and bonus modes. [DERIVED; verify: the classes named in the world files.] Their rules are not yet specified. [UNKNOWN]

## Cameras

- Three race cameras exist at a time; cinematic cameras and camera targets
  (`cCinematicCamera`, `cCinematicTarget` [OBSERVED in the world files]) and a camera director run
  the cut-scenes. [DERIVED; verify: cut-scene camera transforms in a draw-call trace.]
- A camera is itself a rigid body attached to what it follows. [DERIVED; verify: camera motion in
  a state trace lags and overshoots like a body, not like a fixed offset.]

## Random numbers

The game uses several independent random-number streams; one of them follows sound playback and so
differs between runs ([timing.md](timing.md)). The recurrence and seeding of each stream are not
yet specified. [UNKNOWN; needed before an implementation can reproduce recordings that involve
randomness.]
