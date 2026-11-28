// HAND-WRITTEN placeholders only: stubs that need a real body (base-class constructor calls,
// `return p_out`, side effects), C-linkage symbols, data with initialisers and LIBRARY notes.
// Plain "do nothing / return 0" stubs and zero-initialised globals are GENERATED into
// src/stubs_auto.cpp by tools/autostub.py (run by tools/cmp.sh); their annotations come from the
// FUN_ address in the name or from tools/stub_addresses.txt. Do not add such stubs here.
//
// Virtual functions of placeholder classes are left unannotated: they are only reached through
// vtables, and many of the original slots point at shared trivial functions (0x4038d0 ...).

#include "gmglobals.h"
#include "anmcache.h"
#include "app.h"
#include "bonusgame.h"
#include "bonuspickup.h"
#include "chatbox.h"
#include "cinematiccamera.h"
#include "cinematicmanager.h"
#include "legoterrain.h"
#include "terrain.h"
#include "checkpoint.h"
#include "collisionupdate.h"
#include "controller.h"
#include "display.h"
#include "enginefactoryrefs.h"
#include "collision.h"
#include "factoryrefs.h"
#include "file.h"
#include "effectsmanager.h"
#include "flare.h"
#include "flarelist.h"
#include "secondaryfxmanager.h"
#include "foyerhotspot.h"
#include "generalstatic.h"
#include "hullmodel.h"
#include "camera.h"
#include "carbuilderbrick.h"
#include "uniquebricks.h"
#include "screenshot.h"
#include "inputtail.h"
#include "light.h"
#include "localisation.h"
#include "minifigfactory.h"
#include "modelinstance.h"
#include "model.h"
#include "objectfactory.h"
#include "objectlist.h"
#include "overlay.h"
#include "profile.h"
#include "random.h"
#include "rendergroupcache.h"
#include "renderstate.h"
#include "sounddevice.h"
#include "soundmanager.h"
#include "startlights.h"
#include "spotlightlinker.h"
#include "wavstream.h"
#include "unk679e34.h"
#include "worldproperties.h"
#include "stubs.h"

#include <streams.h>

// Compiler-generated COMDAT, emitted by the first unit that needed it.
// LIBRARY: LEGORACERS2 0x401020
// `vector constructor iterator'

// LIBRARY: LEGORACERS2 0x519f5e
// _atexit

// LIBRARY: LEGORACERS2 0x51a0a0
// _strrchr

// LIBRARY: LEGORACERS2 0x51a226
// _atoi

// LIBRARY: LEGORACERS2 0x51a29a
// __CIfmod

// LIBRARY: LEGORACERS2 0x51a319
// _rand

// LIBRARY: LEGORACERS2 0x51a870
// __alldiv

// LIBRARY: LEGORACERS2 0x51aa30
// __allmul

// LIBRARY: LEGORACERS2 0x51aa70
// _strncpy

// LIBRARY: LEGORACERS2 0x51a19b
// _atol

// LIBRARY: LEGORACERS2 0x51ab6e
// _malloc

// LIBRARY: LEGORACERS2 0x51aca8
// _free

// LIBRARY: LEGORACERS2 0x51adc0
// _strstr

// LIBRARY: LEGORACERS2 0x524e20
// _itoa

// LIBRARY: LEGORACERS2 0x524eb0
// __strcmpi

// LIBRARY: LEGORACERS2 0x524f80
// _strnicmp

// LIBRARY: LEGORACERS2 0x52e00a
// _strlwr

// GLOBAL: LEGORACERS2 0x53ef20
extern const char g_unk0x53ef20[] = "Saved Games";

// FUNCTION: LEGORACERS2 0x486a70 FOLDED
int cLegoRacer2Application::VTable0x7c()
{
	return 1;
}

// Slot 7 of cGeneralStatic's cObject vtable. The original linker folded it with the identical
// cGeneralMobile::ShutDownObject (0x4bcef0, generalmobile.cpp), so it is not annotated here.
// FUNCTION: LEGORACERS2 0x4bcef0 FOLDED
void cGeneralStatic::ShutDownObject()
{
	cObject::ShutDownObject();
	m_unk0x48->ShutDown();
}


// Shared pool constants that other units load from memory (not annotated: see the shared constants note).
// They used to sit in one-constant stubs files (stubs_v8, stubs_u23, stubs_v7); each of those was an extra C++
// object in the Rich header that the original does not have (lay21).
// The 0.05 of the 0x531174 pool (legobrick.cpp).
extern const float g_unk0x531174;
const float g_unk0x531174 = 0.05f;
// Shared float constant 0x530b9c (1/16, tbweapon.cpp).
extern const float g_u23_0x530b9c;
const float g_u23_0x530b9c = 0.0625f;
// Shared engine constant 0.01 (0x52f3bc, gfmenuc.cpp).
extern const float g_unk0x52f3bc;
const float g_unk0x52f3bc = 0.01f;

// Library functions (moved from stubs_integ.cpp, an otherwise empty object).
// LIBRARY: LEGORACERS2 0x51a000
// _strncmp

// LIBRARY: LEGORACERS2 0x51a2c2
// _atof
