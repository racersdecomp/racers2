// One compilation unit (0x49a470 - 0x49a5ef): the maths.h 2 pi initialiser (0x49a470/0x49a480,
// compiler-generated, pi at 0x534978) and FUN_0049a490.
#include "speedconv.h"
#include "factoryrefs.h"

#include "stubs.h"
#include "objectfactory.h"
#include "gmglobals.h"
#include "gamemanager.h"

extern cObjectFactory* g_unk0x543590; // cCarAIObject
extern cObjectFactory* g_unk0x543578; // cBonusAIObject
extern cObjectFactory* g_unk0x53fb90; // cMapMarker
extern cObjectFactory* g_unk0x5435bc; // cCinematicCamera
extern cObjectFactory* g_unk0x5435c0; // cCinematicTarget
extern cObjectFactory* g_unk0x541b64; // cAwardDisplay
extern cObjectFactory* g_unk0x541e68; // cGoldenBrick
extern cObjectFactory* g_unk0x54868c; // cScriptTrigger
extern cObjectFactory* g_unk0x547248; // cSunFlare
extern cObjectFactory* g_unk0x546fc4; // cWorldRainManager
extern cObjectFactory* g_unk0x54714c; // cWorldSnowManager
extern cObjectFactory* g_unk0x546fb8; // cClouds
extern cObjectFactory* g_unk0x542ee0; // cLegoTerrain
extern cObjectFactory* g_unk0x5490ec; // cLegoStomperMech
extern cObjectFactory* g_unk0x549334; // cBonusPickup
extern cObjectFactory* g_unk0x543508; // cThePits
extern cObjectFactory* g_unk0x541fec; // cLegoMiniFig
extern cObjectFactory* g_unk0x5435a8; // cMechAIObject
extern cObjectFactory* g_unk0x543560; // cLegoBergRacer
extern cObjectFactory* g_unk0x5477e0; // cGeyserObject
extern cObjectFactory* g_unk0x5475d0; // cFireWork
extern cObjectFactory* g_unk0x543518; // cThrusterMobile
extern cObjectFactory* g_unk0x542260; // cReverbArea
extern cObjectFactory* g_unk0x542264; // cReverbGateway
extern cObjectFactory* g_unk0x54220c; // cFlare
extern cObjectFactory* g_unk0x542210; // cFlareCircle
extern cObjectFactory* g_unk0x5478ec; // cLaserEffect
extern cObjectFactory* g_unk0x542268; // cReverbInit
extern cObjectFactory* pRegisterBonusVortex; // cBonusVortex
extern cObjectFactory* g_unk0x547358; // cBoulderSpitter
extern cObjectFactory* g_unk0x5478f8; // cShootingStars

// Calls slot 2 (0x403910, return 0, in the vtables checked) of 31 object factories; probably there
// to make the linker keep the factories and their units.
// Called from 0x4a35e1 (cObjectList).
// FUNCTION: LEGORACERS2 0x49a490
void FUN_0049a490()
{
	g_unk0x5543f8.FUN_00479030();
	g_unk0x543590->GetVersionNum();
	g_unk0x543578->GetVersionNum();
	g_unk0x53fb90->GetVersionNum();
	g_unk0x5435bc->GetVersionNum();
	g_unk0x5435c0->GetVersionNum();
	g_unk0x541b64->GetVersionNum();
	g_unk0x541e68->GetVersionNum();
	g_unk0x54868c->GetVersionNum();
	g_unk0x547248->GetVersionNum();
	g_unk0x546fc4->GetVersionNum();
	g_unk0x54714c->GetVersionNum();
	g_unk0x546fb8->GetVersionNum();
	g_unk0x542ee0->GetVersionNum();
	g_unk0x5490ec->GetVersionNum();
	g_unk0x549334->GetVersionNum();
	g_unk0x543508->GetVersionNum();
	g_unk0x541fec->GetVersionNum();
	g_unk0x5435a8->GetVersionNum();
	g_unk0x543560->GetVersionNum();
	g_unk0x5477e0->GetVersionNum();
	g_unk0x5475d0->GetVersionNum();
	g_unk0x543518->GetVersionNum();
	g_unk0x542260->GetVersionNum();
	g_unk0x542264->GetVersionNum();
	g_unk0x54220c->GetVersionNum();
	g_unk0x542210->GetVersionNum();
	g_unk0x5478ec->GetVersionNum();
	g_unk0x542268->GetVersionNum();
	pRegisterBonusVortex->GetVersionNum();
	g_unk0x547358->GetVersionNum();
	g_unk0x5478f8->GetVersionNum();
}
