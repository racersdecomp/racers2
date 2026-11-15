// Stubs and placeholder globals the game cluster needs for code outside it (cluster ci-game).
// Remove an entry when the real function or global is merged.

#include "stubs.h"

// ---------------------------------------------------------------------------
// Unit 0x4c1d80 (skeleton.cpp) support
// ---------------------------------------------------------------------------
#include "skeleton.h"

// STUB: LEGORACERS2 0x43f8d0
cUnk0x5308d0::cUnk0x5308d0(cTypeId p_type, sGeneralMobileDesc* p_desc)
	: cGeneralMobile(p_type, p_desc), m_unk0x180(0), m_unk0x184(1), m_unk0x188(0)
{
}

// GLOBAL: LEGORACERS2 0x530c58
float g_unk0x530c58 = 0.0055555557f;

// STUB: LEGORACERS2 0x4e8090
void cUnk0x284::FUN_004e8090()
{
}

// STUB: LEGORACERS2 0x4e82b0
void cUnk0x284::FUN_004e82b0()
{
}

// STUB: LEGORACERS2 0x4f5d60
cUnk0x4f5d60* cUnk0x4f5d60::FUN_004f5d60()
{
	return 0;
}

void cUnk0x4f5d60::VTable0x00()
{
}

int cUnk0x4f5d60::VTable0x04(cUnk0x284* p_object)
{
	return 0;
}

void cUnk0x1e4::VTable0x04() {}
void cUnk0x1e4::VTable0x08() {}
void cUnk0x1e4::VTable0x0c() {}
void cUnk0x1e4::VTable0x10() {}
void cUnk0x1e4::VTable0x14() {}
void cUnk0x1e4::VTable0x18() {}
void cUnk0x1e4::VTable0x1c() {}

// Unit 0x4c77b0 (car.cpp) support
#include "car.h"

// GLOBAL: LEGORACERS2 0x530928
float g_unk0x530928 = 12.0f;

// ---------------------------------------------------------------------------
// Weapon units (g17: stealth.cpp, slizerdisk.cpp) support
// ---------------------------------------------------------------------------
#include "engineconsts.h"
#include "slizerdisk.h"
#include "stealth.h"

// STUB: LEGORACERS2 0x473f80
void cUnk0x4731f0::FUN_00473f80(sVec3* p_pos, float p_scale)
{
}

// Shared engine float constants (0x52f2d0 ...): deliberately NOT annotated (annotating them
// regresses other units, see worktree_brief.md).
const float g_unk0x52f2d0 = 1.0f;
const float g_unk0x52f2d4 = -1.0f;
const float g_unk0x52f2f0 = 0.0f;
const float g_unk0x52f3e4 = 10.0f;
const float g_unk0x52f3f8 = 0.8f;
const float g_unk0x52f408 = 0.5f;
const float g_unk0x52f440 = 3.0f;
const float g_unk0x52f49c = 0.25f;
const float g_unk0x52f7a4 = -0.25f;
const float g_unk0x52f89c = 255.0f;
const float g_unk0x52fb14 = -0.5f;
const float g_unk0x53156c = 30.0f;

// STUB: LEGORACERS2 0x490130
cStealthVictim* cUnk0x5544a4::FUN_00490130(int p_a)
{
	return 0;
}



sSlizerVecPair::sSlizerVecPair()
{
}

// STUB: LEGORACERS2 0x44a4f0
cWeaponOwner::sUnk0x44a4f0* cWeaponOwner::FUN_0044a4f0(int p_a)
{
	return 0;
}

// ---------------------------------------------------------------------------
// g24 support: camerarig.cpp, icecrystal.cpp
// ---------------------------------------------------------------------------
#include "camerarig.h"
#include "icecrystal.h"
// cUnk0x4d62b0 is the engine cluster's cSplineSkeleton (splineskeleton.h): drop these 3 stubs there.
// STUB: LEGORACERS2 0x44e190
void cUnk0x554494::FUN_0044e190(int p_a, int p_b, int p_c) {}

// STUB: LEGORACERS2 0x44f650
void sCamSub::FUN_0044f650(int p_a) {}

// STUB: LEGORACERS2 0x447a00
void cCamPlayer::FUN_00447a00() {}

// STUB: LEGORACERS2 0x47b590
cUnk0x47b590* __stdcall FUN_0047b590(int p_id)
{
	return 0;
}

// STUB: LEGORACERS2 0x47b610
sCamOwner* cUnk0x47b590::FUN_0047b610()
{
	return 0;
}

// STUB: LEGORACERS2 0x47b670
void cUnk0x47b590::FUN_0047b670() {}

// STUB: LEGORACERS2 0x4c26e0
void sCamOwner::FUN_004c26e0(int p_a) {}

// STUB: LEGORACERS2 0x4d64d0
void cUnk0x4d62b0::FUN_004d64d0(int p_a, sCamOwner* p_owner) {}

// STUB: LEGORACERS2 0x4d6530
void cUnk0x4d62b0::FUN_004d6530() {}

// STUB: LEGORACERS2 0x4d65a0
void cUnk0x4d62b0::FUN_004d65a0() {}

// GLOBAL: LEGORACERS2 0x572b58
float g_unk0x572b58;

// 0x488b00 is cOilSlick::VTable0x58 (oilslick.cpp).
void cIceCrystal::VTable0x58(int p_a) {}



// STUB: LEGORACERS2 0x486700
void cIceCrystal::FUN_00486700() {}

sIceVecPair::sIceVecPair() {}

// STUB: LEGORACERS2 0x43e9b0
sVec3* cWeaponOwner::FUN_0043e9b0()
{
	return 0;
}

