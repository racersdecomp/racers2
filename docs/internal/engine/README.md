# The Saracen II engine

> **Internal page** (decompilation material): not for clean-side readers. See [internal/README.md](../README.md).

LEGO Racers 2 (PC, 2001) was developed by Attention to Detail (ATD) on an in-house engine. The
engine names itself only in its window class and single-instance mutex, both `"Saracen II"`. A
registry key under `Attention To Detail` holds its rendering options. One source path survived in the
executable (`C:\Dev\Lego Racers 2\Game Code\Effects\Dust Puffs.cpp`), which shows that the original
tree used folders and descriptive file names with spaces. The decompilation's file names are its own.

These pages describe the engine as far as the decompiled code establishes it. Everything is backed by
code at the addresses given. Purposes the code does not state are marked [inferred], and
observations from running the game with our code substituted are marked **[run]**.

| page | contents |
|---|---|
| [boot-and-main-loop.md](boot-and-main-loop.md) | static initialisers, `WinMain`, device start-up, disc check, intro movies, the main loop, one frame, the timing model |
| [objects.md](objects.md) | `cObject`, the object list, factories, the game manager and its sub-managers, the class hierarchy, where names come from |
| [subsystems.md](subsystems.md) | memory, timing, display, sound, input, AI, physics and collision, cameras, game flow and front end |
| [developer-style.md](developer-style.md) | how the original source was written: layering, the object model as a design, style differences between subsystems, statement- and instruction-level idioms, a proposed source tree |
| [network.md](network.md) | the unreleased DirectPlay 8 session layer and lockstep input exchange |

## Architecture in one paragraph

A Win32 application with a `PeekMessage` loop calls one frame function. That function advances a
**fixed 30 Hz simulation** as many steps as needed to catch up with an input clock, then renders
once. The input clock is driven by a 28 ms multimedia-timer poll. Nearly everything in the game is a
`cObject` in one sorted object list, and each simulation step sends every object a per-tick update.
Objects are created **by class name through registered factories**, mostly from level files that are
flat lists of (class name, description) records. A global game manager owns about twenty named
sub-managers: race, battle, hub area, HUD, menus, effects, weapons, network and so on. Its mode
member selects between front end, racing, battle and bonus games. Rendering is Direct3D 8 with
statically linked D3DX8. Sound is DirectSound 8 with three output-driver variants. Input is
DirectInput 8 behind a controller-record abstraction that the network layer's lockstep also uses.
All data comes from one compressed archive through a file catalogue.

## Third-party code in the executable

| code | how it was identified |
|---|---|
| Microsoft C runtime (LIBCMT, static) | byte patterns from the library objects |
| D3DX8 (DirectX 8 SDK) | byte patterns |
| DirectShow base classes (`strmbase`, DirectX 8 SDK sample code) | compiled from the SDK's source and compared |
| libvorbis 1.0rc1 and libogg (1.0rc1/rc2, identical) | compiled from the release tarballs and compared |

See [../toolchain/compiler.md](../toolchain/compiler.md#library-code-identified-by-pattern-matching).

## Related games

The same developer's next racing game (Drome Racers, 2002) is reported to use the same engine. This
project has not examined it.
