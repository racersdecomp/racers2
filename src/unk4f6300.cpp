#include "speedconv.h"
#include "controller.h"
#include "model.h"
#include "app.h"
#include "memmanager.h"
#include "objectlist.h"
#include "stubs.h"
#include "initengine.h"

void FUN_004af360(); // sound manager shutdown (soundmanager.cpp)

// Unit 0x4f6300: only the start-up check below (called from WinMain, winmain.cpp).

// Sets the display up, starts the controller input manager and the controller polling clock.
// FUNCTION: LEGORACERS2 0x4f6310
int InitialiseEngine()
{
	if (!gpRenderer->InitialiseGeneric()) {
		return 0;
	}

	if (!gpInputSystem->VTable0x04()) {
		return 0;
	}

	gpControlInterface->Initialise(cAtomPhysics::PhysicsFPS, cApplication::GetApp()->GetVersionNum());
	return 1;
}

// Shut the engine down: memory manager, object list, sound, controllers, input and renderer.
// FUNCTION: LEGORACERS2 0x4f6360
void ShutDownEngine()
{
	cMemorySystem::GetMemorySys()->SetEngineShutDown();
	AppShutDown();
	FUN_004af360();
	gpControlInterface->FUN_004b7d40();
	gpInputSystem->VTable0x08();
	gpRenderer->FUN_004be330();
}
