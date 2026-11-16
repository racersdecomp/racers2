# World files (`.WRL`)

A world file describes every object of a level: terrain pieces, scenery, pickups, cameras, AI
track data, the layer manager and so on. It is a flat list of records. Each record names a class
and carries a description blob; the game turns each record into a live object of that class (see
[../behaviour/simulation.md](../behaviour/simulation.md)).

Path: `Game Data\Saved Worlds\<name>.wrl`. The `/levelname` switch overrides `<name>`
([../interfaces.md](../interfaces.md)). [OBSERVED: the retail archive holds five world files at
this path.] All values are little-endian.

Checked on a retail copy [OBSERVED]: in all five shipped worlds the header is as below, every record
has the `OBMG` tag, and walking the records by their size field ends exactly at the end of the
file. The worlds hold about 2,000 to 3,300 records each, of 43 to 49 distinct classes.

## Header

| offset | size | value | known |
|---|---|---|---|
| 0x00 | 4 | `RC2W` | O. Whether the game checks it: D (it does not; verify: change it and load the level) |
| 0x04 | 4 | 0x0B in every shipped world | O. Meaning U (perhaps a format version) |

Verify for the DERIVED statements of this page unless noted: change the record in question in a
world file, run in loose-files mode ([../interfaces.md](../interfaces.md#the-data-source-setting)),
and compare state or draw-call traces.

Records start at offset 8 and continue to the end of the file. [OBSERVED]

## Record

| offset | size | type | meaning | known |
|---|---|---|---|---|
| 0x00 | 4 | char[4] | `OBMG` | O; not checked by the game: D |
| 0x04 | 0x18 | name24 | **class name**, e.g. `cGeneralStatic` | O (layout); its use as the class key: O (the names are those of the objects that appear) |
| 0x1C | 4 | int32 | unknown | U (perhaps a description version) |
| 0x20 | 4 | int32 | *descSize*: size of the description that follows | O |
| 0x24 | *descSize* | bytes | the object description | O |

A **name24** is a 24-byte character buffer, NUL-terminated and zero-padded. The game compares
names over all 24 bytes, so the bytes after the terminator must be zero. [DERIVED; verify: put a
non-zero byte after a class name's terminator and see that the record's class is not found.]

## Description head

Every description starts with this head. Each class's own fields follow from 0x5C onwards.

| offset | size | type | meaning | known |
|---|---|---|---|---|
| 0x00 | 4 | uint32 | flags (below) | D |
| 0x04 | 0x18 | name24 | object instance name | O |
| 0x1C | 0x18 | name24 | parent object's instance name (empty: no parent) | O (layout); meaning D |
| 0x34 | 0x0C | float[3] | position x, y, z | D; verify by comparing with the object's position in a state trace |
| 0x40 | 0x10 | float[4] | rotation quaternion x, y, z, w | D; verify as above |
| 0x50 | 0x0C | float[3] | unknown | U |
| 0x5C | - | - | class-specific fields | D |

The class-specific layouts (61 classes are used by the shipped worlds) are not yet specified. [UNKNOWN]

### Flags

| bits | meaning | known |
|---|---|---|
| 5-12 | layer index 0-255: the record belongs to that layer (see "Layers") | D; verify: the objects that appear when a layer set is active are exactly those whose index is in its mask |
| layer 0xFF | never created by a layer change (the layer manager itself has it) | D |
| layer 0xFD | created only with the level's static layer set | D |
| 0x0C000000 | detail object: not created when the detail setting is 1 or lower (the setting's scale is UNKNOWN) | D; verify: compare draw-call traces at different detail settings |
| other bits | should be zero in files and ignored when read | D |

## Loading

The behaviour a reader must reproduce:

1. Records of class `cAIQuad` are discarded and never become objects. [DERIVED; verify: no object
   of that class appears in a recorded object list.]
2. Detail objects (flag above) are discarded when the detail setting is low. [DERIVED]
3. At most 0xC80 (3,200) records are kept per world. [DERIVED: a limit of the original; the
   shipped worlds stay below it.]
4. The record whose instance name is `ceLayerManager` is created first. [DERIVED]
5. A level is then assembled by **layer changes**: each one creates, in file order, every record
   whose layer index is set in the requested mask. A level is typically a static set plus, for
   example, one track's sets. Up to 10 layer changes can be stacked; they are undone newest first.
   [DERIVED; verify: object creation order in a state trace.]
6. An object's parent is found by instance name when the object is initialised. [DERIVED]
7. Class names are matched case-insensitively. A class name that the game does not know stops the
   load with a fatal error message. [DERIVED; verify: edit a class name in a rebuilt archive.]
8. A description may be at most 0x20000 bytes (128 KiB). [DERIVED: a limit of one of the
   original's loading paths.]

## Layers

Layers are not a separate file. Their masks and names live in the class-specific part of the
layer manager's description:

| offset in the description | size | type | meaning | known |
|---|---|---|---|---|
| 0x2F8 | 10 × 0x20 | 10 × bitset[256] | layer masks; layer *b* is bit *b* mod 32 of dword *b* div 32 | D |
| 0x438 | 10 × 0x18 | 10 × name24 | the masks' names | O: in all five shipped worlds the ten names at this offset are printable text |

A layer set is looked up by exact, case-sensitive name. An unknown name gives an empty mask.
[DERIVED] In the shipped worlds the names describe game situations: a static set, per-track sets,
sets for the hub area and for the battle mode. [OBSERVED]

## Open questions

- The record's field at 0x1C and the three unknown floats of the head. [UNKNOWN]
- The per-class description layouts. [UNKNOWN]
