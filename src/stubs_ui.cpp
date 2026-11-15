// Stubs and placeholder globals the ui cluster (w/ci-ui) needs for code that other units / clusters
// own. Only this cluster appends here; src/stubs.cpp only shrinks (notes/cluster_brief.md).

#include "gamemgr.h"
#include "gameview.h"
#include "effectsmanager.h"
#include "secondaryfxmanager.h"
#include "stubs.h"
#include "cheatinput.h"
#include "menulist.h"
#include "skelmobile.h"
#include "bonusai.h"
#include "menuscreens.h"
#include "textpair.h"
#include "camera.h"
#include "bergai.h"
#include "voiceplayer.h"
#include "model.h"
#include "gameprogress.h"
#include "cineslot.h"
#include "foyerhotspot.h"
#include "carbuilderscreen.h"
#include "foyer.h"
#include "pickupmanager.h"




// STUB: LEGORACERS2 0x401b80
void cCarBuilderObject::FUN_00401b80()
{
}

// STUB: LEGORACERS2 0x401ee0
void cCarBuilderObject::FUN_00401ee0()
{
}

// STUB: LEGORACERS2 0x401f80
int cCarBuilderObject::FUN_00401f80(sVec3* p_out, int p_flag)
{
	return 0;
}

// STUB: LEGORACERS2 0x4059a0
int FUN_004059a0(const char* p_a, const char* p_b)
{
	return 0;
}

// STUB: LEGORACERS2 0x405cf0
int cCarBuilderPart::FUN_00405cf0(int p_a, int p_b, sVec3* p_out, int p_flag)
{
	return 0;
}

// STUB: LEGORACERS2 0x406040
cGmObj0x80::cGmObj0x80(sObjectDescHeader* p_desc) : cObject(9, (sObjectDesc*) p_desc, 0) {}

// STUB: LEGORACERS2 0x40b9c0
cGmObj0x7c::cGmObj0x7c(sObjectDescHeader* p_desc) : cObject(9, (sObjectDesc*) p_desc, 0) {}

// STUB: LEGORACERS2 0x40eb40
void cGmObj0x7c::FUN_0040eb40() {}

// STUB: LEGORACERS2 0x40eb50
void cGmObj0x7c::FUN_0040eb50() {}

// STUB: LEGORACERS2 0x41c310
cGmObj0xb0::cGmObj0xb0(sObjectDescHeader* p_desc) : cObject(9, (sObjectDesc*) p_desc, 0) {}

// STUB: LEGORACERS2 0x41c3f0
void cBonusAIObject::VTable0x54() {}

// STUB: LEGORACERS2 0x41c500
void cGmObj0xb0::FUN_0041c500(int p_a) {}

// STUB: LEGORACERS2 0x41c680
void cGmObj0xb0::FUN_0041c680(int p_a) {}

// STUB: LEGORACERS2 0x41c6d0
void cGmObj0xb0::FUN_0041c6d0() {}

// STUB: LEGORACERS2 0x423100
float cUnk0x5544a8::FUN_00423100(int p_unk, cOverlayText* p_text)
{
	return 0.0f;
}

// STUB: LEGORACERS2 0x426f20
cHudResources::cHudResources(sObjectDescHeader* p_desc) : cObject(9, (sObjectDesc*) p_desc, 0) {}

// STUB: LEGORACERS2 0x4276e0
void cHudResources::FUN_004276e0(int p_a) {}

// STUB: LEGORACERS2 0x4278d0
void cHudResources::FUN_004278d0() {}

// STUB: LEGORACERS2 0x4279b0
void cHudResources::FUN_004279b0() {}

// STUB: LEGORACERS2 0x428650
void cHudResources::FUN_00428650() {}

// STUB: LEGORACERS2 0x42a380
void cHudResources::FUN_0042a380(int p_a) {}

// STUB: LEGORACERS2 0x42a860
void FUN_0042a860() {}

// STUB: LEGORACERS2 0x42ac90
int cHudResources::FUN_0042ac90(int p_a)
{
	return 1;
}

// STUB: LEGORACERS2 0x42af30
int FUN_0042af30()
{
	return 0;
}

// STUB: LEGORACERS2 0x42ce60
cGmObj0xcc::cGmObj0xcc() {}

// STUB: LEGORACERS2 0x42ce80
void cGmObj0xcc::FUN_0042ce80() {}

// STUB: LEGORACERS2 0x42cef0
void cGmObj0xcc::FUN_0042cef0(int p_a) {}

// STUB: LEGORACERS2 0x42d020
void cGmObj0xcc::FUN_0042d020(int p_a) {}

