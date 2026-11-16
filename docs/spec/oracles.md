# Behavioural test oracles

An implementation is checked against **recordings of the original game**: state traces, draw-call
traces and screenshots. This page defines what a recording contains and how two recordings are
compared, so that an implementation can emit the same records from its own state and be compared
mechanically.

**Recordings are never part of this repository.** Each user makes them from their own copy of the
game. They contain the game's imagery and data and must not be distributed. The recorder that
observes the original is operated by the dirty side; this page describes only its output.

Default for this page: these are definitions of the project's own recording formats, so they are
neither OBSERVED nor DERIVED; the meanings of the recorded *quantities* are tagged where they occur
on the behaviour pages.

## Common conditions

- **Scripted input.** Keys are fed from a script whose times are in game time, so the same
  script produces the same inputs per tick in every run. A *key clock* counts presented frames, so
  a script stretches with slow loading instead of racing ahead of it.
- **Clock control.** Recordings can be made with all game clocks accelerated by a factor, or with a
  fixed fake clock that advances by exactly one tick per presented frame (deterministic mode).
- **Movies** can be skipped at once ("fast start"), because the moment at which the intro movies
  can be skipped depends on loading time and makes runs diverge.
- **Several instances.** Up to eight instances can record side by side; the single-instance and
  input-poll mutex names are made unique per process for this purpose.

## State traces

A state trace samples chosen game state once per presented frame, just before the frame is shown.

**File format.** Plain text, one line per sampled frame:

    <frame number> <key clock in ms> <v1> <v2> ... <vN>

Each *v* is one 32-bit value as 8 hexadecimal digits, or `?` if it could not be read. The columns
are fixed by a *field list* agreed for the recording; a float column holds the IEEE single-precision
bit pattern, an integer column a two's-complement int32. A line with the wrong number of columns
(cut short at the end of a run) is ignored.

**The race field list** (the standard one):

