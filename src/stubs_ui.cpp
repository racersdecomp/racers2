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
#include "hud.h"
#include "frontend.h"




// STUB: LEGORACERS2 0x4059a0
int FUN_004059a0(const char* p_a, const char* p_b)
{
	return 0;
}

// STUB: LEGORACERS2 0x406040
cGmObj0x80::cGmObj0x80(sObjectDescHeader* p_desc) : cObject(9, (sObjectDesc*) p_desc, 0) {}

// STUB: LEGORACERS2 0x406930
void cGfG554478::FUN_00406930()
{
}

// STUB: LEGORACERS2 0x40b9c0
cGmObj0x7c::cGmObj0x7c(sObjectDescHeader* p_desc) : cObject(9, (sObjectDesc*) p_desc, 0) {}

// STUB: LEGORACERS2 0x40e830
void cGfG554474::FUN_0040e830(int p_a)
{
}

// STUB: LEGORACERS2 0x40e870
void cGfG554474::FUN_0040e870(int p_a, int p_b, int p_c)
{
}

// STUB: LEGORACERS2 0x40eb40
void cGmObj0x7c::FUN_0040eb40() {}

// STUB: LEGORACERS2 0x40eb50
void cGmObj0x7c::FUN_0040eb50() {}

// STUB: LEGORACERS2 0x4122d0
cGfMenuC::cGfMenuC()
{
}

// STUB: LEGORACERS2 0x412300
void cGfMenuC::FUN_00412300()
{
}

// STUB: LEGORACERS2 0x412360
void cGfMenuC::FUN_00412360()
{
}

// STUB: LEGORACERS2 0x412390
void cGfMenuC::FUN_00412390()
{
}

// STUB: LEGORACERS2 0x4123b0
void cGfMenuC::FUN_004123b0()
{
}

// STUB: LEGORACERS2 0x412770
void cGfMenuC::FUN_00412770(float p_time)
{
}

// STUB: LEGORACERS2 0x412f20
void cGfMenuC::FUN_00412f20(int p_a)
{
}

// STUB: LEGORACERS2 0x419410
void cGfMenuB::FUN_00419410()
{
}

// STUB: LEGORACERS2 0x419470
void cGfMenuB::FUN_00419470()
{
}

// STUB: LEGORACERS2 0x419520
void cGfMenuB::FUN_00419520(float p_time)
{
}

// STUB: LEGORACERS2 0x419680
void cGfMenuB::FUN_00419680(int p_a)
{
}

// 0x41c3f0 is cFrontEnd::VTable0x50 (frontend.cpp; this slot points at the same folded body): unannotated.
void cBonusAIObject::VTable0x54() {}

// STUB: LEGORACERS2 0x438540
void cUnk0x438fd0Bubble::FUN_00438540()
{
}

// STUB: LEGORACERS2 0x438e50
cTextBoxManager::cTextBoxManager(sObjectDesc* p_desc) : cObject(9, p_desc, 0) {}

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

// STUB: LEGORACERS2 0x44df70
void cGfG554494::FUN_0044df70(const char* p_name, void* p_out)
{
}

// STUB: LEGORACERS2 0x44e210
void cGfG554494::FUN_0044e210()
{
}

// STUB: LEGORACERS2 0x44e290
void cGfG554494::FUN_0044e290()
{
}

// STUB: LEGORACERS2 0x4534b0
void cBonusAIObject::VTable0x68() {}

// STUB: LEGORACERS2 0x45f610
void cGameManager::FUN_0045f610() {}

// STUB: LEGORACERS2 0x45f6c0
void cGameManager::FUN_0045f6c0() {}

// STUB: LEGORACERS2 0x463f40
void cGfScreen70::FUN_00463f40(sFont* p_font)
{
}

// STUB: LEGORACERS2 0x464240
int cGfScreen70::FUN_00464240(float p_time, cGfInput* p_input)
{
	return 0;
}

// STUB: LEGORACERS2 0x4644d0
void cGfScreen70::FUN_004644d0(int p_a)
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

// STUB: LEGORACERS2 0x467ba0
void cCarBuilderScreen::FUN_00467ba0(sFont* p_font, int p_a)
{
}

// STUB: LEGORACERS2 0x467ff0
void cCarBuilderScreen::FUN_00467ff0(int p_a, int p_b, int p_c)
{
}

