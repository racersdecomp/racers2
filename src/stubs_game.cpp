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

// 0x530928 (not annotated: legocar.cpp uses 12.0f literals that the original reads from here)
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

// ---------------------------------------------------------------------------
// g24 support: camerarig.cpp, icecrystal.cpp
// ---------------------------------------------------------------------------
#include "camerarig.h"
#include "icecrystal.h"
// cUnk0x4d62b0 is the engine cluster's cSplineSkeleton (splineskeleton.h): drop these 3 stubs there.
// STUB: LEGORACERS2 0x44e190
void cUnk0x554494::FUN_0044e190(int p_a, int p_b, int p_c) {}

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

// STUB: LEGORACERS2 0x47d0b0
float cCutscene::FUN_0047d0b0(float p_a, int p_b)
{
	return 0;
}

// STUB: LEGORACERS2 0x439060
float cUnk0x55448c::FUN_00439060()
{
	return 0;
}

// STUB: LEGORACERS2 0x45fe80
int FUN_0045fe80(int p_a)
{
	return 0;
}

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


// STUB: LEGORACERS2 0x452a40
void cBonusPerson::FUN_00452a40(sQuat* p_rot)
{
}

// STUB: LEGORACERS2 0x45ffb0
void cUnk0x554490::FUN_0045ffb0(int p_a, int p_b, float p_c, int p_d)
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

// ---------------------------------------------------------------------------
// g13 support: cutscene.cpp, boulderspitter.cpp, smokeparticles.cpp
// ---------------------------------------------------------------------------
#include "boulderspitter.h"
#include "cutscene.h"

// GLOBAL: LEGORACERS2 0x579114
float g_unk0x579114;

// GLOBAL: LEGORACERS2 0x554480
cUnk0x554480* g_unk0x554480;

// GLOBAL: LEGORACERS2 0x5544a8
cUnk0x5544a8* g_unk0x5544a8;

// STUB: LEGORACERS2 0x41de70
void cUnk0x5544a8::FUN_0041de70(int p_a) {}

// STUB: LEGORACERS2 0x427d90
void cUnk0x554470::FUN_00427d90(int p_a) {}

// STUB: LEGORACERS2 0x427e40
void cUnk0x554470::FUN_00427e40(float* p_a, int p_b, int p_c, int p_d, int p_e, int p_f) {}

// STUB: LEGORACERS2 0x427e90
int cUnk0x554470::FUN_00427e90() { return 0; }

// STUB: LEGORACERS2 0x427ea0
int cUnk0x554470::FUN_00427ea0() { return 0; }

// STUB: LEGORACERS2 0x42b330
unsigned int cUnk0x42b330::FUN_0042b330() { return 0; }

// STUB: LEGORACERS2 0x4330c0
void cUnk0x554480::FUN_004330c0(cCutsceneTarget* p_target, int p_a) {}

// STUB: LEGORACERS2 0x43b000
void cUnk0x55447c::FUN_0043b000(int p_a) {}

// STUB: LEGORACERS2 0x43bcb0
float cRandomFloat::FUN_0043bcb0()
{
	return 0.0f;
}

// STUB: LEGORACERS2 0x45fad0
void cUnk0x554490::FUN_0045fad0(float p_a) {}

// STUB: LEGORACERS2 0x460070
void cUnk0x554490::FUN_00460070() {}

// STUB: LEGORACERS2 0x474170
void cUnk0x4731f0::FUN_00474170(sVec3* p_pos, int p_a, int p_b, cModel* p_model) {}

// STUB: LEGORACERS2 0x47b400
sVec3* cUnk0x47b230::FUN_0047b400(float p_scale)
{
	return 0;
}

// STUB: LEGORACERS2 0x4d7260
void cUnk0x4d6b00::FUN_004d7260(float p_a) {}

// STUB: LEGORACERS2 0x4d7270
void cUnk0x4d6b00::FUN_004d7270(int p_a, int p_b, int p_c, float p_d) {}

// STUB: LEGORACERS2 0x4d7300
void cUnk0x4d6b00::FUN_004d7300() {}

// ---------------------------------------------------------------------------
// g44 support: bonusgame.cpp
// ---------------------------------------------------------------------------
#include "bonusgame.h"

