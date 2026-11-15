#ifndef ENGINECONSTS_H
#define ENGINECONSTS_H

// Float constants that live in the engine's shared .rdata pool (0x52f2d0 ...): the game units load
// them from there instead of folding them. Defined in stubs.cpp until their owner is decompiled.
extern const float g_unk0x52f2d0; // 1.0
extern const float g_unk0x52f2d4; // -1.0
extern const float g_unk0x52f2f0; // 0.0
extern const float g_unk0x52f3e4; // 10.0
extern const float g_unk0x52f3f8; // 0.8
extern const float g_unk0x52f408; // 0.5
extern const float g_unk0x52f440; // 3.0
extern const float g_unk0x52f7a4; // -0.25
extern const float g_unk0x52f89c; // 255.0
extern const float g_unk0x52fb14; // -0.5
extern const float g_unk0x53156c; // 30.0 (defined in legocar.cpp)
extern const float g_unk0x52fae0; // 0.05 (defined in controlconfig.cpp)
extern float g_unk0x5790d4;       // the frame time
// Shared pool constants used as literals (the original folds nothing, but naming them drops other
// units: see notes/integration_notes.md 4g). Kept as names so older branches still compile.
#define g_unk0x52f49c 0.25f
#define g_unk0x530c58 0.0055555557f

#endif // ENGINECONSTS_H