// STUB: LEGORACERS2 0x432e40
cGmObj0x88::cGmObj0x88(sGmHudDesc* p_desc) : cObject(9, (sObjectDesc*) &p_desc->m_head, 0) {}

// STUB: LEGORACERS2 0x433090
void cHud::FUN_00433090()
{
}

// STUB: LEGORACERS2 0x4334c0
void cGmObj0xb4::VTable0x00() {}

// STUB: LEGORACERS2 0x433640
void cGmObj0xb4::VTable0x04() {}

// STUB: LEGORACERS2 0x433680
void cGmObj0xb4::FUN_00433680() {}

// STUB: LEGORACERS2 0x433700
void cGmObj0xb4::FUN_00433700() {}

// STUB: LEGORACERS2 0x434240
sUnk0x554488::sUnk0x554488() {}

// STUB: LEGORACERS2 0x434bc0
void sUnk0x554488::FUN_00434bc0() {}

// STUB: LEGORACERS2 0x434e30
void sUnk0x554488::FUN_00434e30() {}

// STUB: LEGORACERS2 0x434ed0
void sUnk0x554488::FUN_00434ed0(int p_speaker)
{
}

// STUB: LEGORACERS2 0x435870
void sUnk0x554488::FUN_00435870(int p_speaker)
{
}

// STUB: LEGORACERS2 0x435b40
void sUnk0x554488::FUN_00435b40(void* p_flags) {}

// STUB: LEGORACERS2 0x435bc0
void sUnk0x554488::FUN_00435bc0(void* p_flags) {}

// STUB: LEGORACERS2 0x436e10
void sUnk0x554488::FUN_00436e10()
{
}

// STUB: LEGORACERS2 0x436f20
void sUnk0x554488::FUN_00436f20()
{
}

// STUB: LEGORACERS2 0x437430
void sUnk0x554488::FUN_00437430(int p_a)
{
}

// STUB: LEGORACERS2 0x437770
void sUnk0x554488::FUN_00437770(int p_a)
{
}

// STUB: LEGORACERS2 0x438540
void cUnk0x438fd0Bubble::FUN_00438540()
{
}

// STUB: LEGORACERS2 0x438e50
cUnk0x55448c::cUnk0x55448c(sObjectDescHeader* p_desc) : cObject(9, (sObjectDesc*) p_desc, 0) {}

// STUB: LEGORACERS2 0x438fd0
cUnk0x438fd0Bubble* cUnk0x55448c::FUN_00438fd0(const wchar_t* p_text, sVec2* p_a, sVec2* p_b, int p_id, int p_unk, int p_mode, int p_arg)
{
	return 0;
}

// STUB: LEGORACERS2 0x439030
void cUnk0x55448c::FUN_00439030() {}

// STUB: LEGORACERS2 0x439040
void cUnk0x55448c::FUN_00439040(float p_speed)
{
}

// STUB: LEGORACERS2 0x439050
void cUnk0x55448c::FUN_00439050(float p_speed)
{
}

// STUB: LEGORACERS2 0x439060
float cUnk0x55448c::FUN_00439060()
{
	return 0;
}

// STUB: LEGORACERS2 0x4484b0
cUnk0x4484b0::cUnk0x4484b0(sObjectDesc* p_desc) : cObject(9, p_desc, 0)
{
}

// STUB: LEGORACERS2 0x4487b0
cGmPlayer* FUN_004487b0(int p_index)
{
	return 0;
}

// STUB: LEGORACERS2 0x448980
void cUnk0x4484b0::FUN_00448980()
{
}

// STUB: LEGORACERS2 0x448f40
void cUnk0x4484b0::FUN_00448f40()
{
}

// STUB: LEGORACERS2 0x448fc0
int cUnk0x4484b0::FUN_00448fc0(float p_time)
{
	return 0;
}

// STUB: LEGORACERS2 0x4496a0
void cFoyerTarget::FUN_004496a0(int p_a)
{
}

// STUB: LEGORACERS2 0x4496d0
void cUnk0x4484b0::FUN_004496d0(void* p_a, void* p_b)
{
}

// STUB: LEGORACERS2 0x449750
void cUnk0x4484b0::FUN_00449750(int p_a, int p_b, float p_c, float p_d)
{
}

// STUB: LEGORACERS2 0x44a4f0
sAIInput* cUnk0x4484b0::FUN_0044a4f0(int p_index)
{
	return 0;
}

// STUB: LEGORACERS2 0x44e190
void cGmObj0x9c::FUN_0044e190(int p_a, int p_b, int p_c) {}

// STUB: LEGORACERS2 0x4534b0
void cBonusAIObject::VTable0x68() {}