// GLOBAL: LEGORACERS2 0x5544c4
sUnk0x5544c4* g_unk0x5544c4;

// GLOBAL: LEGORACERS2 0x53e3bc
sUnk0x53e3bc* g_unk0x53e3bc;

// GLOBAL: LEGORACERS2 0x554450
int g_unk0x554450;

// GLOBAL: LEGORACERS2 0x554454
int g_unk0x554454;

// GLOBAL: LEGORACERS2 0x554458
int g_unk0x554458;

// STUB: LEGORACERS2 0x40a3b0
void cUnk0x5543f8::FUN_0040a3b0() {}

// STUB: LEGORACERS2 0x409e50
void cUnk0x5543f8::FUN_00409e50() {}

// STUB: LEGORACERS2 0x40a290
void cUnk0x5543f8::FUN_0040a290(int p_a, int p_b) {}

// STUB: LEGORACERS2 0x42dd40
int* cBonusConfig::FUN_0042dd40(int p_id) { return 0; }

// STUB: LEGORACERS2 0x433050
void cUnk0x554480::FUN_00433050(cBonusKart* p_kart) {}

// STUB: LEGORACERS2 0x433090
void cUnk0x554480::FUN_00433090() {}

// STUB: LEGORACERS2 0x433130
void cUnk0x554480::FUN_00433130() {}

// STUB: LEGORACERS2 0x428650
void cUnk0x554470::FUN_00428650() {}

// STUB: LEGORACERS2 0x4114a0
int cUnk0x554484::FUN_004114a0() { return 0; }

// STUB: LEGORACERS2 0x45faf0
void cUnk0x554490::FUN_0045faf0(int p_a, int p_b, float p_c, int p_d) {}

// STUB: LEGORACERS2 0x40afe0
sBonusRecord* cBonusRecords::FUN_0040afe0(int p_a, int p_b) { return 0; }

// STUB: LEGORACERS2 0x40af90
void cBonusRecords::FUN_0040af90(int p_a, int p_b, sBonusRecord* p_record) {}

// ---------------------------------------------------------------------------
// g18 support: unk447190.cpp (cBonusAIObject), unk463b60.cpp (cCharBuilder)
// ---------------------------------------------------------------------------
#include "unk447190.h"
#include "unk463b60.h"

// STUB: LEGORACERS2 0x460680
cUnk0x460680::cUnk0x460680() {}

// STUB: LEGORACERS2 0x4608d0
void cUnk0x460680::FUN_004608d0() {}

// STUB: LEGORACERS2 0x460900
void cUnk0x460680::FUN_00460900() {}

// STUB: LEGORACERS2 0x4609e0
cScrollingMenu::cScrollingMenu(int p_count) {}

// STUB: LEGORACERS2 0x460a50
cScrollingMenu::~cScrollingMenu() {}

// STUB: LEGORACERS2 0x460a60
void cScrollingMenu::FUN_00460a60() {}

// STUB: LEGORACERS2 0x460b10
void cScrollingMenu::FUN_00460b10(sUnk0x544b98* p_a) {}

// STUB: LEGORACERS2 0x460b60
void cScrollingMenu::FUN_00460b60(sUnk0x544bf0* p_a, int p_b) {}

// STUB: LEGORACERS2 0x460cd0
void cScrollingMenu::FUN_00460cd0() {}

// STUB: LEGORACERS2 0x460f10
void cScrollingMenu::FUN_00460f10() {}

// STUB: LEGORACERS2 0x461260
void cScrollingMenu::FUN_00461260(int p_a) {}

// STUB: LEGORACERS2 0x4612a0
void cScrollingMenu::FUN_004612a0() {}

// STUB: LEGORACERS2 0x4618d0
void cScrollingMenu::FUN_004618d0(int p_a) {}

// STUB: LEGORACERS2 0x461b80
void cScrollingMenu::FUN_00461b80(int p_a, int p_b, int p_c) {}

// STUB: LEGORACERS2 0x4290b0
int cUnk0x554470::FUN_004290b0(void** p_ptr) { return 0; }

// STUB: LEGORACERS2 0x429130
void cUnk0x554470::FUN_00429130(void** p_ptr, int p_handle) {}

