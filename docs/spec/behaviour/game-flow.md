# Game flow: modes, race phases, front end, HUD

Verify for every DERIVED statement on this page unless it says otherwise: play to the situation
with a state trace running ([../oracles.md](../oracles.md)) and compare.

## Top-level modes

At any moment the game is in one of these modes. The numbers are the codes used by the state-trace
format ([../oracles.md](../oracles.md)); they are trace codes, not something an implementation has
to store. [DERIVED for the set of modes and their codes; each mode is OBSERVED as a distinct
situation by playing.]

| code | mode |
|---|---|
| 0 | front end and start-up |
| 1 | setting up the chosen game type |
| 2 | waiting for the disc, then continuing |
| 3 | the hub area (the `/foyer` switch goes straight here) |
| 4 | racing |
| 5 | battle mode |
| 6 | bonus game |

## Race phases

Within a race, the race runs through these phases (trace codes as above). [DERIVED; the visible
phases (start lights, racing, finish, cut-scene, fade) are OBSERVED by playing.]

| code | phase |
|---|---|
| 0 | set-up |
| 1 | start lights |
| 2 | **racing** |
| 3, 4 | finish sequence (3 is also seen at the start of attract-mode demo races [OBSERVED in recordings]) |
| 5 | waiting for other players over the network (not reachable in the retail game) |
| 6 | finish |
| 7 | cut-scene |
| 8 | leaving |
| 9 | fade |
| 10 | shut down |
| 12 | restart |

"Mode 4 and phase 2" is the oracle's test for "a race is in progress". [OBSERVED: recordings of the
original reach that state under scripted input from the main menu.]

## The sequence above the modes

A top-level sequence runs the start-up states and the menus: start, waiting for the disc, menus,
loading, saving and settings states, the car builder and race set-up, restart, idle. [DERIVED]

## Front end

The front end is a stack of menu screens built from a small set of widget types: choices, sliders,
toggles, numbers, name entry and similar. [DERIVED for the structure; the widgets are OBSERVED on
screen.] Attract mode runs when the front end is left idle. [DERIVED]

## HUD

The race overlay is drawn from a table of sprites and a set of text slots. Its layout comes from the
HUD position files in the archive ([../formats/other.md](../formats/other.md)). [DERIVED]

## Network play

The executable contains an unfinished peer-to-peer network mode. No menu of the retail game offers
it, and it is out of scope for this specification. [DERIVED for its existence, no black-box check
known; COMMUNITY: a former
developer's account, relayed on Rock Raiders United (topic 5916), describes network play as cut
because of determinism and synchronisation problems.]

## Open questions

- The full menu tree and the transitions between screens. [UNKNOWN here; observable by playing.]
- Race rules: lap counts, positions, pick-ups and weapons, scoring. [UNKNOWN here; observable by
  playing and from state traces.]
