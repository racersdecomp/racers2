// One compilation unit (0x4e7060 - 0x4e719f): the maths.h 2 pi initialiser (0x4e7060/0x4e7070,
// compiler-generated, pi at 0x536cb4) and ForceEngineObjectLinking.
#include "speedconv.h"
#include "enginefactoryrefs.h"

#include "maths.h"

#include "factoryrefs.h"
#include "particlepool.h"
#include "objectfactory.h"
#include "layermanager.h"
#include "spinner.h"
#include "spline.h"
#include "splinelinker.h"
#include "spotlightlinker.h"
#include "splineskeleton.h"
#include "watersheet.h"
#include "waterfall.h"
#include "watercourse.h"
#include "surfacemanager.h"
#include "light.h"
#include "soundfactory.h"
#include "generalmobile.h"
#include "generalstatic.h"
#include "skybox.h"
#include "skeleton.h"
#include "checkpoint.h"
#include "wheel.h"
#include "sea.h"
#include "lightning.h"

// Calls slot 2 (return 0) of 25 engine object factories, like ForceGameObjectLinking does for the game's
// factories; probably there to make the linker keep the factories and their units.
// Called from cObjectList::InitialiseAllObjects.
// FUNCTION: LEGORACERS2 0x4e7080
void ForceEngineObjectLinking()
{
	gParticleManager.DontUnlinkMe();
	pRegisterLayerManager->GetVersionNum();
	pRegisterSpinner->GetVersionNum();
	pRegisterSpline->GetVersionNum();
	pRegisterSplineLinker->GetVersionNum();
	pRegisterSpotLightLinker->GetVersionNum();
	pRegisterSplineSkeleton->GetVersionNum();
	pRegisterWaterSheet->GetVersionNum();
	pRegisterWaterFall->GetVersionNum();
	pRegisterWaterCourse->GetVersionNum();
	pRegisterSurfaceManager->GetVersionNum();
	pRegisterLightDir->GetVersionNum();
	pRegisterLightSpot->GetVersionNum();
	pRegisterLightPoint->GetVersionNum();
	pRegisterModelAndSpotLight->GetVersionNum();
	pRegisterSound->GetVersionNum();
	pRegisterGenMobile->GetVersionNum();
	pRegisterGenStatic->GetVersionNum();
	pRegisterMergedGenStatic->GetVersionNum();
	pRegisterSkyBox->GetVersionNum();
	pRegisterSkeleton->GetVersionNum();
	pRegisterCheckPoint->GetVersionNum();
	pRegisterCheckPointSupervisor->GetVersionNum();
	pRegisterWheel->GetVersionNum();
	pRegisterSea->GetVersionNum();
	pRegisterLightning->GetVersionNum();
}