// STUB: LEGORACERS2 0x429180
int cUnk0x554470::FUN_00429180(void** p_ptr) { return 0; }

// STUB: LEGORACERS2 0x4291e0
void cUnk0x554470::FUN_004291e0(void** p_ptr, int p_handle) {}

// STUB: LEGORACERS2 0x429220
int cUnk0x554470::FUN_00429220(void** p_ptr) { return 0; }

// STUB: LEGORACERS2 0x429280
void cUnk0x554470::FUN_00429280(void** p_ptr, int p_handle) {}

// STUB: LEGORACERS2 0x4292a0
int cUnk0x554470::FUN_004292a0(void** p_ptr) { return 0; }

// STUB: LEGORACERS2 0x429320
void cUnk0x554470::FUN_00429320(void** p_ptr, int p_handle) {}

// STUB: LEGORACERS2 0x4bedb0
void cUnk0x429220::FUN_004bedb0() {}

// STUB: LEGORACERS2 0x4bef60
void cUnk0x4292a0::FUN_004bef60() {}

// GLOBAL: LEGORACERS2 0x544be8
int g_unk0x544be8;

// GLOBAL: LEGORACERS2 0x544b98
sUnk0x544b98 g_unk0x544b98[4];

// GLOBAL: LEGORACERS2 0x5454f8
int g_unk0x5454f8;

// GLOBAL: LEGORACERS2 0x544bf0
sUnk0x544bf0 g_unk0x544bf0[4];

// ---------------------------------------------------------------------------
// g20 support: carbuilder.cpp
// ---------------------------------------------------------------------------
#include "carbuilder.h"

// STUB: LEGORACERS2 0x402d70
int cCarBuilder::FUN_00402d70(int p_brick, int p_rot, sBrickCell* p_cell, int p_unk)
{
	return 0;
}

// STUB: LEGORACERS2 0x402eb0
int cCarBuilder::FUN_00402eb0(int p_brick, int p_rot, sBrickCell* p_cell)
{
	return 0;
}

// STUB: LEGORACERS2 0x404fd0
sUnk0x48Inner* cUniqueBricks::FUN_00404fd0(int p_brick, int p_rot)
{
	return 0;
}

// STUB: LEGORACERS2 0x405cf0
int cUniqueBricks::FUN_00405cf0(int p_brick, int p_rot, sVec3* p_out, int p_flag)
{
	return 0;
}

// STUB: LEGORACERS2 0x46a200
int cCarBuilderChassis::FUN_0046a200(sFileName* p_name)
{
	return 0;
}

// ---------------------------------------------------------------------------
// g19 support: gamenet.cpp (cNetSession), fxclients.cpp
// ---------------------------------------------------------------------------
#include "gamenet.h"

// GLOBAL: LEGORACERS2 0x554478
cNetScreenA* g_unk0x554478;

// STUB: LEGORACERS2 0x406960
void cNetScreenA::FUN_00406960() {}

// STUB: LEGORACERS2 0x40e8e0
void cNetScreenB::FUN_0040e8e0(int p_a) {}

// STUB: LEGORACERS2 0x41dcc0
void cNetScreenC::FUN_0041dcc0(int p_a, int p_b) {}

// STUB: LEGORACERS2 0x40aef0
sNetName::sNetName()
{
}

// STUB: LEGORACERS2 0x423a00
void cNetSound::FUN_00423a00()
{
}

// STUB: LEGORACERS2 0x423a30
void cNetSound::FUN_00423a30(int p_id, sVec2* p_pos, float p_volume)
{
}

// 0x409190 (the shared empty constructor) is annotated as sVec2::sVec2.
sNetRec::sNetRec() {}

// ---------------------------------------------------------------------------
// g9 support: laser.cpp, skidmark.cpp, starfx.cpp, weaponpickup.cpp
// ---------------------------------------------------------------------------
#include "laser.h"
#include "skidmark.h"
#include "starfx.h"
#include "weaponpickup.h"
#include "clouds.h"

// STUB: LEGORACERS2 0x43b860
sSkidStage::sSkidStage()
{
}

// The real constructor is sCloudMesh::sCloudMesh (0x46ae60, clouds.cpp); the same body.
sLaserQuad::sLaserQuad() : m_type(2), m_unk0x08(0) {}