// STUB: LEGORACERS2 0x468350
int cCarBuilderScreen::FUN_00468350(float p_time, cInputState* p_input)
{
	return 0;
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

// Colour table (0x561238) of the front-end unit; its static initialiser is in w/g36's unit.
// ---- w/g22 (cSkelMobile stand-ins for g27 / g17 classes, ci-game) ----

// Provisional stand-ins for code of other units (g17 / g27's generalmobile and skeleton units);
// see skelmobile.h.

// (stand-in for 0x4c1ee0, annotated elsewhere: cSkeleton / cMobileBody / sUnk0x4faef0Owner)
cSkelBase::cSkelBase(void* p_desc) : cObject(9, 0, 0)
{
}


// (0x4c1f50 ..: the skeleton base class virtuals are inline in skelmobile.h)

// STUB: LEGORACERS2 0x4be460
unsigned char* cUnk0x549dfcView::FUN_004be460(unsigned char* p_out, int p_a, int p_b, int p_c)
{
	return p_out;
}

// STUB: LEGORACERS2 0x4bec30
void cGfDisplayView::FUN_004bec30(int p_a, int p_b, int p_c)
{
}

// w/g12's voice tables 0x5436e0 / 0x543730 are u16's g_textBoxVoices / g_textBoxSpeakers (stubs_u16.cpp, voiceplayer.h).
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

// STUB: LEGORACERS2 0x40e970
void sUnk0x554474::FUN_0040e970(int p_a) {}

// GLOBAL: LEGORACERS2 0x543638
extern const float g_unk0x543638 = 0.5f;

// Shared bare ret at 0x479030 (annotated elsewhere).
void sCineSlot::FUN_00479030() {}

// ---- w/g41 (carbuilderscreen.cpp): data read from the original exe ----
// GLOBAL: LEGORACERS2 0x53ee34
int g_unk0x53ee34[5] = { 7, 8, 7, 8, 6 };

// GLOBAL: LEGORACERS2 0x53ee48
int g_unk0x53ee48[5] = { 0, 7, 16, 23, 31 };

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
// ---- w/g38 (gameflow.cpp): tables read from the original exe ----
// GLOBAL: LEGORACERS2 0x53ed54
const char* g_unk0x53ed54[0x38] = {
	"Game Data\\sounds\\front end\\Select.vag",
	"Game Data\\sounds\\front end\\Cancel.vag",
	"Game Data\\sounds\\front end\\Invalid.vag",
	"Game Data\\sounds\\front end\\Horizont.vag",
	"Game Data\\sounds\\voices\\special\\1LAUGH1.vag",
	"Game Data\\sounds\\front end\\Updown.vag",
	"Game Data\\sounds\\front end\\Rotate.vag",
	"Game Data\\sounds\\front end\\Newbrick.vag",
	"Game Data\\sounds\\front end\\Delete.vag",
	"Game Data\\sounds\\front end\\Cycle.vag",
	"Game Data\\Car Builder\\Sandy\\Police car.ccd",
	"Game Data\\Car Builder\\Sandy\\Beach Buggy.ccd",
	"Game Data\\Car Builder\\Sandy\\CG4x4.ccd",
	"Game Data\\Car Builder\\Sandy\\Dump Truck.ccd",
	"Game Data\\Car Builder\\Sandy\\Fire Truck.ccd",
	"Game Data\\Car Builder\\Sandy\\Post Van.ccd",
	"Game Data\\Car Builder\\Sandy\\Digger.ccd",
	"Game Data\\Car Builder\\Arctic\\Snow buggy.ccd",
	"Game Data\\Car Builder\\Arctic\\Polar Scout.ccd",
	"Game Data\\Car Builder\\Arctic\\Small skidoo.ccd",
	"Game Data\\Car Builder\\Arctic\\Mid skidoo.ccd",
	"Game Data\\Car Builder\\Arctic\\Outpost Vehicle.ccd",
	"Game Data\\Car Builder\\Arctic\\Snow Plough.ccd",
	"Game Data\\Car Builder\\Arctic\\Arm Vehicle.ccd",
	"Game Data\\Car Builder\\Arctic\\Arctic surfer.ccd",
	"Game Data\\Car Builder\\Adventure\\Bugatti.ccd",
	"Game Data\\Car Builder\\Adventure\\Brown Pickup.ccd",
	"Game Data\\Car Builder\\Adventure\\Dino Catcher.ccd",
	"Game Data\\Car Builder\\Adventure\\Jeep.ccd",
	"Game Data\\Car Builder\\Adventure\\Cat Truck.ccd",
	"Game Data\\Car Builder\\Adventure\\Dino Chase Car.ccd",
	"Game Data\\Car Builder\\Adventure\\Truck.ccd",
	"Game Data\\Car Builder\\Adventure\\TriTruck.ccd",
	"Game Data\\Car Builder\\Mars\\ATV.ccd",
	"Game Data\\Car Builder\\Mars\\Buggy1.ccd",
	"Game Data\\Car Builder\\Mars\\Buggy2.ccd",
	"Game Data\\Car Builder\\Mars\\Hover1.ccd",
	"Game Data\\Car Builder\\Mars\\Hover2.ccd",
	"Game Data\\Car Builder\\Mars\\Hover3.ccd",
	"Game Data\\Car Builder\\Mars\\Moon Rover.ccd",
	"Game Data\\Car Builder\\Mars\\Moon Rover2.ccd",
	"Game Data\\Car Builder\\CarCraze\\Xalax1.ccd",
	"Game Data\\Car Builder\\CarCraze\\Xalax2.ccd",
	"Game Data\\Car Builder\\CarCraze\\Xalax3.ccd",
	"Game Data\\Car Builder\\CarCraze\\Xalax4.ccd",
	"Game Data\\Car Builder\\CarCraze\\Xalax5.ccd",
	"Game Data\\Car Builder\\CarCraze\\Xalax6.ccd",
	"Game Data\\Car Builder\\CarCraze\\Rocket Racer.ccd",
	"Game Data\\Car Builder\\CarCraze\\Chill.ccd",
	"Game Data\\Car Builder\\CarCraze\\Duster.ccd",
	"Game Data\\Car Builder\\CarCraze\\Freeze.ccd",
	"Game Data\\Car Builder\\CarCraze\\Ghost.ccd",
	"Game Data\\Car Builder\\CarCraze\\Lightor.ccd",
	"Game Data\\Car Builder\\CarCraze\\Snake.ccd",
	"Game Data\\Car Builder\\CarCraze\\Warrior.ccd",
	"Game Data\\Car Builder\\Sandy\\Bonus Car.ccd",
};

// GLOBAL: LEGORACERS2 0x53ee64
int g_unk0x53ee64[25] = { 2, 2, 3, 3, 3, 0, 2, 3, 3, 3, 2, 3, 2, 2, 2, 2, 3, 3, 3, 3, 3, 3, 4, 3, 4 };

// GLOBAL: LEGORACERS2 0x53eed4
int g_unk0x53eed4[8] = { 0, 5, 2, 1, 3, 7, 6, 4 };

// GLOBAL: LEGORACERS2 0x53eef4
int g_unk0x53eef4[8] = { 53, 54, 55, 56, 57, 58, 59, 60 };

// GLOBAL: LEGORACERS2 0x543734
sGfCharacter g_unk0x543734[0x36] = {
	{ "sparky", -2, { 487, -1, 2 } },
	{ "mr cunningham", -2, { 488, 52, 1 } },
	{ "pippin", -2, { 489, -1, 2 } },
	{ "baron rosso", -2, { 226, 56, 2 } },
	{ "johnny thunder", -2, { 490, -1, 3 } },
	{ "cassiopeia", -2, { 491, -1, 2 } },
	{ "mac", -2, { 492, -1, 2 } },
	{ "frankie solido", -2, { 210, 65, 2 } },
	{ "workman2", 6, { 205, 63, 2 } },
	{ "postman", 5, { 206, 62, 2 } },
	{ "fireman", 4, { 207, 64, 2 } },
	{ "policeman", 0, { 204, 67, 2 } },
	{ "workman1", 3, { 211, 69, 2 } },
	{ "workman3", 3, { 203, 66, 2 } },
	{ "professor", -1, { 212, 68, 2 } },
	{ "foreman", -1, { 208, 60, 2 } },
	{ "doctor", -1, { 209, 61, 1 } },
	{ "nurse", -1, { 213, 59, 2 } },
	{ "lighthouse keeper", -1, { 214, 71, 1 } },
	{ "Jan", -1, { 215, 72, 1 } },
	{ "Gillian", -1, { 216, 73, 1 } },
	{ "Suzie", -1, { 217, 70, 2 } },
	{ "Steve", 1, { 218, 78, 2 } },
	{ "generic male1", -1, { 219, 79, 2 } },
	{ "generic male2", -1, { 220, 80, 2 } },
	{ "generic male3", -1, { 221, 75, 1 } },
	{ "generic female1", -1, { 222, 76, 1 } },
	{ "generic female2", -1, { 223, 77, 1 } },
	{ "generic female3", -1, { 224, 58, 2 } },
	{ "coastguard", 2, { 493, 74, 2 } },
	{ "fisherman", -1, { 494, 57, 2 } },
	{ "sam sanister", 15, { 495, 53, 2 } },
	{ "slyboots", 16, { 496, 51, 2 } },
	{ "achu", 18, { 497, 54, 2 } },
	{ "tribesman1", 21, { 498, 55, 2 } },
	{ "tribesman2", 19, { 225, 50, 1 } },
	{ "alexis sanister", 20, { 499, 99, 2 } },
	{ "mike", 17, { 500, 89, 0 } },
	{ "", -1, { 501, 86, 2 } },
	{ "eskimo1", 7, { 502, 87, 2 } },
	{ "eskimo2", 8, { 503, 85, 2 } },
	{ "ross", 11, { 504, 84, 2 } },
	{ "crystal", 13, { 505, 83, 2 } },
	{ "cosmo", 9, { 506, 88, 2 } },
	{ "scooter", 12, { 263, 82, 2 } },
	{ "arctic doc", 10, { 265, 94, 3 } },
	{ "rigel", 23, { 262, 93, 2 } },
	{ "bb", 24, { 507, 92, 2 } },
	{ "doc", 25, { 264, 90, 3 } },
	{ "vega", 30, { 266, 91, 3 } },
	{ "altair", 27, { 508, 97, 3 } },
	{ "scientist", 28, { 509, 98, 3 } },
	{ "antares", 29, { 510, 95, 2 } },
	{ "rocket racer", 37, { 511, -1, 4 } },
};

// w/g38: .bss of the game flow unit (save buffer, checksums) and other units' globals it reads.
// GLOBAL: LEGORACERS2 0x561b60
sGfSaveBuf g_unk0x561b60;

// GLOBAL: LEGORACERS2 0x569b14
unsigned int g_unk0x569b14;

// GLOBAL: LEGORACERS2 0x569b18
int g_unk0x569b18;

// GLOBAL: LEGORACERS2 0x569b1c
sGfBlockB g_unk0x569b1c;

// GLOBAL: LEGORACERS2 0x56b94c
int g_unk0x56b94c;

// GLOBAL: LEGORACERS2 0x56b950
int g_unk0x56b950;

// GLOBAL: LEGORACERS2 0x53eecc
const char* g_unk0x53eecc = "Saved Games";

// GLOBAL: LEGORACERS2 0x53eed0
const char* g_unk0x53eed0 = "GameSave";

// STUB: LEGORACERS2 0x409180
int cUniqueBricks::VTable0x50()
{
	return sizeof(*this);
}

// The four 0x28-byte records of a brick: the shared empty constructor 0x409190 (annotated as
// sVec2::sVec2 in stubs.cpp).
sUniqueBrickUnk0x28::sUniqueBrickUnk0x28() {}

// Callees of the HUD unit (w/g40, hud.cpp) that are not decompiled yet.

// STUB: LEGORACERS2 0x406980
int cUnk0x554478::FUN_00406980(cObject* p_car)
{
	return 0;
}

// STUB: LEGORACERS2 0x4067e0
cHudCar* cUnk0x554478::FUN_004067e0(cObject* p_car)
{
	return 0;
}

// STUB: LEGORACERS2 0x42d270
void cHudManager::FUN_0042d270() {}

// STUB: LEGORACERS2 0x42d6e0
void cHud::FUN_0042d6e0() {}

// Callees of the front-end unit (w/g36, frontend.cpp) that are not decompiled yet.

// STUB: LEGORACERS2 0x4194c0
void cGfMenuB::FUN_004194c0(int p_mode) {}

// STUB: LEGORACERS2 0x4194f0
void cGfMenuB::FUN_004194f0() {}

// STUB: LEGORACERS2 0x4243b0
sPageFlag::sPageFlag() : cMenuItem(-1) {}

// STUB: LEGORACERS2 0x424430
void sPageFlag::FUN_00424430(int p_a, sVec2* p_pos, const void* p_data, int p_b) {}

// STUB: LEGORACERS2 0x425460
int sPageFlag::FUN_00425460()
{
	return 0;
}

// STUB: LEGORACERS2 0x419cb0
void cMenuVolume::FUN_00419cb0(int p_id, const sVec2* p_pos, float p_value, int p_flags, float p_step) {}

// STUB: LEGORACERS2 0x41a340
void cMenuSlider::FUN_0041a340(int p_id, const sVec2* p_pos, float p_value, float p_step, const void* p_labels,
	int p_leftText, int p_rightText, float p_speed)
{
}

// STUB: LEGORACERS2 0x41b0d0
void cMenuChoice2::FUN_0041b0d0(int p_id, const sVec2* p_pos, int p_selected, int p_a, int p_b, int p_textA,
	int p_textB, float p_width, int p_d, int p_wrap)
{
}

// STUB: LEGORACERS2 0x4b9280
int cUnk0x54a330::FUN_004b9280()
{
	return 0;
}

// 0x406cd0 (a folded `return 1; ret 4`, annotated as cAttractMode::FUN_00406cd0) as the front-end calls it.
int sFeObj78::FUN_00406cd0(int p_a)
{
	return 1;
}

// DEBT (ci-ui merge): minifig.h's cMiniFigBase stands in for skelmobile.h cSkelMobile, whose real
// constructor is 0x452460 (annotated in skelmobile.cpp). Until cMiniFigPart derives from cSkelMobile
// this unannotated stand-in only runs the cUnk0x5308d0 part.
cMiniFigBase::cMiniFigBase(sGeneralMobileDesc* p_desc) : cUnk0x5308d0(0, p_desc) {}
