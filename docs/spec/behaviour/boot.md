# From launch to the first menu

The observable start-up sequence of the retail game. Steps 1-6 happen before the window shows
anything; the disc check and the movies are the first things the player sees. Default for this
page: DERIVED, with the verification noted per step. Most of the order can be confirmed with an
API-call trace (window, DirectX, file and registry calls) of a normal launch.

1. **Single instance.** The game creates the mutex `Saracen II`. If it already exists, the game finds
   the window of class `Saracen II`, restores it, brings it to the front, and exits. Verify: launch
   twice.
2. **Process set-up.** COM is initialised. The game reserves its working memory as one 25 MiB
   (0x1900000-byte) block at start-up and exits if it cannot get it; if a single block of that size
   is refused it retries with sizes 0x2000 bytes smaller. An implementation need not imitate the
   memory arrangement; the size is given because it is observable in an API trace.
3. **Timer calibration.** The process raises itself to high priority, measures about 250 ms of real
   time with the high-resolution performance counter (falling back to the multimedia timer) against
   the CPU's time-stamp counter, and then runs a short floating-point benchmark whose result is
   used as a CPU speed rating. [UNKNOWN: what the rating affects; perhaps default detail levels.]
4. **Command line.** The command line is stored lower-cased ([../interfaces.md](../interfaces.md)).
   `/backlevel` changes the working directory to its parent here.
5. **Graphics.** The main window is created (class `Saracen II`; a top-most pop-up window in
   full-screen mode), then a Direct3D 8 object and a hardware (HAL) device. The display switches
   are applied here. See [rendering.md](rendering.md).
6. **Input.** DirectInput 8 is created; keyboard and mouse devices are opened (foreground,
   non-exclusive), and joysticks are enumerated. The input poll timer starts
   ([input.md](input.md)).
7. **Sound.** DirectSound 8 is created with one of three output modes chosen by the quality setting
   and the sound switches ([audio.md](audio.md)).
8. **Main loop.** Frames start running ([timing.md](timing.md)). The rest of the start-up is part of
   the game flow, so it is drawn by the normal frame loop.
9. **Disc check.** The game reads `CDpath` from the registry and requires the file
   `<CDpath>language\export.Swe` to exist on a drive that Windows reports as a CD-ROM drive. The
   file's contents are not read. Without it the game waits at an insert-disc screen. [OBSERVED: the
   game waits at that screen when no disc is present.] The check is always active in the retail
   configuration; the loose-files data source avoids it [COMMUNITY: RRU topic 5293].
10. **Intro movies.** Three splash movies play, from the movies path: the first cannot be skipped;
    Escape skips each of the others. [OBSERVED: the disc's `Game Data\Movies` holds three splash
    movies among seven MPEG-1 files.] The movies are decoded with the system's DirectShow MPEG-1
    splitter and decoder; their sound goes through a DirectSound renderer; their pictures are drawn
    into a texture and shown by the game's own renderer. [DERIVED; verify: API trace during the
    movies.] Escape is read from the asynchronous key state here, not through DirectInput.
11. **Front end.** The main menu follows ([game-flow.md](game-flow.md)).

## While running

- The main loop never blocks waiting for window messages, so the game keeps running, and keeps
  rendering, while its window is in the background. [OBSERVED]
- F10 takes a screenshot. [DERIVED; verify: press it and look for a new file.]

## Shutdown

At exit the game releases, in this order, its working memory, its objects, sound, the controllers,
the input devices and the graphics device. [DERIVED; verify: API trace at exit.] Which files are
written at exit is [UNKNOWN].
