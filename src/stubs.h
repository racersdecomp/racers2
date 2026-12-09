#ifndef STUBS_H
#define STUBS_H

// Declarations of classes and functions that are called by decompiled code but not decompiled
// yet. Their placeholder bodies (with // STUB: addresses) are in stubs.cpp. When a unit is
// decompiled, move its declarations from here into that unit's header.

class cObject;

// Names (String24, sFileName) are decompiled: see name.h.
#include "name.h"

// Application object (cApplication, cLegoRacer2Application, GetApp, UserFunc_GetFileSysMode): decompiled, see app.h.
#include "app.h"

// Error / log output.
void Fatal(const char* p_format, ...); // Fatal (debug.h)
void MyPrintf(const char* p_format, ...); // MyPrintf (debug.h)

// Aligned allocation used for the cMemorySystem heap.
void* FUN_004e7b90(unsigned int p_size, unsigned int p_align);

// Maths (Vector, Quaternion, Matrix): decompiled, see maths.h
#include "maths.h"

// ---------------------------------------------------------------------------
// Object support classes
// ---------------------------------------------------------------------------

// Object type id; the constructor at 0x401410 stores p_category << 8. The name is a guess.
class cTypeId {
public:
	// FUNCTION: LEGORACERS2 0x401410
	cTypeId(int p_category) { m_id = p_category << 8; }

	unsigned int m_id; // 0x00
};

// Placement description, physics flags and the physical part of an object (PS2 cAtomPhysics): atomphysics.h.
#include "atomphysics.h"

// The model instance (cObject::m_unk0x48): decompiled, see modelinstance.h.
class cRenderObject;

// The sound manager (FUN_004af2f0): decompiled, see soundmanager.h.
#include "soundmanager.h"
typedef cPS2SoundInterface cUnk0x4af2f0;

#include "controller.h" // cControlInterface (controller manager), decompiled in controller.cpp

class cRenderer; // model.h

// The pause mode object gPauseMode: decompiled, see pausemode.h.
class cPauseMode;
#include "timer.h" // cMDTimer, gpTimer (decompiled in timer.cpp)
int FUN_004b9810(int p_a, cAtomPhysics* p_b);
void FUN_004b9850(int p_a);
void FUN_004b9870(int* p_a);
void FUN_004e7080();
void FUN_0049a490();
void FUN_004e7b10();
int TimeBar_Start(const String24& p_name); // profiler: start timing
void TimeBar_Stop(int p_handle);         // profiler: stop timing

struct sObjectDesc;

int InitialiseEngine();  // set up the display (not decompiled)
void ShutDownEngine(); // shut down the display

extern cControlInterface* gpControlInterface;
class ciCollisionSystem;
extern ciCollisionSystem* pCollisionSystem; // the collision interface (collision.h)
extern cRenderer* gpRenderer; // PS2 cRenderer* gpRenderer (display.cpp: the display g_display)
extern cPauseMode gPauseMode;
// 0x679fe0 is not a separate global: it is gPauseMode's m_paused (0x58), the "game is paused" flag
// (pausemode.h). It used to be a generated zero stub, so nothing ever saw the game paused (bug2).
#ifndef G_UNK0x679FE0_DEFINED
#define G_UNK0x679FE0_DEFINED
#define g_unk0x679fe0 (*(int*) ((char*) &gPauseMode + 0x58))
#endif

#endif // STUBS_H
