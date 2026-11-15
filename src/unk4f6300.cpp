#include "controller.h"
#include "model.h"
#include "app.h"
#include "stubs.h"

// Unit 0x4f6300: only the start-up check below (called from WinMain, winmain.cpp).

// Sets the display up, starts the controller input manager and the controller polling clock.
// FUNCTION: LEGORACERS2 0x4f6310
int FUN_004f6310()
{
	if (!((cUnk0x549dfcView*) g_unk0x549dfc)->FUN_004be0a0()) {
		return 0;
	}

	if (!g_unk0x549e80->VTable0x04()) {
		return 0;
	}

	g_unk0x54a330->FUN_004b7c50(g_unk0x579140, FUN_0049a760()->VTable0x74());
	return 1;
}
