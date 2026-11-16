# Timing model and numeric precision

## Fixed simulation step, variable rendering

- **Simulation tick.** The game world advances in fixed ticks of 1/30 s. Every tick applies the same
  sequence: motion and physics of every physical object; collision and contact resolution, during
  which the AI decides; then one behaviour update for every object that is not frozen; the tick
  counter then increases by one. [DERIVED; verify: a state trace sampled every presented frame
  shows positions changing only in whole-tick steps; see [../oracles.md](../oracles.md).]
- **Input clock.** The ticks follow an *input clock* that counts input frames of 1/30 s of real
  time ([input.md](input.md)). At each displayed frame the game runs
  as many ticks as needed for the tick count to catch up with the input clock: zero, one, or
  several. [DERIVED; verify: with the machine artificially slowed, game time still keeps pace with
  real time and frames show larger jumps.]
- **Catch-up limit.** After a long stall the catch-up is limited to about one second of game time.
  [DERIVED; verify: suspend the process for several seconds and count the ticks run afterwards.]
- **Sound** is updated once per displayed frame, after the ticks. [DERIVED; verify: API trace, sound calls between the last tick and the draw calls.]
- **Rendering** happens once per displayed frame, after the ticks, whatever their number, at
  whatever rate the machine achieves. [DERIVED; verify: draw-call traces of consecutive frames
  during a pause show identical content.] Whether the `VSync` registry option ties the rate to the
  display refresh, as its name suggests, is [UNKNOWN].
- **Determinism.** Because the world advances only in ticks driven by input samples, two runs with
  the same inputs per tick should evolve identically, apart from anything that reads real time.
  [DERIVED; verify: two recordings in the deterministic clock mode of [../oracles.md](../oracles.md).] Known exception: one random-number stream is used by cosmetic effects tied to sound
  playback, which follows real time; it differs between runs of the original with identical
  inputs. [OBSERVED: across repeated recordings of the original with scripted input.]

## Numeric precision

- At the start of every frame the game sets the x87 floating-point unit to **24-bit (single)
  precision**. [DERIVED; verify: inspect the floating-point control word of the game's main thread
  at any point during a frame.] Direct3D 8 also selects single precision by default when it creates
  a device unless asked to preserve the FPU state [COMMUNITY: DirectX 8 SDK documentation of
  `D3DCREATE_FPU_PRESERVE`], so the game's whole run uses single precision.
- **Consequence.** All intermediate results of floating-point arithmetic are rounded to single
  precision, not just stored values. An implementation that wants bit-identical state traces must
  evaluate in IEEE single precision with round-to-nearest, including intermediate results; one
  that evaluates in double or extended precision will drift from recordings of the original.
  [Consequence of the above; OBSERVED as a fact about x87 arithmetic.]
- Conversion of floating-point values to integers in the game follows two different rules in
  different places: truncation toward zero, and the FPU's current rounding mode (round to
  nearest). [DERIVED; no black-box check known in general; where it matters for a specific
  quantity, the page that describes the quantity says so.]

## Speed and units

- **Speed shown on the HUD** = |velocity| × 2.2374 when velocity is in world units per second; the
  readout is in miles per hour, so one world unit is about one metre (1 m/s = 2.23694 mph).
  [DERIVED; verify: compare the HUD readout with the speed computed from position differences in a
  state trace.]
