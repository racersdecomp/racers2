# Input

## Devices

- Keyboard, mouse and joysticks are read through DirectInput 8. Keyboard and mouse are opened in
  foreground, non-exclusive mode; joysticks are enumerated at start-up and may get force-feedback
  effects. [DERIVED; verify: API trace at start-up.]
- The front end and the races read the keyboard through DirectInput. Only the movie skip uses the
  asynchronous key state of the Windows API. [OBSERVED: scripted input delivered through those two
  routes drives the retail game from the main menu into a race.]

## Polling

- Input is sampled on a periodic multimedia timer, not on the main thread, every **28 ms**
  (1000/30 − 5, rounded down). [DERIVED; verify: an API trace shows the periodic timer and its
  period.]
- Each sample first tries to take the named mutex `ATDControlInterfacePollMutex`; if it is held, the
  sample is skipped. [DERIVED; verify: API trace of the timer callback's mutex calls.] The mutex name is session-wide, so two instances of the game running
  at once interfere with each other's polling. [OBSERVED]
- **Input frames.** The input clock counts *input frames* of 1/30 s of real time since the clock
  started. At each sample the game computes the current input-frame number; if one or more input
  frames have begun since the previous sample, the devices are read once and that control state is
  recorded for every new input frame. The 28 ms period, shorter than a frame, makes sure that
  normally every input frame gets its own sample. [DERIVED; verify: hold a key for a known number
  of milliseconds under scripted input and count the frames in which it is seen.]
- The input-frame count is the clock the simulation follows ([timing.md](timing.md)). [DERIVED;
  verify as in [timing.md](timing.md).]

## Controllers

- Game-side input goes through **controller records**: one per player slot, eight in all. Each maps
  device inputs to game controls through bindings and keeps a history of 0x10000 bytes of recent
  control states. [DERIVED; verify: the size of the histories in `ControlData.dat`.]
- The histories can be saved and replayed with `/savecontroldata` and `/loadcontroldata`
  ([../formats/other.md](../formats/other.md)). [DERIVED; verify: run with the switches.]
- The key bindings and their defaults are [UNKNOWN] here; they can be read from the in-game options
  screens.

## Open questions

- The mapping from device inputs to game controls. [UNKNOWN]
- The time source of the input clock (performance counter, time-stamp counter or multimedia
  timer). [UNKNOWN]