// The real destructor is sModelMesh::~sModelMesh (0x4a7cc0, model.cpp).
sSkidMesh::~sSkidMesh() { ((sModelMesh*) this)->~sModelMesh(); }

// ---------------------------------------------------------------------------
// g9 support (cont.)
// ---------------------------------------------------------------------------
#include "bonuspickup.h"

// STUB: LEGORACERS2 0x4911e0
void cUnk0x5544a4::FUN_004911e0(cObject* p_object)
{
}

// ---------------------------------------------------------------------------
// g47 support: aisupervisor.cpp (cAIObject), carai.cpp (cCarAIObject)
// ---------------------------------------------------------------------------
#include "aiinput.h"
#include "aisupervisor.h"
#include "carai.h"

// STUB: LEGORACERS2 0x427470
sAIInput::sAIInput() {}

// STUB: LEGORACERS2 0x4b6930
void cCarAIPaths::FUN_004b6930(sCarAITrack** p_track, int* p_index, sVec3* p_pos) {}

// STUB: LEGORACERS2 0x409fe0
void cAIRegistry::FUN_00409fe0(cObject* p_object) {}

// STUB: LEGORACERS2 0x489970
void cAIManager::FUN_00489970(void* p_a, int p_flag) {}

// STUB: LEGORACERS2 0x4b61f0
cAIEntity* cAIManager::FUN_004b61f0(void* p_key)
{
	return 0;
}

// STUB: LEGORACERS2 0x4b61b0
void cAIManager::FUN_004b61b0(void* p_a, void* p_b) {}

// STUB: LEGORACERS2 0x411260
void cAIHud::FUN_00411260(void* p_data) {}

// STUB: LEGORACERS2 0x4113e0
void cAIHud::FUN_004113e0(void* p_data) {}

// STUB: LEGORACERS2 0x410e70
int cAIHudSub::FUN_00410e70(int p_a)
{
	return 0;
}

// STUB: LEGORACERS2 0x4b67f0
void cCarAIPaths::FUN_004b67f0(sCarAITrack** p_track, int* p_index, sVec3* p_pos, int p_dir, sVec3* p_out, int p_flag, sVec3 p_ref) {}

// STUB: LEGORACERS2 0x4b6230
void cCarAIPaths::FUN_004b6230(sCarAITrack** p_track, int* p_index, sVec3* p_pos, sVec3* p_dir, int p_a, int p_b, int p_c) {}

// STUB: LEGORACERS2 0x4b6a60
int cCarAIPaths::FUN_004b6a60(sCarAITrack* p_a, int p_ia, sCarAITrack* p_b, int p_ib, int p_dir, int p_flag)
{
	return 0;
}

// STUB: LEGORACERS2 0x4b6fa0
void cCarAIObject::FUN_004b6fa0() {}

// STUB: LEGORACERS2 0x4b7250
float cCarAIObject::FUN_004b7250(sVec3* p_pos, float p_radius)
{
	return 2.0f;
}

// STUB: LEGORACERS2 0x4b73d0
int cCarAIObject::FUN_004b73d0(sVec3* p_a, sVec3* p_b, sVec3* p_c)
{
	return 0;
}

// STUB: LEGORACERS2 0x43dc40
int cAIZone::FUN_0043dc40(const sVec3* p_pos)
{
	return 0;
}

// STUB: LEGORACERS2 0x4b55c0
int cAIWorld::FUN_004b55c0(sVec3* p_pos)
{
	return 0;
}

// STUB: LEGORACERS2 0x4b60d0
cObject* cAIManager::FUN_004b60d0(void* p_key, sName24 p_name, int p_flag)
{
	return 0;
}

// STUB: LEGORACERS2 0x409fc0
void cAIRegistry::FUN_00409fc0(cObject* p_object) {}

// STUB: LEGORACERS2 0x4b92b0
void sAIAnalog::FUN_004b92b0(const sAIInput* p_state) {}

// STUB: LEGORACERS2 0x4c04e0
void sAIShieldName::FUN_004c04e0(const char* p_name) {}

// STUB: LEGORACERS2 0x445ef0
cAIObject0x445ef0::cAIObject0x445ef0(sObjectDesc* p_desc) : cAIObject(p_desc) {}

