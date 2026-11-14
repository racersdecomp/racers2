// Placeholder definitions needed by the bonus-game units of worker g14 (cBonusGame and friends).

#include "bonusgame.h"
#include "bonusmars.h"
#include "bonuspeople.h"
#include "stubs.h"

// STUB: LEGORACERS2 0x4c0b70
int cUnk0x549dfc::FUN_004c0b70(const char* p_name, int p_a, int p_b, int p_c, int p_d)
{
	return 0;
}

// GLOBAL: LEGORACERS2 0x554490
cUnk0x554490* g_unk0x554490;

// GLOBAL: LEGORACERS2 0x5790cc
float g_unk0x5790cc;

// STUB: LEGORACERS2 0x45feb0
void cUnk0x554490::FUN_0045feb0(int p_a, const sName24& p_name, float p_time, int p_b)
{
}

// STUB: LEGORACERS2 0x460050
void cUnk0x554490::FUN_00460050(int p_a)
{
}

// STUB: LEGORACERS2 0x496700
cBonusGame::cBonusGame()
	: cObject(0, 0, 0)
{
}

// STUB: LEGORACERS2 0x496750
cBonusGame::~cBonusGame()
{
}

// STUB: LEGORACERS2 0x496f00
void cBonusGame::VTable0x54(int p_flag)
{
}

// STUB: LEGORACERS2 0x497090
void cBonusGame::VTable0x58()
{
}

// STUB: LEGORACERS2 0x497f50
void cBonusGame::VTable0x60()
{
}

// STUB: LEGORACERS2 0x497820
void cBonusGame::FUN_00497820(int p_a)
{
}

// Virtual slots of cBonusGame that nothing in the decompiled code calls directly.
void cBonusGame::VTable0x5c() {}
void cBonusGame::VTable0x64() {}
void cBonusGame::VTable0x6c() {}
void cBonusGame::VTable0x70() {}
void cBonusGame::VTable0x78() {}
int cBonusGame::VTable0x7c(float p_time)
{
	return 0;
}
void cBonusGame::VTable0x80() {}
void cBonusGame::VTable0x84() {}
void cBonusGame::VTable0x88() {}
void cBonusGame::VTable0x8c() {}

// STUB: LEGORACERS2 0x496250
void cBonusPickup::FUN_00496250(int p_mode, sVec3* p_a, sVec3* p_b)
{
}

// STUB: LEGORACERS2 0x496430
int cBonusPickup::FUN_00496430()
{
	return 0;
}

// Slot 0x60 of cBonusMars is cBonusXalax::VTable0x60 (0x4983b0) in the original.
void cBonusMars::VTable0x60()
{
}

// LIBRARY: LEGORACERS2 0x519f9f
// _sprintf

// GLOBAL: LEGORACERS2 0x5544a0
cUnk0x5544a0* g_unk0x5544a0;

// GLOBAL: LEGORACERS2 0x53e3c0
sUnk0x53e3c0* g_unk0x53e3c0;

// STUB: LEGORACERS2 0x4981d0
void cBonusPeople::FUN_004981d0(sVec2* p_out, sVec3* p_pos)
{
}

// STUB: LEGORACERS2 0x452a40
void cBonusPerson::FUN_00452a40(sQuat* p_rot)
{
}

// STUB: LEGORACERS2 0x4c24b0
void cBonusPerson::FUN_004c24b0(sVec3* p_vec)
{
}

// STUB: LEGORACERS2 0x4c55f0
void cBonusLoops::FUN_004c55f0(const char* p_name, int p_index)
{
}

// STUB: LEGORACERS2 0x4801c0
int cBonusSound::FUN_004801c0()
{
	return 0;
}

// STUB: LEGORACERS2 0x47fa00
void cBonusSound::FUN_0047fa00(cUnk0xe0* p_player, int p_a)
{
}

// STUB: LEGORACERS2 0x47e360
cUnk0x47e360* FUN_0047e360()
{
	return 0;
}

// STUB: LEGORACERS2 0x47f990
cBonusSound* FUN_0047f990(const char* p_name)
{
	return 0;
}

// STUB: LEGORACERS2 0x478dd0
void cBonusHud::FUN_00478dd0(int p_a, int p_b)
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

// STUB: LEGORACERS2 0x44a4f0
unsigned char* cUnk0xe0::FUN_0044a4f0(int p_a)
{
	return 0;
}

// STUB: LEGORACERS2 0x4bdf00
int cUnk0x549dfc::FUN_004bdf00(sVec3* p_pos)
{
	return 0;
}

// ---- oil slick unit (0x4888a0) ----
#include "oilslick.h"

// STUB: LEGORACERS2 0x4c4200
void FUN_004c4200(sVec3* p_from, sVec3* p_to, sVec3* p_normal)
{
}

// STUB: LEGORACERS2 0x4813c0
cPickup::cPickup(sGeneralMobileDesc* p_desc)
	: cGeneralMobile(11, p_desc)
{
}

cPickup::~cPickup()
{
}

// STUB: LEGORACERS2 0x481410
void cPickup::FUN_004a2f10()
{
}

void cPickup::FUN_004a2fe0()
{
}

// STUB: LEGORACERS2 0x481470
int cPickup::VTable0x18(float p_dt)
{
	return 0;
}

// STUB: LEGORACERS2 0x481400
int cPickup::VTable0x50()
{
	return 0;
}

void cPickup::VTable0x54()
{
}

// STUB: LEGORACERS2 0x4814b0
void cPickup::VTable0x58(int p_a)
{
}

// STUB: LEGORACERS2 0x481500
void cPickup::VTable0x60()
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
