# Audio

File formats are in [../formats/audio.md](../formats/audio.md).

Default for this page: DERIVED (verify: API trace of DirectSound calls, and listening).

## Output

- Sound uses DirectSound 8, created after the graphics and input devices ([boot.md](boot.md)).
- There are three output modes, **mono**, **stereo** and **3D**, each driving DirectSound in its
  own way. The quality setting chooses the mode; `/highqualitysound` and `/lowqualitysound`
  override it at start-up ([../interfaces.md](../interfaces.md)).
- Sound effects can be switched off (`/nosfx`), and music (`/nomusic`).

## Effects

- Up to **12** sound effects play at once.
- Effects are loaded on first use from the `.aif` files named in the game data.
- Reverb is set per area of the world: the world files contain reverb areas, gateways between them
  and a reverb initialiser (`cReverbArea`, `cReverbGateway`, `cReverbInit` [OBSERVED in the world
  files]).

## Music

- Music plays from the streamed theme files ([../formats/audio.md](../formats/audio.md#music-streams)),
  decoded continuously into a streaming DirectSound buffer.
- Without the streamed files, music falls back to CD audio tracks played through the Windows MCI
  `cdaudio` device.

## Open questions

- Which theme and track play in which situation. [UNKNOWN here; observable by playing.]
- How the 3D mode positions sounds (listener, distance model). [UNKNOWN]
