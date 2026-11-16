# Models, skeletons and animations

## `.MD2` models (the engine's own `MDLn` format)

Model files use the extension `.MD2`, but they are **not** Quake II MD2. There is no `IDP2` check.
The file starts with an `MDLn` magic, and the loader (0x4a7d40, body 0x4a8140) reads the following.
All values are little-endian. These functions are written but not byte-exact, so the layout is
reliable only as far as the field reads go. The listed purposes are inferred from use where marked.

The magic is `'MDL0'`, `'MDL1'` or `'MDL2'` (0x304c444d, 0x314c444d, 0x324c444d). The loader
only compares it with `<` and `>=`, so several fields exist only from a given version on.

### Header

| field | present | size | meaning |
|---|---|---|---|
| magic | always | 4 | `MDL0` / `MDL1` / `MDL2` |
| unknown | ≥ MDL1 | 4 | skipped |
| centre | always | 12 | float[3] [inferred: bounding-sphere centre] |
| radius | always | 4 | float |
| unknown | ≥ MDL1 | 4 | int32, kept in the model |
| bounds flag | ≥ MDL1 | 4 | int32; if non-zero, a box follows |
| box | ≥ MDL1, flag set | 40 | float[9] then a float yaw angle. The loader builds 8 corners from components 0-5 (two opposite corners), rotates them by the yaw and adds components 6-8 as a translation |
| unknown | ≥ MDL1 | 0x40 | skipped |
| bitmap count | always | 4 | int32 *nb* |
| bitmaps | always | *nb* × 0x108 | each: char name[0x100], int32 texture type, int32 index of the bitmap whose texture it shares (its own index if none) |
| material count | always | 4 | int32 *nm* |
| materials | always | *nm* × 0x58 (MDL2) or *nm* × 0x1C (older) | MDL2: a Direct3D 8 material plus opacity, blend mode and name fields; older: a short parameter block |

### Geometry

- **MDL0** goes straight into `GEO0` geometry without a tag.
- **MDL1 and later** read a chunk tag and size first. A `'P2G0'` chunk may come before the geometry.
  The PC renderer declines it and skips it [inferred: geometry for another platform].
- The geometry tag is `'GEO0'` or `'GEO1'`.

| element | layout |
|---|---|
| group count | int32 |
| per group (GEO1) | a 0x14-byte group header: +0x08 mesh count; +0x0C non-zero means mesh count × float[3] offsets follow |
| per group (GEO0) | int32 mesh count |
| per mesh | 0x3C-byte mesh header: +0x00 primitive count, +0x04 material index, +0x14 layer mask, +0x18 count, +0x1C four × {int32 layer id, int16 texture index, uint8, uint8} |
| vertex block | 0x28-byte header (+0x10 stride, +0x18 uint16 format flags, +0x1A uint16 vertex count), then count × stride bytes |
| index block | MDL1 and later: {int32 ?, int32 primitive type, int32 count}. MDL0: int32 type, with the count derived from the primitive count. Indices are uint16. Primitive types: 0 triangle list, 1 and 2 strips, 3 line list, 4 line strip, 5 points |

### Trailing chunks

After the geometry come chunks of `{tag, uint32 size, data}` until a zero tag or the end of the file.
Unknown tags are skipped.

| tag | contents |
|---|---|
| `'SHA0'` | shadow volume: int32 face count, faces × 12 bytes; int32 edge count, edges × 0x24 bytes |
| `'SKN0'` | skinning: int32 skinned-vertex count, then a sized block of 0x30-byte records (two {float[3], int16 weight/256, int16 bone} influences, output float[3], count); then int32 mesh count, each {int32 count, int32 size, int16 lookup[size/2]} |
| `'COLD'` | serialised collision tree: the first dword must be 0x82; a 0x50-byte header followed by pointer-fixup sections. If loading fails the game logs "Regenerate Collision" |

## Skeletons (`.BSB`)

Loaded by `cSkeleton` (0x4c1f50).

| offset | size | type | meaning |
|---|---|---|---|
| 0x00 | 0x10 | - | unknown |
| 0x10 | 4 | int32 | bone count |
| 0x14 | 4 | int32 | file offset of the bone table |
| 0x18 | 4 | int32 | animation count |
| 0x1C | 4 | int32 | file offset of the animation names (0x20 bytes each) |
| 0x20 | 4 | int32 | root (controlled) bone |

Bone record, 0x20 bytes:

| offset | size | type | meaning |
|---|---|---|---|
| 0x00 | 2 | int16 | bone index |
| 0x02 | 2 | int16 | parent bone (−1 = root) |
| 0x04 | 0x10 | float[4] | rotation quaternion |
| 0x14 | 0x0C | float[3] | offset from the parent |

## Animations (`.BSA`)

Each named animation is loaded from `<skeleton directory>\<name>.bsa` (0x4f6610).

| offset | size | type | meaning |
|---|---|---|---|
| 0x00 | 0x10 | - | unknown [inferred: magic or name] |
| 0x10 | 2 | int16 | frame count |
| 0x12 | 2 | int16 | flags; bit 0 = use the per-frame velocity (root motion) instead of the position |
| 0x14 | 4 | float | frame rate |
| 0x18 | 4 | int32 | track (bone) count |
| 0x1C | 4 | float | unknown |
| 0x20 | - | frames | per frame: float[3] position, float[3] velocity, then one float[4] quaternion per track (track count × 16 + 0x18 bytes) |

## Car-builder collision grids (`.BCD`)

For each buildable brick model, a file with the model's name and the extension `BCD` (0x4035d0):

- a 0x0C-byte header: int32 unknown, a 3-byte origin plus pad, a 3-byte size plus pad;
- then a `size.x × size.y × size.z` byte grid [inferred: occupancy for snapping bricks together].

## Open questions

- Most unknown fields above, the purpose of the `MDL1` header fields, and the per-mesh `uint8`
  pair.
- Skin names (`.skn`) are stored in character descriptions, but no reader was found.
- The `COLD` tree layout beyond its header.
