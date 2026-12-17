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
	pCarAIObj->GetVersionNum();
	pBonusAIObj->GetVersionNum();
	pRegisterMapMarker->GetVersionNum();
	pRegisterCamera->GetVersionNum();
	pRegisterCameraTarget->GetVersionNum();
	pRegisterAwardDisplay->GetVersionNum();
	pRegisterGoldenBrick->GetVersionNum();
	pRegisterScriptTrigger->GetVersionNum();
	pRegisterSunFlare->GetVersionNum();
	pRegisterWorldRain->GetVersionNum();
	pRegisterWorldSnow->GetVersionNum();
	pRegisterClouds->GetVersionNum();
	pRegisterLegoTerrain->GetVersionNum();
	pRegisterLegoStomperMech->GetVersionNum();
	pRegisterBonusPickup->GetVersionNum();
	pRegisterThePits->GetVersionNum();
	pRegisterMiniFig->GetVersionNum();
	pMechAIObj->GetVersionNum();
	pBergAIObj->GetVersionNum();
	pRegisterGeyser->GetVersionNum();
	pRegisterFireWork->GetVersionNum();
	pRegisterThrusterMobile->GetVersionNum();
	pRegisterReverbArea->GetVersionNum();
	pRegisterReverbGateway->GetVersionNum();
	pRegisterFlare->GetVersionNum();
	pRegisterFlareCircle->GetVersionNum();
	pRegisterLaser->GetVersionNum();
	pRegisterReverbInit->GetVersionNum();
	pRegisterBonusVortex->GetVersionNum();
	pRegisterBoulderSpitter->GetVersionNum();
	pRegisterShootingStars->GetVersionNum();
}
