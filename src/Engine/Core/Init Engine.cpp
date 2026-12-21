#include "Engine/Core/Speed Conversion.h"
#include "Engine/Input/Control Generic.h"
#include "Engine/Render/Models.h"
#include "Game Code/Load World.h"
#include "Engine/Core/Memory.h"
#include "Engine/Objects/Object Control.h"
#include "Engine/Core/Init Engine.h"
#include "Engine/Sound/PC Sound Engine.h"


// Unit 0x4f6300: only the start-up check below (called from WinMain, WinMain.cpp).

// Sets the display up, starts the controller input manager and the controller polling clock.
// FUNCTION: LEGORACERS2 0x4f6310
int InitialiseEngine()
{
	if (!gpRenderer->InitialiseGeneric()) {
		return 0;
	}

	if (!gpInputSystem->Initialise()) {
		return 0;
	}

	gpControlInterface->Initialise(cAtomPhysics::PhysicsFPS, cApplication::GetApp()->GetInputPhysicsTicks());
	return 1;
}

// Shut the engine down: memory manager, object list, sound, controllers, input and renderer.
// FUNCTION: LEGORACERS2 0x4f6360
void ShutDownEngine()
{
	cMemorySystem::GetMemorySys()->SetEngineShutDown();
	AppShutDown();
	DestroySoundSystem();
	gpControlInterface->Shutdown();
	gpInputSystem->Shutdown();
	gpRenderer->ShutdownGeneric();
}