// STUB: LEGORACERS2 0x455d10
void cBonusAIObject::VTable0x6c() {}

// STUB: LEGORACERS2 0x455d60
void cBonusAIObject::FUN_004a2f10() {}

// STUB: LEGORACERS2 0x45f610
void cGameManager::FUN_0045f610() {}

// STUB: LEGORACERS2 0x45f6c0
void cGameManager::FUN_0045f6c0() {}

// STUB: LEGORACERS2 0x45faf0
void cVoicePlayer::FUN_0045faf0(unsigned int p_a, int p_b, float p_c, int p_d)
{
}

// STUB: LEGORACERS2 0x466470
void FUN_00466470()
{
}

// STUB: LEGORACERS2 0x4677c0
void FUN_004677c0()
{
}

// STUB: LEGORACERS2 0x467ff0
void FUN_00467ff0()
{
}

// STUB: LEGORACERS2 0x468350
void FUN_00468350()
{
}

// STUB: LEGORACERS2 0x468f40
void FUN_00468f40()
{
}

// STUB: LEGORACERS2 0x469c50
void FUN_00469c50()
{
}

// STUB: LEGORACERS2 0x475b80
void cUnk0x475a50::FUN_00475b80(void* p_a) {}

// STUB: LEGORACERS2 0x476040
void cUnk0x475c90::FUN_00476040() {}

// STUB: LEGORACERS2 0x478dd0
void cUnk0x478bc0::FUN_00478dd0(int p_mode, float p_time) {}

// STUB: LEGORACERS2 0x47e360
cGmObj0x47e360* FUN_0047e360()
{
	static cGmObj0x47e360 s_dummy;
	return &s_dummy;
}

// STUB: LEGORACERS2 0x47e3b0
void FUN_0047e3b0() {}

// STUB: LEGORACERS2 0x47f820
cCutscene* FUN_0047f820(const char* p_name)
{
	return 0;
}

// STUB: LEGORACERS2 0x47f910
void FUN_0047f910(const char* p_name)
{
}

// STUB: LEGORACERS2 0x47fa00
void cCutscene::FUN_0047fa00(cFoyerTarget* p_target, int p_a)
{
}

// STUB: LEGORACERS2 0x4801a0
cFoyerNode* cCutscene::FUN_004801a0(int p_i)
{
	return 0;
}

// STUB: LEGORACERS2 0x4801c0
int cCutscene::FUN_004801c0()
{
	return 0;
}

// STUB: LEGORACERS2 0x4814f0
void cPickupItem::FUN_004814f0()
{
}

// STUB: LEGORACERS2 0x4896e0
void cPickupWeaponUser::FUN_004896e0(int p_a)
{
}

// STUB: LEGORACERS2 0x489850
void cPickupWeaponUser::FUN_00489850()
{
}

// STUB: LEGORACERS2 0x4935b0
cGmObj0xb8::cGmObj0xb8(sObjectDescHeader* p_desc) : cObject(9, (sObjectDesc*) p_desc, 0) {}

// STUB: LEGORACERS2 0x494a50
void cGmObj0xb8::FUN_00494a50() {}

// STUB: LEGORACERS2 0x496760
cGmObj0xbc* FUN_00496760(int p_level)
{
	return 0;
}

// STUB: LEGORACERS2 0x49a390
cGmMoviePlayer* FUN_0049a390()
{
	return 0;
}

// STUB: LEGORACERS2 0x49ae10
cGmWorld::cGmWorld(const char* p_name) : cObject(9, 0, 0) {}

// STUB: LEGORACERS2 0x49b190
void cGmWorld::FUN_0049b190(const sName24& p_name, int p_a) {}

// STUB: LEGORACERS2 0x49b2e0
void cGmWorld::FUN_0049b2e0(const sName24& p_name) {}

// STUB: LEGORACERS2 0x49b340
void cGmWorld::FUN_0049b340(float p_a, float p_b) {}

// STUB: LEGORACERS2 0x49b4d0
void cGmWorld::FUN_0049b4d0() {}

// STUB: LEGORACERS2 0x4b5460
cGmObj0xc0::cGmObj0xc0(sObjectDescHeader* p_desc) : cObject(9, (sObjectDesc*) p_desc, 0) {}

// STUB: LEGORACERS2 0x4b6230
void cBonusAIPaths::FUN_004b6230(sBonusAITrack** p_track, int* p_index, sVec3* p_pos, sVec3* p_dir, int p_a, int p_b, int p_c) {}

// STUB: LEGORACERS2 0x4b6930
void cBonusAIPaths::FUN_004b6930(sBonusAITrack** p_track, int* p_index, sVec3* p_pos) {}

