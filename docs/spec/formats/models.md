# Models, skeletons, animations and brick grids

Verify for the DERIVED statements of this page unless noted: write a reader to these tables, walk
every shipped file, and compare what it draws with a draw-call trace of the original.

## `.MD2` models (the engine's own `MDLn` format)

Model files use the extension `.MD2`, but they are **not** Quake II MD2: the file starts with an
`MDLn` magic. All values are little-endian.

Checked on a retail copy [OBSERVED]: of 1,021 `.MD2` files, 1,003 start with `MDL2`, 14 with `MDL0`
and 4 with `MDL1`. The tag `COLD` occurs in all of them, `GEO1` in 1,006, `P2G0` in 925, `SKN0` in
19, `SHA0` in 11, and `GEO0` in one (`MDL0` files carry their geometry without a tag, see below).
These counts are of files containing the four bytes anywhere, a weak check; the field layouts below
have **not** been walked against the data. Default for the layout tables: DERIVED (verify: write a
reader that walks every shipped file to its end with these tables).

COMMUNITY: the chunk names, including ones this game's files do not use (`MDL3`, `GEO2`, `SKN1`,
`SKN2`, `SKNG`, `GCG0`, `ANC0`, `COI0`) and the reading of `P2G0` as PlayStation 2 geometry, are
listed by Irup's tools (github.com/Irup/ATDBlenderTool, "LR2 rare fields") and the DromeEd editor.
The same sources describe the scene rules: a hierarchy root, detail-level groups below it, then
render-group meshes with one material each; two-sided surfaces are stored as duplicate faces with
reversed winding.

A version-*n* file has every field marked "≥ MDL*k*" for *k* ≤ *n*.

### Header

| field | present | size | meaning |
|---|---|---|---|
| magic | always | 4 | `MDL0`, `MDL1` or `MDL2` |
| unknown | ≥ MDL1 | 4 | unused |
| centre | always | 12 | float[3]: bounding-sphere centre |
| radius | always | 4 | float: bounding-sphere radius |
| unknown | ≥ MDL1 | 4 | int32 |
| bounds flag | ≥ MDL1 | 4 | int32; non-zero: a box follows |
| box | ≥ MDL1 and flag set | 40 | float[9] then a float yaw angle. Components 0-5 are two opposite corners; the 8 corners of that box are rotated by the yaw about the vertical axis and translated by components 6-8 |
| unknown | ≥ MDL1 | 0x40 | unused |
| bitmap count | always | 4 | int32 *nb* |
| bitmaps | always | *nb* × 0x108 | each: char name[0x100], int32 texture type, int32 index of the bitmap whose texture it shares (its own index if none) |
| material count | always | 4 | int32 *nm* |
| materials | always | *nm* × 0x58 (MDL2) or *nm* × 0x1C (older) | MDL2: a Direct3D 8 material (diffuse, ambient, specular, emissive colours and power) plus opacity, blend mode and name fields; older: a short parameter block |

### Geometry

- **MDL0**: the geometry follows directly, in the `GEO0` layout, without a tag.
- **MDL1 and later**: chunks of {4-byte tag, uint32 size} follow. A `P2G0` chunk may come before the
  geometry; the PC game skips it. The geometry tag is `GEO0` or `GEO1`.

| element | layout |
|---|---|
| group count | int32 |
| per group (GEO1) | a 0x14-byte group header: +0x08 mesh count; +0x0C non-zero means mesh count × float[3] offsets follow |
| per group (GEO0) | int32 mesh count |
| per mesh | 0x3C-byte mesh header: +0x00 primitive count, +0x04 material index, +0x14 layer mask, +0x18 count, +0x1C four × {int32 layer id, int16 texture index, uint8, uint8} |
| vertex block | 0x28-byte header (+0x10 stride, +0x18 uint16 vertex-format flags, +0x1A uint16 vertex count), then count × stride bytes |
| index block | MDL1 and later: {int32 unknown, int32 primitive type, int32 count}. MDL0: int32 type, the count following from the primitive count. Indices are uint16. Primitive types: 0 triangle list, 1 and 2 strips, 3 line list, 4 line strip, 5 points |

