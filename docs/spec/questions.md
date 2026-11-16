# Questions and answers

Questions from the clean side are appended here in writing, newest last. Answers describe
behaviour only (see [README.md](README.md#how-questions-are-answered)) and are tagged. Every answer is
also folded into the page it concerns.

Format:

    ## Q<n> (<date>): <one-line question>
    <the question as asked>
    **Answer** (<date>): <behavioural answer, tagged>. Folded into: <page>.

No questions yet.

## Register: DERIVED statements with no black-box check

Statements known only from analysis of the original, for which no outside test is known yet. They
are the first candidates for questions, for new recording fields, or for experiments. (DERIVED
statements that *do* carry a verify note are not listed; they can be confirmed by anyone with a
copy.)

| page | statement | why no check |
|---|---|---|
| [behaviour/simulation.md](behaviour/simulation.md#objects) | Objects are updated in a fixed order within a tick: by a per-class type code, parents before children | traces show only the outcome of a tick |
| [behaviour/simulation.md](behaviour/simulation.md#physics-and-collision) | The order of the steps within a tick: motion, AI decision, collision-body sync, contacts, constraints and forces, post-physics step, then behaviour updates | as above |
| [behaviour/simulation.md](behaviour/simulation.md#physics-and-collision) | The collision world is a grid of 32 cells per side over ±725 units | no visible effect known |
| [behaviour/simulation.md](behaviour/simulation.md#objects) | The executable registers roughly 80 object classes | only the 61 names used by the shipped worlds are observable in data |
| [behaviour/timing.md](behaviour/timing.md#numeric-precision) | Float-to-integer conversions use truncation in some places and round-to-nearest in others | depends on the quantity; no general test |
| [behaviour/boot.md](behaviour/boot.md) | The start-up benchmark produces a CPU speed rating | its use is unknown, so its effect cannot be tested |
| [behaviour/rendering.md](behaviour/rendering.md#a-frame) | Draws are batched by material and render state | inferred from the renderer's structure; a trace shows the order but not the reason |
| [formats/audio.md](formats/audio.md#ogg-vorbis) | An Ogg Vorbis streaming player exists (libvorbis 1.0 rc1) | no file for it is known |
| [behaviour/game-flow.md](behaviour/game-flow.md#network-play) | An unfinished network mode exists | not reachable from the retail menus |
| [interfaces.md](interfaces.md#the-data-source-setting) | A separate development flag opens an editor window and disables the archive redirect | the retail game offers no way to set it |
| [interfaces.md](interfaces.md#the-data-source-setting) | The meaning of data-source values 1 and 2 | only testable with a patched executable (as the community did for 0) |