// STUB: LEGORACERS2 0x4b6fa0
void cBonusAIObject::FUN_004b6fa0() {}

// STUB: LEGORACERS2 0x4b73d0
int cBonusAIObject::FUN_004b73d0(sVec3* p_a, sVec3* p_b, sVec3* p_c)
{
	return 0;
}

// STUB: LEGORACERS2 0x4b92b0
void sInputDeviceRecord::FUN_004b92b0(const sRawInput* p_raw)
{
}

// STUB: LEGORACERS2 0x4b9370
void sInputDeviceRecord::FUN_004b9370(const sInputDeviceRecord* p_other)
{
}
// ---- w/g11 (menu list, cheat input) ----

// The cheat button sequences (0x53ec88) - the real table data is not extracted yet (all zero).
// GLOBAL: LEGORACERS2 0x53ec88
const sComboStep* g_cheatSequences[16];

// The command line switch tested by cCheatInput::FUN_004178a0 (right after the sequence table).
// GLOBAL: LEGORACERS2 0x53ecc8
char g_cheatSwitch[] = "fol";

// GLOBAL: LEGORACERS2 0x53ec84
char g_menuWidthText[] = " 99";

// GLOBAL: LEGORACERS2 0x561714
unsigned int g_menuSelectedColor;

// Colour table (0x561238) of the front-end unit; its static initialiser is in w/g36's unit.
// GLOBAL: LEGORACERS2 0x561238
unsigned int g_unk0x561238;

// ---- w/g22 (cSkelMobile stand-ins for g27 / g17 classes, ci-game) ----

// Provisional stand-ins for code of other units (g17 / g27's generalmobile and skeleton units);
// see skelmobile.h.

// (stand-in for 0x4c1ee0, annotated elsewhere: cSkeleton / cMobileBody / sUnk0x4faef0Owner)
cSkelBase::cSkelBase(void* p_desc) : cObject(9, 0, 0)
{
}

// GLOBAL: LEGORACERS2 0x579118
float g_unk0x579118;


// STUB: LEGORACERS2 0x4a6440
sSkelRecord* cSkelUnk54::FUN_004a6440()
{
	return 0;
}

// (0x4c1f50 ..: the skeleton base class virtuals are inline in skelmobile.h)

// STUB: LEGORACERS2 0x448750
void sUnk0x448750::FUN_00448750(int p_index, float p_value)
{
}

// STUB: LEGORACERS2 0x4be460
unsigned char* cUnk0x549dfcView::FUN_004be460(unsigned char* p_out, int p_a, int p_b, int p_c)
{
	return p_out;
}

// STUB: LEGORACERS2 0x4c75d0
void cUnk0x38::FUN_004c75d0(sModelBounds* p_bounds, float p_a, float p_b)
{
}

// STUB: LEGORACERS2 0x4c7700
void cUnk0x38::FUN_004c7700()
{
}

// w/g12: the voice tables of the voice player unit (.data; contents not extracted yet, zero here).
// GLOBAL: LEGORACERS2 0x5436e0
sVoiceSet g_unk0x5436e0[6];
// GLOBAL: LEGORACERS2 0x543730
int g_unk0x543730[0x40 * 5];
// GLOBAL: LEGORACERS2 0x543c14
int g_unk0x543c14[27];
// GLOBAL: LEGORACERS2 0x543c80
int g_unk0x543c80;
// GLOBAL: LEGORACERS2 0x543c84
int g_unk0x543c84[9];
// GLOBAL: LEGORACERS2 0x543ca8
int g_unk0x543ca8;
// GLOBAL: LEGORACERS2 0x543cac
int g_unk0x543cac[8];
// GLOBAL: LEGORACERS2 0x543ccc
int g_unk0x543ccc;
// GLOBAL: LEGORACERS2 0x543cd0
int g_unk0x543cd0[8];
// GLOBAL: LEGORACERS2 0x543cf0
int g_unk0x543cf0;
// GLOBAL: LEGORACERS2 0x543cf4
int g_unk0x543cf4[16];
// GLOBAL: LEGORACERS2 0x543d34
int g_unk0x543d34;
// GLOBAL: LEGORACERS2 0x543d38
int g_unk0x543d38;
// GLOBAL: LEGORACERS2 0x570c54
int g_unk0x570c54[1];

// w/g12: the Berg's body description (filled by the static initialiser 0x43dee0, not written yet).
// GLOBAL: LEGORACERS2 0x56cdb8
sGeneralMobileDesc g_unk0x56cdb8;