// STUB: LEGORACERS2 0x43e0e0
cAIObject0x43e0e0::cAIObject0x43e0e0(sObjectDesc* p_desc) : cAIObject(p_desc) {}

// cGameManager members (0x5543f8 - 0x55dfd8): never annotated, see worktree_brief.md.
cAIWorld* g_unk0x5544b8;
cAIZone* g_unk0x5544bc;
cAIGlobal* g_unk0x554498;
sObjectDesc* g_unk0x554508[8];

// ---------------------------------------------------------------------------
// g43 support: legocar.cpp (cLegoCar, cCarShellManager)
// ---------------------------------------------------------------------------
#include "legocar.h"

// STUB: LEGORACERS2 0x4c80d0
void cLegoCarBody::FUN_004c80d0() {}

// STUB: LEGORACERS2 0x43f4a0
void cUnk0x43eb40::FUN_0043f4a0(float p_a) {}

// STUB: LEGORACERS2 0x43f4e0
void cUnk0x43eb40::FUN_0043f4e0(float p_a) {}

// STUB: LEGORACERS2 0x43f520
int cUnk0x43eb40::FUN_0043f520(float p_a) { return 0; }

// STUB: LEGORACERS2 0x440060
int cLegoShellBrick::FUN_00440060() { return 0; }

// STUB: LEGORACERS2 0x440070
sQuat* cLegoShellBrick::FUN_00440070() { return 0; }

// STUB: LEGORACERS2 0x45e960
void cUnk0x5543f8::FUN_0045e960(cUnk0x48* p_model) {}

// STUB: LEGORACERS2 0x45edf0
void cUnk0x5543f8::FUN_0045edf0(int p_a, cMobileBody* p_b, int p_c) {}

// STUB: LEGORACERS2 0x45ee30
void cUnk0x5543f8::FUN_0045ee30(int p_a) {}

// STUB: LEGORACERS2 0x4a6440
void cMobileBody::FUN_004a6440() {}

// STUB: LEGORACERS2 0x43ff70
void cUnk0x48::FUN_0043ff70()
{
	if (m_unk0xa8 == -1 && *(int*) ((char*) this + 0xac) == -1) {
		m_flags &= ~0x10;
	}
	else {
		m_flags |= 0x10;
	}
}

// STUB: LEGORACERS2 0x45e930
void cUnk0x5543f8::FUN_0045e930(cUnk0x48* p_model, int p_a) {}

// STUB: LEGORACERS2 0x44b2f0
cLegoWheel::cLegoWheel(sObjectDesc* p_desc)
	: cUnk0x5308d0(9, (sGeneralMobileDesc*) p_desc)
{
}

// STUB: LEGORACERS2 0x43eb40
cUnk0x43eb40::cUnk0x43eb40(sObjectDesc* p_desc)
	: cObject(9, p_desc, 0)
{
}

// STUB: LEGORACERS2 0x45e9b0
void cUnk0x5543f8::FUN_0045e9b0(cUnk0x48* p_model, float p_a) {}

// GLOBAL: LEGORACERS2 0x579118
float g_unk0x579118;

// GLOBAL: LEGORACERS2 0x549bb8
unsigned int g_unk0x549bb8;

// STUB: LEGORACERS2 0x4c4200
int cUnk0x4c4200::FUN_004c4200(sVec3* p_pos, void* p_out, sVec3* p_normal)
{
	return 0;
}

// cGameManager member (unannotated, see worktree_brief.md).
cImpactSounds* g_unk0x5544c8;

// ---------------------------------------------------------------------------
// g42 support: minifig.cpp (cMiniFig, cMiniFigPart)
// ---------------------------------------------------------------------------
#include "minifig.h"

// STUB: LEGORACERS2 0x46a100
void cUnk0x46a100::FUN_0046a100(sVec3* p_out)
{
}

// STUB: LEGORACERS2 0x44d8c0
int cUnk0x554494::FUN_0044d8c0(int p_a, int p_b)
{
	return 0;
}

// STUB: LEGORACERS2 0x44d920
int cUnk0x554494::FUN_0044d920(int p_a)
{
	return 0;
}