| column | type | meaning |
|---|---|---|
| `mode` | int | top-level mode code ([behaviour/game-flow.md](behaviour/game-flow.md#top-level-modes)) |
| `racestate` | int | race phase code ([behaviour/game-flow.md](behaviour/game-flow.md#race-phases)) |
| `nracers`, `nhuman` | int | number of racers, number of human players |
| `rng`, `rng1`, `rng2`, `rng3` | int | the state of four random-number streams (optional: see below) |
| then for each racer *i* = 0 … 7: | | |
| `r<i>.racer` | id | identity of the racer; ignored in comparison |
| `r<i>.lastx/y/z` | float | the racer's position at the last progress update |
| `r<i>.cp`, `r<i>.nextcp` | int | current and next checkpoint index |
| `r<i>.dist` | float | distance measure towards the next checkpoint |
| `r<i>.dirx/y/z`, `r<i>.dirvalid` | float, int | direction of travel used for progress, and whether it is valid |
| `r<i>.lap`, `r<i>.laps` | int | current lap, laps in the race |
| `r<i>.progress` | float | overall progress measure along the track |
| `r<i>.flags` | int | progress flags |
| `r<i>.place` | int | race position |
| `r<i>.timer` | int | lap timer; ignored in comparison (it follows real time) |
| `r<i>.rot.x/y/z/w` | float | orientation quaternion |
| `r<i>.pos.x/y/z` | float | position, world units (about one metre) |
| `r<i>.vel.x/y/z` | float | velocity, world units per second |
| `r<i>.angvel.x/y/z` | float | angular velocity |

An implementation emits the same columns from its own state. Columns it does not model (for example
the random-number states, or the progress flags until their meaning is specified) are written as
`?` and are then not compared.

**Comparison.**

1. **Alignment.** By default the traces are aligned on the race: sample 0 of each is its first
   sample with `mode` = 4 and `racestate` 2 or 3 (3 is seen at the start of attract-mode demo
   races). Alternatively, absolute frame numbers are matched.
2. **Noise floor.** At least two recordings of the original with the same script are made. For each
   float column the tolerance is the largest difference between them at any aligned sample; an
   integer column that differs between them is excluded. (For example, one random-number stream
   follows sound playback, which runs on real time, and differs between runs of the original.)
3. **First divergence.** Samples are compared in order. The result is the first sample and column
   where the implementation differs from the reference by more than the tolerance (any difference
   for integers), or "equal over the common span" with the number of samples compared. `?` against a
   value counts as a difference unless the column is excluded.
4. A derived check: the racer's speed in miles per hour, |vel| × 2.2374146, is compared with what the
   HUD shows.

## Draw-call traces

A draw-call trace records every graphics call that affects one presented frame, as numbers and
content hashes only (never pointers).

**File format.** Plain text, one record per line, in call order. State lines are written lazily:
just before a draw, every state that changed since the previous draw is written.

| line | fields |
|---|---|
| `frame <n> at <ms> ms` | header: the frame number and the key clock |
| `clear <rects> <flags> <colour> <z> <stencil>` | a clear: number of rectangles, the Direct3D clear flags and colour (hex), depth (3 decimals), stencil |
| `rs <state> <value>` | render state *state* (the Direct3D 8 render-state number) now has *value* (hex) |
| `ts <stage> <state> <value>` | texture-stage state of stage 0-3 |
| `tex <stage> <id>` | texture bound to a stage: `-` for none, else `<w>x<h>/f<format>/l<levels>:<hash>` (see below) |
| `xf <m> <16 numbers>` | transform *m* (0 world, 1 view, 2 projection, 3 texture 0), row-major, 3 decimals |
| `vp <x> <y> <width> <height>` | viewport |
| `draw <kind> prim <type> n <count> fvf <format> verts <v> bbox <x0> <y0> <x1> <y1> pos <hash> col <hash> uv <hash> v <samples>` | a draw: call kind (`DP`, `DIP`, `DPUP`, `DIPUP` for the four Direct3D 8 draw calls), primitive type and count, flexible vertex format (hex), vertices used, the x/y bounding box of the vertex positions (1 decimal), hashes of positions, colours and first texture coordinates, and up to four sample vertices |

**Numbers.** Floats are written with a fixed number of decimals, rounded half up; `nan` for NaN;
`big` / `-big` outside ±10⁸; never `-0`.

**Hashes** are 32-bit FNV-1a (offset basis 2166136261, prime 16777619) over:

- *texture*: level 0 of the texture, row by row, width × bytes-per-pixel bytes per row (4 for
  32-bit formats, 1 for 8-bit formats, 2 otherwise); for DXT formats the raw level data, at most
  1 MiB. `nolock` if the texture could not be read. Non-2D textures are written as
  `type<t>/levels<n>`.
- *positions*: for each vertex used, in index order, x, y, z each multiplied by 4 and rounded half
  away from zero to an int32 (little-endian bytes);
- *colours*: the 4-byte diffuse colour of each vertex used;
- *texture coordinates*: the first (u, v) of each vertex used, each multiplied by 4096 and rounded
  half away from zero to an int32.

A hash is 0 when the vertex format has no such component; `(vertices not read)` replaces the vertex
part when the vertex data could not be read.

**Comparison.**

1. Each draw gets a *signature*: kind, primitive type, count, vertex format, and the stage-0
   texture. The two frames' draw lists are aligned on signatures with a longest-matching-blocks
   sequence alignment.
2. In replaced blocks, draws are paired position by position when kind, primitive type and count
   agree; the rest are *missing* (only in the reference) or *extra* (only in the implementation).
3. For each pair, differences are reported by category, most visible first: **missing**, **extra**,
   **draw** (primitive, count or format), **pos** (bounding boxes differ by more than 0.6 in any
   coordinate, or position hashes differ), **col**, **uv**, **tex** (texture identity on any stage),
   **state** (any render, stage, transform or viewport state).
4. Differences that also occur between two recordings of the original are masked as unstable.

## Screenshots

Screenshots are the back buffer at presentation, taken at given times (from the first frame of the
scene) as a *burst* of several consecutive frames, by default 8 frames 125 ms apart, so that
animations are covered.

**Comparison.** A pixel of an implementation frame *differs* if some colour channel differs by more
than 40 from the same pixel in **every** frame of the reference burst. The image is divided into
8 × 8-pixel cells; cells where two recordings of the original differ are *unstable* (grown by one
cell in each direction) and ignored. A time point counts as different when at least 40 differing
pixels remain outside the unstable cells. Differences are reported as bounding boxes of connected
groups of differing cells.

## Standard scenarios

| scenario | what is recorded |
|---|---|
| boot | launch to the intro movies, about 20 s |
| menu | launch with movies skipped, no input; times count from the first frame of the main menu (the first frame with at least 50 draws) |
| race | scripted keys from the main menu into an arcade race, accelerating; state trace from the race start |
| intro | the intro movies, no input |
