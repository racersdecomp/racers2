// Stubs for functions and globals used by the g13 units (0x46a240, 0x46f720, 0x4700f0, 0x47ee30)
// that are not decompiled yet.

#include "boulderspitter.h"
#include "smokeparticles.h"
#include "cutscene.h"
#include "carbrickdisplay.h"

// GLOBAL: LEGORACERS2 0x55449c
sUnk0x55449cG13* g_unk0x55449c;

// GLOBAL: LEGORACERS2 0x52f2f0
extern const float g_unk0x52f2f0 = 0.0f;

// GLOBAL: LEGORACERS2 0x52f440
extern const float g_unk0x52f440 = 3.0f;

// GLOBAL: LEGORACERS2 0x579114
float g_unk0x579114;

// GLOBAL: LEGORACERS2 0x579168
cModelCache g_modelCache;

// STUB: LEGORACERS2 0x4a7d40
cModel* cModel::FUN_004a7d40(const char* p_name, int p_collision, int p_unique, int p_unk)
{
	return 0;
}

// STUB: LEGORACERS2 0x4a7a70
int cModelCache::FUN_004a7a70(cModel* p_model)
{
	return 0;
}

// STUB: LEGORACERS2 0x474170
void cUnk0x474170::FUN_00474170(sVec3* p_pos, int p_a, int p_b, cModel* p_model) {}

// STUB: LEGORACERS2 0x4c0b70
int cUnk0x549dfcSmokeView::FUN_004c0b70(const char* p_name, int p_a, int p_b, int p_c, int p_d)
{
	return 0;
}

// STUB: LEGORACERS2 0x4c0ee0
void cUnk0x549dfcSmokeView::FUN_004c0ee0(int p_texture, int p_free) {}

// STUB: LEGORACERS2 0x47b400
sVec3* cUnk0x55449cCamera::FUN_0047b400(float p_scale)
{
	return 0;
}

// STUB: LEGORACERS2 0x43bcb0
float cRandomFloat::FUN_0043bcb0()
{
	return 0.0f;
}

// ---- cutscene.cpp (unit 0x47ee30) ----

// GLOBAL: LEGORACERS2 0x554470
cUnk0x554470* g_unk0x554470;

// GLOBAL: LEGORACERS2 0x554480
cUnk0x554480* g_unk0x554480;

// GLOBAL: LEGORACERS2 0x554490
cUnk0x554490* g_unk0x554490;

// GLOBAL: LEGORACERS2 0x5544a0
sUnk0x5544a0* g_unk0x5544a0;

// GLOBAL: LEGORACERS2 0x5544a8
cUnk0x5544a8* g_unk0x5544a8;

// GLOBAL: LEGORACERS2 0x53e3c0
sUnk0x53e3c0Player* g_unk0x53e3c0;

// GLOBAL: LEGORACERS2 0x572f94
int g_unk0x572f94;

// STUB: LEGORACERS2 0x45ba20
cUnk0x56f988* FUN_0045ba20() { return 0; }

// STUB: LEGORACERS2 0x45bc10
void cUnk0x56f988::FUN_0045bc10(int p_player, int p_value) {}

// STUB: LEGORACERS2 0x45bca0
void cUnk0x56f988::FUN_0045bca0(int p_player, float p_value) {}

// STUB: LEGORACERS2 0x45c210
int cUnk0x56f988::FUN_0045c210(int p_value) { return 0; }

// STUB: LEGORACERS2 0x47e360
cUnk0x572d08* FUN_0047e360() { return 0; }

// STUB: LEGORACERS2 0x47e770
void cUnk0x572d08::FUN_0047e770(int p_enable) {}

// STUB: LEGORACERS2 0x47e7c0
void cUnk0x572d08::FUN_0047e7c0(float p_a) {}

// STUB: LEGORACERS2 0x427e90
int cUnk0x554470::FUN_00427e90() { return 0; }