// STUB: LEGORACERS2 0x43e9c0
sVec3* cWeaponOwner::FUN_0043e9c0()
{
	return 0;
}

// ---------------------------------------------------------------------------
// g6 support: event.cpp, scripttrigger.cpp, unk5331f0.cpp, pickup.cpp
// (0x47d0b0-0x480270 cEventList / cCutscene: g13's range, replaced there)
// ---------------------------------------------------------------------------
#include "event.h"
#include "scripttrigger.h"

// GLOBAL: LEGORACERS2 0x5435c4
void* g_unk0x5435c4;

// GLOBAL: LEGORACERS2 0x55448c
cUnk0x55448c* g_unk0x55448c;

// STUB: LEGORACERS2 0x47fe40
void cEventList::FUN_0047fe40(int p_a) {}

// STUB: LEGORACERS2 0x4801a0
cEventObject* cEventList::FUN_004801a0(int p_index)
{
	return 0;
}

// STUB: LEGORACERS2 0x47d0b0
float cEventList::FUN_0047d0b0(float p_a, int p_b)
{
	return 0;
}

// STUB: LEGORACERS2 0x480060
void cEventList::FUN_00480060() {}

// STUB: LEGORACERS2 0x4800f0
void cEventList::FUN_004800f0() {}

// STUB: LEGORACERS2 0x480140
void cEventList::FUN_00480140(int p_a, int p_b, int p_c, int p_d, float p_e) {}

// STUB: LEGORACERS2 0x480210
void cEventList::FUN_00480210(float p_a, float p_b) {}

// STUB: LEGORACERS2 0x480270
void cEventList::FUN_00480270(float p_a, float p_b, float p_c) {}

// STUB: LEGORACERS2 0x439060
float cUnk0x55448c::FUN_00439060()
{
	return 0;
}

// STUB: LEGORACERS2 0x470630
void cUnk0x532d28::FUN_00470630(sVec3* p_pos) {}

// STUB: LEGORACERS2 0x46ff90
void cUnk0x684::FUN_0046ff90(float p_a, float p_b, int p_c) {}

// STUB: LEGORACERS2 0x45fe80
int FUN_0045fe80(int p_a)
{
	return 0;
}

// STUB: LEGORACERS2 0x4801c0
int cCutscene::FUN_004801c0() { return 0; }

// STUB: LEGORACERS2 0x4801e0
cObject* cCutscene::FUN_004801e0() { return 0; }

// STUB: LEGORACERS2 0x480200
int cCutscene::FUN_00480200() { return 0; }

// STUB: LEGORACERS2 0x47fa00
void cCutscene::FUN_0047fa00(void* p_target, int p_a) {}

// STUB: LEGORACERS2 0x47f820
cCutscene* FUN_0047f820(const char* p_name) { return 0; }

// STUB: LEGORACERS2 0x47f910
void FUN_0047f910(const char* p_name) {}

// STUB: LEGORACERS2 0x4119b0
int cUnk0x554484::FUN_004119b0(int p_a) { return 0; }

// GLOBAL: LEGORACERS2 0x554470
sUnk0x554470* g_unk0x554470;

// GLOBAL: LEGORACERS2 0x572f94
int g_unk0x572f94;

// GLOBAL: LEGORACERS2 0x5544a0
sUnk0x5544a0* g_unk0x5544a0;

// 0x4ba130 (folded with cCamera::VTable0x58: return 0.0f).
float cPickup::VTable0x54()
{
	return 0.0f;
}

// STUB: LEGORACERS2 0x490170
void cUnk0x5544a4::FUN_00490170(cObject* p_pickup, int p_a)
{
}

// STUB: LEGORACERS2 0x4901b0
void cUnk0x5544a4::FUN_004901b0(cObject* p_pickup, int p_a)
{
}

// STUB: LEGORACERS2 0x490210
void cUnk0x5544a4::FUN_00490210(cObject* p_pickup, int p_a)
{
}

// STUB: LEGORACERS2 0x490250
void cUnk0x5544a4::FUN_00490250(cObject* p_pickup, int p_a)
{
}

// ---------------------------------------------------------------------------
// g14 support: bonus games (bonuspeople/mars/xalax), oil slick
// ---------------------------------------------------------------------------
#include "bonusgame.h"
#include "bonusmars.h"
#include "bonuspeople.h"
#include "oilslick.h"

// Slot 0x60 of cBonusMars is cBonusXalax::VTable0x60 (0x4983b0) in the original.
void cBonusMars::VTable0x60()
{
}


// STUB: LEGORACERS2 0x4981d0
void cBonusPeople::FUN_004981d0(sVec2* p_out, sVec3* p_pos)
{
}

// STUB: LEGORACERS2 0x452a40
void cBonusPerson::FUN_00452a40(sQuat* p_rot)
{
}

// STUB: LEGORACERS2 0x45ffb0
void cUnk0x554490::FUN_0045ffb0(int p_a, int p_b, float p_c, int p_d)
{
}

// STUB: LEGORACERS2 0x4496a0
void cUnk0xe0::FUN_004496a0(int p_a)
{
}

// STUB: LEGORACERS2 0x44a550
void cUnk0xe0::FUN_0044a550(int p_a)
{
}

// STUB: LEGORACERS2 0x4c4200
void FUN_004c4200(sVec3* p_from, sVec3* p_to, sVec3* p_normal)
{
}

int cOilOwner::VTable0x50()
{
	return 0;
}

sVec3* cOilOwner::VTable0x54()
{
	return 0;
}
