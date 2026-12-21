// One compilation unit (0x49a470 - 0x49a5ef): the maths.h 2 pi initialiser (0x49a470/0x49a480,
// compiler-generated, pi at 0x534978) and ForceGameObjectLinking.
#include "Engine/Core/Speed Conversion.h"
#include "Game Code/Ensure Objects Linked.h"
#include "Engine/Core/ClassRegister.h"
#include "Game Code/Game Control/Game Data.h"
#include "Game Code/AI/Car AI.h"
#include "Game Code/AI/Bonusgame AI.h"
#include "Game Code/Overlay/HUD Map.h"
#include "Game Code/Cinematics/CinematicCamera.h"
#include "Game Code/Foyer/Award Display.h"
#include "Game Code/Foyer/Golden Brick.h"
#include "Game Code/Scripting/Script Trigger.h"
#include "Game Code/Weather/Sunshine.h"
#include "Game Code/Weather/Rain.h"
#include "Game Code/Weather/Snow.h"
#include "Game Code/Weather/Clouds.h"
#include "Game Code/Game Objects/Lego Terrain.h"
#include "Game Code/Game Objects/Stomper Mech.h"
#include "Game Code/Bonus Games/Bonus Game Pickups.h"
#include "Game Code/Game Objects/The Pits.h"
#include "Game Code/Game Objects/CDF MiniFigs.h"
#include "Game Code/AI/Mech AI.h"
#include "Game Code/AI/Berg AI.h"
#include "Game Code/Effects/Geyser.h"
#include "Game Code/Effects/FireWorks.h"
#include "Game Code/Game Objects/Thruster Mobile.h"
#include "Game Code/Game Objects/cReverbArea.h"
#include "Game Code/Game Objects/cFlare.h"
#include "Game Code/Effects/Laser.h"
#include "Game Code/Foyer/Bonus Vortex.h"
#include "Game Code/Effects/Boulder Spitter.h"
#include "Game Code/Effects/Shooting Stars.h"


// Calls slot 2 (0x403910, return 0, in the vtables checked) of 31 object factories; probably there
// to make the linker keep the factories and their units.
// Called from 0x4a35e1 (cObjectList).
// FUNCTION: LEGORACERS2 0x49a490
void ForceGameObjectLinking()
{
	gTheGameManager.DontUnlinkMe();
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
