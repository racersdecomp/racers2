#ifndef ENGINEFACTORYREFS_H
#define ENGINEFACTORYREFS_H

#include "stubs.h"
#include "objectfactory.h"

// Pointers to the engine's object factories (each defined in its factory's unit).
extern cObjectFactory* g_unk0x54af24; // "cLayerManager"
extern cObjectFactory* g_unk0x54accc; // "cSpinner"
extern cObjectFactory* g_unk0x54ab28; // "cSpline"
extern cObjectFactory* g_unk0x54acb8; // "cSplineLinker"
extern cObjectFactory* g_unk0x54ba8c; // "cSpotLightLinker"
extern cObjectFactory* g_unk0x54aca4; // "cSplineSkeleton"
extern cObjectFactory* g_unk0x54b940; // "cWaterSheet"
extern cObjectFactory* g_unk0x54aaa0; // "cWaterFall"
extern cObjectFactory* g_unk0x54ba5c; // "cWaterCourse"
extern cObjectFactory* g_unk0x54af40; // "cSurfaceManager"
extern cObjectFactory* g_unk0x54b9d8; // "cDirectionalLight"
extern cObjectFactory* g_unk0x54b9e0; // "cSpotLight"
extern cObjectFactory* g_unk0x54b9dc; // "cPointLight"
extern cObjectFactory* g_unk0x54b9e4; // "cModelAndSpotLight"
extern cObjectFactory* g_unk0x54b9cc; // "Sound"
extern cObjectFactory* g_unk0x54a430; // "cGeneralMobile"
extern cObjectFactory* g_unk0x549a74; // "cGeneralStatic"
extern cObjectFactory* g_unk0x549a78; // "cMergedGeneralStatic"
extern cObjectFactory* g_unk0x54aff4; // "cSkyBox"
extern cObjectFactory* g_unk0x54a620; // "cSkeleton"
extern cObjectFactory* g_unk0x54a3e0; // "cCheckPoint"
extern cObjectFactory* g_unk0x54a3dc; // "cCheckPointSupervisor"
extern cObjectFactory* g_unk0x54aa94; // "cWheel"
extern cObjectFactory* g_unk0x54b9ac; // "cSea"
extern cObjectFactory* g_unk0x54b974; // "cLightning"

void FUN_004e7080();

#endif // ENGINEFACTORYREFS_H
