// One compilation unit (0x4e7060 - 0x4e719f): the maths.h 2 pi initialiser (0x4e7060/0x4e7070,
// compiler-generated, pi at 0x536cb4) and ForceEngineObjectLinking.
#include "Engine/Core/Speed Conversion.h"
#include "Engine/Core/Engine Linking.h"

#include "Engine/Core/maths.h"

#include "Game Code/Ensure Objects Linked.h"
#include "Engine/Render/Particles.h"
#include "Engine/Core/ClassRegister.h"
#include "Engine/Render/Layers.h"
#include "Engine/Objects/cSpinner.h"
#include "Engine/Splines/Splines.h"
#include "Engine/Splines/SplineLinker.h"
#include "Engine/Render/SpotLightLinker.h"
#include "Engine/Animation/SplineSkeleton.h"
#include "Engine/Terrain/Water.h"
#include "Engine/Terrain/Waterfalls.h"
#include "Engine/Terrain/Water Courses.h"
#include "Engine/Physics/Physical Surface Properties.h"
#include "Engine/Render/Lighting.h"
#include "Engine/Sound/cSound.h"
#include "Engine/Objects/GenMobile.h"
#include "Engine/Objects/GenStatic.h"
#include "Engine/Terrain/Skybox.h"
#include "Engine/Animation/skeleton.h"
#include "Engine/Objects/CheckPoint.h"
#include "Engine/Vehicles/Wheel.h"
#include "Engine/Terrain/Sea.h"
#include "Engine/Render/Lightning.h"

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