// STUB: LEGORACERS2 0x427ea0
int cUnk0x554470::FUN_00427ea0() { return 0; }

// STUB: LEGORACERS2 0x427d90
void cUnk0x554470::FUN_00427d90(int p_a) {}

// STUB: LEGORACERS2 0x427e40
void cUnk0x554470::FUN_00427e40(float* p_a, int p_b, int p_c, int p_d, int p_e, int p_f) {}

// STUB: LEGORACERS2 0x42b330
unsigned int cUnk0x42b330::FUN_0042b330() { return 0; }

// STUB: LEGORACERS2 0x45fad0
void cUnk0x554490::FUN_0045fad0(float p_a) {}

// STUB: LEGORACERS2 0x478dd0
void cUnk0x5544a0Inner::FUN_00478dd0(int p_a, int p_b) {}

// STUB: LEGORACERS2 0x4330c0
void cUnk0x554480::FUN_004330c0(cCutsceneTarget* p_target, int p_a) {}

// STUB: LEGORACERS2 0x41de70
void cUnk0x5544a8::FUN_0041de70(int p_a) {}

// STUB: LEGORACERS2 0x47c1f0
void cUnk0x47c060::FUN_0047c1f0() {}

// STUB: LEGORACERS2 0x47c280
void cUnk0x47c060::FUN_0047c280() {}

// STUB: LEGORACERS2 0x47c370
void cUnk0x47c060::FUN_0047c370() {}

// STUB: LEGORACERS2 0x47c3d0
void cUnk0x47c060::FUN_0047c3d0(float p_time) {}

// STUB: LEGORACERS2 0x47c260
void cUnk0x47c060::FUN_0047c260(cObject* p_object) {}

// STUB: LEGORACERS2 0x47c090
void cUnk0x47c060::FUN_0047c090() {}

// STUB: LEGORACERS2 0x4c55f0
void cUnk0x4c55f0::FUN_004c55f0(const char* p_state, int p_a) {}

// STUB: LEGORACERS2 0x4d7270
void cUnk0x4d6b00::FUN_004d7270(int p_a, int p_b, int p_c, float p_d) {}

// STUB: LEGORACERS2 0x4d7300
void cUnk0x4d6b00::FUN_004d7300() {}

// STUB: LEGORACERS2 0x4d7260
void cUnk0x4d6b00::FUN_004d7260(float p_a) {}

// STUB: LEGORACERS2 0x4496a0
void cCutsceneTarget::FUN_004496a0(int p_a) {}

// STUB: LEGORACERS2 0x447990
void cCutsceneTarget::FUN_00447990() {}

// STUB: LEGORACERS2 0x447a00
void cCutsceneTarget::FUN_00447a00() {}

// STUB: LEGORACERS2 0x44a4c0
void cCutsceneTarget::FUN_0044a4c0() {}

// STUB: LEGORACERS2 0x44a4e0
void cCutsceneTarget::FUN_0044a4e0() {}

// STUB: LEGORACERS2 0x44a550
void cCutsceneTarget::FUN_0044a550(int p_a) {}

// GLOBAL: LEGORACERS2 0x55447c
cUnk0x55447c* g_unk0x55447c;

// GLOBAL: LEGORACERS2 0x572b58
float g_unk0x572b58;

// GLOBAL: LEGORACERS2 0x52f2d0
extern const float g_unk0x52f2d0 = 1.0f;

// STUB: LEGORACERS2 0x43b000
void cUnk0x55447c::FUN_0043b000(int p_a) {}

// STUB: LEGORACERS2 0x460070
void cUnk0x554490::FUN_00460070() {}

// ---- carbrickdisplay.cpp (unit 0x46a240) ----

// STUB: LEGORACERS2 0x4042a0
void FUN_004042a0(cObject* p_object) {}

// STUB: LEGORACERS2 0x403d50
void cCarBrick::FUN_00403d50() {}
