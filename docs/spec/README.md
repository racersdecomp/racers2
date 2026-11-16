# LEGO Racers 2 (PC, 2001): behavioural and data specification

This directory is the **specification set**. It says what the game and its data files *do*: file
layouts, run-time behaviour, external interfaces, and how to compare an implementation against
recordings of the original. It does not say how the original program is written.

## The reading rule

**A clean-side implementer may read `docs/spec/` and nothing else in this repository.** Not the
source tree, not the tools, not `docs/internal/`, not the notes, not the commit history. Pages in
this directory link only to each other and to public external documents.

## Contents

| page | covers |
|---|---|
| [CONTRIBUTING.md](CONTRIBUTING.md) | the writing rules and a checklist, for anyone adding to this set |
| [questions.md](questions.md) | questions from the clean side and their answers |
| [interfaces.md](interfaces.md) | command-line switches, registry values, files read and written, named system objects, the data-source setting |
| [oracles.md](oracles.md) | the behavioural test oracles: state traces, draw-call traces, screenshots, and how to compare against them |
| [formats/](formats/README.md) | file formats: archive, world files, textures, models, audio, strings, settings, saves, input recordings |
| [behaviour/boot.md](behaviour/boot.md) | what happens from launch to the first menu |
| [behaviour/timing.md](behaviour/timing.md) | the fixed simulation step, catch-up, rendering rate, numeric precision |
| [behaviour/input.md](behaviour/input.md) | input devices, polling rate, controller records |
| [behaviour/game-flow.md](behaviour/game-flow.md) | game modes, race phases, front end, HUD |
| [behaviour/simulation.md](behaviour/simulation.md) | how a level is assembled from world records, objects, physics, AI, cameras |
| [behaviour/rendering.md](behaviour/rendering.md) | the graphics device, texture creation, render settings |
| [behaviour/audio.md](behaviour/audio.md) | sound effects, music, voices |

## How each statement is known

Every statement carries one of these tags, either inline (`[OBSERVED]`), in a "known" column of a
table, or as a section default ("Default for this section: OBSERVED"), which any inline tag
overrides.

| tag | meaning |
|---|---|
| **OBSERVED** | Established from the game's data files or its behaviour when run; anyone with a copy can reproduce it. Where the means is not obvious, a "check" says how (for example: decode every file of a type and compare sizes; trace the program's calls to the operating system or DirectX; play to a given point and watch). |
| **DERIVED** | Known so far only from analysis of the original program. These are the sensitive statements. Each one is stated as behaviour and, where possible, carries a *verify* note describing a black-box test that would turn it into OBSERVED. |
| **COMMUNITY** | Publicly documented elsewhere; the source is named. |
| **UNKNOWN** | Not established. Listed so that nobody mistakes silence for knowledge. |

Observing the program from outside, by tracing its calls into Windows and DirectX, inspecting the
files it opens, and sampling its state while it runs through a recorder, counts as observation.
Reading or disassembling its code does not.

## How questions are answered

Questions from the clean side are asked **in writing** and appended to [questions.md](questions.md).
Answers describe **behaviour only**: what the game does, what a file contains, what a measurement
shows. An answer never contains code, pseudo-code that follows the original's structure, addresses,
or names invented by the decompilation. Each answer is tagged like any other statement, and the
answer is also folded into the relevant page.

## Provenance

This set was produced by the **dirty side**: by people and agents who have read the decompilation
of the original executable. It was rewritten on 2026-11-15 from the project's earlier
documentation, which was derived from the decompiled code, under the rules in
[CONTRIBUTING.md](CONTRIBUTING.md). During the rewrite, many format statements were checked
directly against the data files of a retail copy; those are tagged OBSERVED and say what was
checked. Community facts were taken from earlier recorded notes that name their sources; no web
access was used for the rewrite. Statements whose only basis is the decompilation are tagged
DERIVED. No code, addresses, decompiled identifiers or text from the game's files were carried
over. No game data is included: the checks describe how to repeat them on one's own copy.

LEGO is a trademark of the LEGO Group. This project is not affiliated with or endorsed by the LEGO
Group or Attention to Detail.