// STUB: LEGORACERS2 0x44d940
int cUnk0x554494::FUN_0044d940(int p_a, int p_b)
{
	return 0;
}

// STUB: LEGORACERS2 0x44da70
int cUnk0x554494::FUN_0044da70(int p_a)
{
	return 0;
}

// STUB: LEGORACERS2 0x44dfe0
void cUnk0x554494::FUN_0044dfe0(int p_a, int p_b)
{
}

// STUB: LEGORACERS2 0x44e060
void cUnk0x554494::FUN_0044e060(int p_a, int p_b, int p_c)
{
}

// STUB: LEGORACERS2 0x43abf0
int cUnk0x55447c::FUN_0043abf0(sVec3* p_out)
{
	return 0;
}

// STUB: LEGORACERS2 0x4525b0
void cMiniFigPart::FUN_004525b0(float p_a, int p_b)
{
}

// STUB: LEGORACERS2 0x452fc0
int cMiniFigPart::FUN_00452fc0()
{
	return 0;
}

// STUB: LEGORACERS2 0x4c2b60
void cMiniFigPart::FUN_004c2b60(sVec3* p_pos, sQuat* p_rot)
{
}

// STUB: LEGORACERS2 0x452460
cMiniFigBase::cMiniFigBase(sGeneralMobileDesc* p_desc) : cUnk0x5308d0(0, p_desc) {}

// STUB: LEGORACERS2 0x44d870
const sFileName* cUnk0x554494::FUN_0044d870(int p_a, int p_b)
{
	return 0;
}

// STUB: LEGORACERS2 0x4524c0
void cMiniFigPart::FUN_004524c0(cMiniFigCar* p_car, int p_a) {}

// STUB: LEGORACERS2 0x452a80
void cMiniFigPart::FUN_00452a80(float p_a) {}

// STUB: LEGORACERS2 0x453210
void cMiniFigPart::FUN_00453210(int p_a) {}

// STUB: LEGORACERS2 0x4c75d0
void cUnk0x38::FUN_004c75d0(sModelBounds* p_bounds, float p_a, float p_b) {}

// STUB: LEGORACERS2 0x4403a0
float cUnk0x4403a0::FUN_004403a0()
{
	return 0.0f;
}

// STUB: LEGORACERS2 0x4403f0
void cUnk0x5430f8::FUN_004403f0(const sMiniFigColour* p_colour, float p_strength) {}

// STUB: LEGORACERS2 0x4766c0
void cUnk0x4766c0::FUN_004766c0(sVec3* p_pos, sVec3* p_dir, cUnk0x54* p_owner, int p_flag) {}

// STUB: LEGORACERS2 0x4c0770
int cUnk0x549dfcView::FUN_004c0770(void* p_desc, int p_a)
{
	return 0;
}

// GLOBAL: LEGORACERS2 0x5430f8
cUnk0x5430f8* g_unk0x5430f8;

// GLOBAL: LEGORACERS2 0x579128
float g_unk0x579128;

// Unannotated placeholder virtuals (cUnk0x54 0x24 = 0x4a63f0, cMobileBody 0x3c = 0x4038e0), moved from stubs.cpp with
// g42's signatures.
void cUnk0x54::VTable0x24(const sQuat* p_rot) {}
void cMobileBody::Body0x3c(int p_a, int p_b) {}

// ---------------------------------------------------------------------------
// u6 support: bloodhound.cpp (cBloodhound)
// ---------------------------------------------------------------------------
#include "bloodhound.h"

// STUB: LEGORACERS2 0x4741d0
void cUnk0x4731f0::FUN_004741d0(sVec3* p_pos, float p_scale, int p_type)
{
}

// ---------------------------------------------------------------------------
// u5 support: corkscrew.cpp (cCorkscrew)
// ---------------------------------------------------------------------------
#include "corkscrew.h"

// The shared empty constructor 0x409190 (folded; not annotated).
sCorkVertex::sCorkVertex()
{
}

// STUB: LEGORACERS2 0x474010
void cUnk0x4731f0::FUN_00474010(sVec3* p_pos, float p_a, float p_b, float p_c, int p_d, unsigned int p_colour1, unsigned int p_colour2, int p_e)
{
}
