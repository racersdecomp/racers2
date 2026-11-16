# Rendering

Everything on this page can be checked with a trace of the game's calls into Direct3D 8; the
draw-call trace of [../oracles.md](../oracles.md) records most of it.

## Device

- Direct3D 8, hardware (HAL) device, on the adapter chosen by `/device` or by default the first
  adapter with hardware transform and lighting. [DERIVED; verify: API trace.]
- Display mode from `/width`, `/height`, `/bpp`, `/hz`, or else from the settings file
  ([../formats/other.md](../formats/other.md)); full screen unless `/windowed`. [DERIVED; verify: run with the switches.]
- The registry rendering options ([../interfaces.md](../interfaces.md#registry)) are applied at
  device creation: hardware transform and lighting, vertex-buffer usage (`WriteOnlyVBs`,
  `LargeVBs`), dithering, anti-aliasing, triple buffering, vertical sync, and a vendor-specific
  option. [DERIVED for their existence; their exact effects are UNKNOWN.]
- `/wireframe` sets the fill mode to wireframe for everything. [DERIVED; verify: run with it.]

## Textures

How textures are created from the `.MIP` data (compressed formats, size limits, memory-based
reduction, detail-based level dropping) is in
[../formats/textures.md](../formats/textures.md#effect-on-the-device-texture). In memory the
renderer has room for 0x7D (125) materials, 0x340 (832) texture entries and 0x20 (32) animated
texture sequences. [DERIVED: capacity limits of the original; the shipped data stays inside
them; verify only with oversized data in loose-files mode.]

## A frame

Once per displayed frame, after the simulation ticks ([timing.md](timing.md)):

1. The world is drawn once, by walking the game's objects; each object draws its own models.
   Objects carry a bounding sphere that is used to skip those that cannot be seen. [DERIVED; the
   exact visibility rule is UNKNOWN.]
2. Draws appear to be batched by material and render state. [DERIVED, inferred from the
   renderer's grouping structures; verify in a draw-call trace.]
3. The HUD and menus are drawn as screen-space sprites and text from bitmap fonts
   ([../formats/textures.md](../formats/textures.md#bitmap-fonts)). [DERIVED; their position in
   the frame's draw order is in the draw-call trace.]
4. The frame is presented. [OBSERVED]

The exact sequence of clears, state changes, texture bindings and draws for a given frame is what
the draw-call trace records, and it is the reference: see [../oracles.md](../oracles.md). Where this
page and a recording of the original disagree, the recording wins.

## Movies

Movie frames are drawn into a texture by the game's own renderer ([boot.md](boot.md)). [DERIVED; verify: draw-call trace during a movie.]

## Open questions

- The meaning of each registry rendering option. [UNKNOWN]
- Visibility and level-of-detail rules (which objects or model groups are drawn at what distance).
  [UNKNOWN]
- Lighting, fog and the sky. [UNKNOWN here; observable in draw-call traces.]
