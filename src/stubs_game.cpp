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

// STUB: LEGORACERS2 0x481470
int cWeapon::VTable0x18(float p_time)
{
	return 0;
}

// STUB: LEGORACERS2 0x481410
void cWeapon::FUN_004a2f10()
{
}

// STUB: LEGORACERS2 0x4813c0
cWeapon::cWeapon(sGeneralMobileDesc* p_desc) : cGeneralMobile(11, p_desc)
{
	m_unk0x184 = 0;
}

int cWeapon::VTable0x50()
{
	return 0;
}

float cWeapon::VTable0x54()
{
	return 0;
}

// STUB: LEGORACERS2 0x4814b0
void cWeapon::VTable0x58(int)
{
}

void cWeapon::VTable0x5c()
{
}

// STUB: LEGORACERS2 0x481500
void cWeapon::VTable0x60()
{
}

int cWeapon::VTable0x64(float)
{
	return 0;
}

// STUB: LEGORACERS2 0x490130
cStealthVictim* cUnk0x5544a4::FUN_00490130(int p_a)
{
	return 0;
}

// STUB: LEGORACERS2 0x481570
void cStealthVictim::FUN_00481570(cWeaponOwner* p_owner)
{
}

// STUB: LEGORACERS2 0x481540
int cStealthVictim::FUN_00481540()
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

// STUB: LEGORACERS2 0x488b00
void cIceCrystal::VTable0x58(int p_a) {}

// STUB: LEGORACERS2 0x481450
void cIceCrystal::FUN_00481450() {}

// STUB: LEGORACERS2 0x481460
void cIceCrystal::FUN_00481460() {}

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