COMMUNITY (Irup, DromeEd field names): per-group "texblend" coordinates and effect masks and a
"detail level type" in which the value 2 marks a level-of-detail group. How these map onto the
fields above is [UNKNOWN].

### Trailing chunks

After the geometry come chunks {tag, uint32 size, data} until a zero tag or the end of the file.
Unknown tags are skipped.

| tag | contents |
|---|---|
| `SHA0` | shadow volume: int32 face count, faces × 12 bytes; int32 edge count, edges × 0x24 bytes |
| `SKN0` | skinning: int32 skinned-vertex count, then a sized block of 0x30-byte records (two influences of {float[3], int16 weight in 1/256, int16 bone}, an output float[3], a count); then int32 mesh count, each {int32 count, int32 size, int16 lookup[size / 2]} |
| `COLD` | serialised collision tree: the first dword is 0x82; a 0x50-byte header followed by sections of pointer fix-ups. If it cannot be used the game logs that collision data should be regenerated. The tree layout beyond the header is [UNKNOWN] |

## Skeletons (`.BSB`)

Checked on a retail copy [OBSERVED]: in all 20 `.BSB` files the bone table starts at 0x30, the
animation names follow it directly, and the file size is exactly 0x30 + 0x20 × bones + 0x20 ×
animations; bone *k*'s index field is *k*, bone 0 has parent −1, and every other bone's parent
index is lower than its own.

| offset | size | type | meaning | known |
|---|---|---|---|---|
| 0x00 | 0x10 | - | unknown | U |
| 0x10 | 4 | int32 | bone count | O |
| 0x14 | 4 | int32 | file offset of the bone table (0x30 in all files) | O |
| 0x18 | 4 | int32 | animation count | O |
| 0x1C | 4 | int32 | file offset of the animation names, 0x20 bytes each | O |
| 0x20 | 4 | int32 | the bone moved by root motion; −1 (none) in most files | O (values); meaning D |
| 0x24 | 0x0C | - | unknown | U |

Bone record, 0x20 bytes:

| offset | size | type | meaning | known |
|---|---|---|---|---|
| 0x00 | 2 | int16 | bone index | O |
| 0x02 | 2 | int16 | parent bone (−1 = root) | O |
| 0x04 | 0x10 | float[4] | rotation quaternion | D |
| 0x14 | 0x0C | float[3] | offset from the parent | D |

## Animations (`.BSA`)

Each named animation of a skeleton is the file `<skeleton directory>\<name>.bsa`. [DERIVED]

Checked on a retail copy [OBSERVED]: all 150 `.BSA` files have exactly the size
0x20 + frames × (tracks × 16 + 0x18).

| offset | size | type | meaning | known |
|---|---|---|---|---|
| 0x00 | 0x10 | - | unknown | U |
| 0x10 | 2 | int16 | frame count | O |
| 0x12 | 2 | int16 | flags; bit 0: use the per-frame velocity (root motion) instead of the position | D |
| 0x14 | 4 | float | frame rate | D |
| 0x18 | 4 | int32 | track (bone) count | O |
| 0x1C | 4 | float | unknown | U |
| 0x20 | - | frames | per frame: float[3] position, float[3] velocity, then one float[4] quaternion per track | O (size); D (meaning) |

## Car-builder brick grids (`.BCD`)

For each buildable brick model, a file with the model's name and the extension `.BCD`.

Checked on a retail copy [OBSERVED]: all 395 `.BCD` files have exactly the size 12 + x × y × z, with
x, y, z the three bytes at offset 8.

| offset | size | meaning | known |
|---|---|---|---|
| 0x00 | 4 | int32, unknown | U |
| 0x04 | 3 + 1 | origin (three bytes) and a pad byte | D |
| 0x08 | 3 + 1 | grid size x, y, z (three bytes) and a pad byte | O |
| 0x0C | x × y × z | one byte per cell: occupancy used when bricks are snapped together | O (size); meaning D |

## Open questions

- Most unknown fields above, the purpose of the `MDL1` header fields, and the per-mesh byte pair.
  [UNKNOWN]
- Skin names (`.skn`) are stored in character descriptions, but no reader is known. [UNKNOWN]
- The `COLD` tree layout beyond its header. [UNKNOWN]