// ---- w/g15 (gameprogress.cpp, cineslot.cpp, cinespline.cpp) ----
// GLOBAL: LEGORACERS2 0x53eb08
const char* g_progressMovies[5] = {
	"Game Data\\Movies\\test2.mpg", "Game Data\\Movies\\ARCTIC.mpg", "Game Data\\Movies\\DINO.mpg",
	"Game Data\\Movies\\MARS.mpg", "Game Data\\Movies\\XALAX.mpg"
};

// STUB: LEGORACERS2 0x43c190
void cSaveTracked::FUN_0043c190() {}

// STUB: LEGORACERS2 0x429790
void cHudResources::FUN_00429790(const char* p_file) {}

// STUB: LEGORACERS2 0x433130
void cHud::FUN_00433130() {}

// STUB: LEGORACERS2 0x40e970
void sUnk0x554474::FUN_0040e970(int p_a) {}

// GLOBAL: LEGORACERS2 0x543638
extern const float g_unk0x543638 = 0.5f;

// GLOBAL: LEGORACERS2 0x5435c4
cCinematicCamera* g_unk0x5435c4;

// STUB: LEGORACERS2 0x4d1a20
float cUnk0x4d1d90::FUN_004d1a20() { return 0; }

// STUB: LEGORACERS2 0x4d1a70
float cUnk0x4d1d90::FUN_004d1a70() { return 0; }

// STUB: LEGORACERS2 0x4d1aa0
float cUnk0x4d1d90::FUN_004d1aa0(int, float, int, int) { return 0; }

// Shared bare ret at 0x479030 (annotated elsewhere).
void sCineSlot::FUN_00479030() {}

// ---- w/g41 (carbuilderscreen.cpp): data read from the original exe ----
// GLOBAL: LEGORACERS2 0x53ee34
int g_unk0x53ee34[5] = { 7, 8, 7, 8, 6 };

// GLOBAL: LEGORACERS2 0x53ee48
int g_unk0x53ee48[5] = { 0, 7, 16, 23, 31 };

// .bss (filled at run time).
// GLOBAL: LEGORACERS2 0x56d998
char g_unk0x56d998[14][0x80];

// Float pairs (copied as raw dwords).
// GLOBAL: LEGORACERS2 0x5327d0
int g_unk0x5327d0[74] = {
	0x3f99999a, 0x0, 0x3f800000, 0x3f000000, 0x3f800000, 0x3f333333, 0x3fb33333, 0x3e4ccccd,
	0x3f666666, 0x0, 0x3f800000, 0x0, 0x3f666666, 0x3f99999a, 0x3fa66666, 0x3f000000,
	0x3fa66666, 0x3e4ccccd, 0x3f800000, 0x0, 0x3f800000, 0x0, 0x3f800000, 0x3f19999a,
	0x3f800000, 0x3f19999a, 0x3f666666, 0x0, 0x3f666666, 0x3fe66666, 0x3fa66666, 0x3e4ccccd,
	0x3fa66666, 0x3e99999a, 0x3fa66666, 0x3ecccccd, 0x3f800000, 0x3ecccccd, 0x3f800000, 0x0,
	0x3f8ccccd, 0x3f000000, 0x3f8ccccd, 0x3f800000, 0x3f800000, 0x0, 0x3fb33333, 0x3e4ccccd,
	0x3fc00000, 0x3f000000, 0x3f99999a, 0x3e4ccccd, 0x3f99999a, 0x0, 0x3f8ccccd, 0xbe99999a,
	0x3fc00000, 0x0, 0x3f99999a, 0x3e99999a, 0x3f99999a, 0x3ecccccd, 0x3fa66666, 0x3f4ccccd,
	0x3f99999a, 0x3f000000, 0x3f8ccccd, 0xbdcccccd, 0x3f8ccccd, 0x3e4ccccd, 0x3f8ccccd, 0x3dcccccd,
	0x3f800000, 0x3e99999a,
};

// GLOBAL: LEGORACERS2 0x5328f8
int g_unk0x5328f8 = 0x3f4ccccd; // 0.8f

// GLOBAL: LEGORACERS2 0x5328fc
int g_unk0x5328fc = 0xbecccccd; // -0.4f

// w/g49: the pickup effect slots that are not decompiled yet (unannotated placeholders; the
// vtables 0x5341b8 / 0x5341a4 are annotated in pickupmanager.h).
void cPickupFxA::VTable0x00() {}
int cPickupFxA::VTable0x04() { return 1; }
void cPickupFxA::VTable0x0c(cObject* p_object) {}
void cPickupFxB::VTable0x00() {}
void cPickupFxB::VTable0x0c(cObject* p_object) {}
