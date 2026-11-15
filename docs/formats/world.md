# World files (`.WRL`)

A world file describes every object of a level: terrain pieces, scenery, pickups, cameras, AI track
data, the layer manager and so on. It is a flat list of records. Each record names a class and
carries a description blob, and the engine's object factory turns the description into a live
object. The loader is `cGmWorld` (constructor 0x49ae10, load 0x49ae80). A second, streaming reader
for the same record format exists in its base class (0x4e63b0).

Path: `Game Data\Saved Worlds\<name>.wrl`, built by the game manager (0x408910). The `/levelname`
command-line switch overrides the name. All values are little-endian.

## Header

| offset | size | value | notes |
|---|---|---|---|
| 0x00 | 4 | `'RC2W'` (0x57324352) | observed in the shipped files; **not checked** by the loader |
| 0x04 | 4 | 0x0b | observed; read and ignored [inferred: format version] |

Records start at offset 8 and continue to the end of the file.

## Record

| offset | size | type | meaning |
|---|---|---|---|
| 0x00 | 4 | char[4] | `'OBMG'` (0x474d424f) in the shipped files; not read by the loader |
| 0x04 | 0x18 | `sName24` | **class name**: the key used to find the object factory, e.g. `cGeneralStatic` |
| 0x1C | 4 | int32 | unknown; not read by either loader [inferred: description version] |
| 0x20 | 4 | int32 | `descSize`: size of the description that follows |
| 0x24 | `descSize` | bytes | the object description |

`sName24` is a 24-byte, NUL-padded character buffer. Names are compared over all 24 bytes, so
trailing bytes must be zero.

## Description head (`sObjectDesc`)

Every description starts with this head. Each class's own fields follow from 0x5C onwards, and their
layout is defined by that class's factory.

| offset | size | type | meaning |
|---|---|---|---|
| 0x00 | 4 | uint32 | flags (below) |
| 0x04 | 0x18 | `sName24` | object name (instance name) |
| 0x1C | 0x18 | `sName24` | parent object's name; resolved by name at initialisation |
| 0x34 | 0x0C | float[3] | position x, y, z |
| 0x40 | 0x10 | float[4] | rotation quaternion x, y, z, w |
| 0x50 | 0x0C | float[3] | unknown |
| 0x5C | - | - | class-specific fields |

### Flags

| bits | meaning | evidence |
|---|---|---|
| 5-12 | layer index (0-255) | `(flags >> 5) & 0xff` in the layer code |
| layer 0xFF | never created by a layer push (for example the layer manager itself) | code |
| layer 0xFD | created only by the frame pushed with the "static" argument | code [purpose inferred: ambient/global objects] |
| 0x0C000000 | detail object: dropped at load when the renderer's detail level is ≤ 1 | code |
| 0x01000000 | set by the loader on records it drops | code (runtime only) |
| 0x00800000 | object already initialised | code (runtime only) |
| bit 0 | forced on by the object constructor | code (runtime only) |

## Loading

1. Read the whole file.
2. Pass 1 marks records to drop:
   - every record of class `cAIQuad`, which the loader discards [inferred: superseded AI data];
   - every detail object when the detail level is low.
3. Pass 2 copies the kept records back to back into a record buffer of at most 0xC80 records.
   Objects later keep pointers into this buffer: the description is not copied again.
4. The record whose **object name** is `ceLayerManager` is created immediately and initialised.
5. **Layer pushes** (0x49b190) then create, in file order, every record whose layer bit is set in the
   requested layer mask. A level is assembled from a static layer plus, for example, one track's
   layers. Up to 10 frames can be pushed; frames are popped newest first.

**Creation by class name.** The factory list is sorted case-insensitively and searched by binary
search (0x4bd150). The factory's `create(descSize, desc)` method is then called (0x4bd1b0). An unknown
class name is fatal ("Unknown object class name '%s'"). A factory may return the value 1 instead of
an object pointer, meaning "nothing to keep".

The streaming reader (0x4e63b0) reads one record at a time into a static 0x20000-byte buffer, which
caps a description at 128 KiB in that path.

## Layers

Layers are not a separate file. They live in the description of the layer manager record
(`sLayerManagerDesc`):

| offset in description | size | type | meaning |
|---|---|---|---|
| 0x2F8 | 10 × 0x20 | 10 × bitset[256] | layer masks; layer *b* is bit *b* % 32 of dword *b* / 32 |
| 0x438 | 10 × 0x18 | 10 × `sName24` | the masks' names |

A layer set is looked up by exact (case-sensitive) name comparison. An unknown name gives an empty
mask. In the shipped worlds the names describe game situations, such as a static set, per-track
sets, and sets for the hub area and the battle mode.

## Open questions

- The record's field at 0x1C and the placement's three unknown floats.
- Whether anything other than the shipped data guarantees the `RC2W` / `OBMG` tags; no code checks
  them.
- The per-class description layouts. They are defined by about 80 factory classes and are documented
  only in the source headers so far.
