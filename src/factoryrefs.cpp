// One compilation unit (0x49a470 - 0x49a5ef): the maths.h 2 pi initialiser (0x49a470/0x49a480,
// compiler-generated, pi at 0x534978) and ForceGameObjectLinking.
#include "speedconv.h"
#include "factoryrefs.h"
#include "objectfactory.h"
#include "gamemanager.h"
#include "carai.h"
#include "bonusai.h"
#include "mapmarker.h"
#include "cinematiccamera.h"
#include "awarddisplay.h"
#include "goldenbrick.h"
#include "scripttrigger.h"
#include "sunflare.h"
#include "worldrain.h"
#include "worldsnow.h"
#include "clouds.h"
#include "legoterrain.h"
#include "legostomper.h"
#include "bonuspickup.h"
#include "thepits.h"
#include "minifigfactory.h"
#include "mechai.h"
#include "aicontroller.h"
#include "geyser.h"
#include "firework.h"
#include "thrustermobile.h"
#include "reverb.h"
#include "flare.h"
#include "laser.h"
#include "bonusvortex.h"
#include "boulderspitter.h"
#include "shootingstars.h"


// Calls slot 2 (0x403910, return 0, in the vtables checked) of 31 object factories; probably there
// to make the linker keep the factories and their units.
// Called from 0x4a35e1 (cObjectList).
// FUNCTION: LEGORACERS2 0x49a490
void ForceGameObjectLinking()
{
	gTheGameManager.FUN_00479030();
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
	pRegisterThrusterMobile->GetVersionNum();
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
