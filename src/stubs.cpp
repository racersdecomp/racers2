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
// __itoa

// LIBRARY: LEGORACERS2 0x524eb0
// __strcmpi

// LIBRARY: LEGORACERS2 0x524f80
// __strnicmp

// LIBRARY: LEGORACERS2 0x52e00a
// __strlwr

// GLOBAL: LEGORACERS2 0x53ef20
extern const char g_unk0x53ef20[] = "Saved Games";

// STUB: LEGORACERS2 0x401410
cTypeId::cTypeId(int p_category)
{
	m_id = p_category << 8;
}

CUnknown::CUnknown(const TCHAR* pName, LPUNKNOWN pUnk) : CBaseObject(pName), m_pUnknown(pUnk) {}

// STUB: LEGORACERS2 0x4a0530
STDAPI GetInterface(LPUNKNOWN pUnk, void** ppv)
{
	return 0;
}

// STUB: LEGORACERS2 0x4a0de0
CMediaPosition::CMediaPosition(const TCHAR* name, LPUNKNOWN pUnk) : CUnknown(name, pUnk) {}

// STUB: LEGORACERS2 0x4a0f60
CPosPassThru::CPosPassThru(const TCHAR* pName, LPUNKNOWN pUnk, HRESULT* phr, IPin* pPin)
	: CMediaPosition(pName, pUnk), m_pPin(pPin)
{
}

// STUB: LEGORACERS2 0x4f91f0
sVec3* cUnk0x4f9100::FUN_004f91f0(sVec3* p_out)
{
	return p_out;
}

// STUB: LEGORACERS2 0x4f9340
sVec3* cUnk0x4f9100::FUN_004f9340(sVec3* p_out)
{
	return p_out;
}

int cLR2App::VTable0x7c()
{
	return 1;
}

// Slot 7 of cGeneralStatic's cObject vtable. The original linker folded it with the identical
// cGeneralMobile::FUN_004a2fe0 (0x4bcef0, generalmobile.cpp), so it is not annotated here.
void cGeneralStatic::FUN_004a2fe0()
{
	cObject::FUN_004a2fe0();
	m_unk0x48->FUN_004a9b40();
}


// The display object (really a cDisplay, see display.h's g_display). The placeholder class is
// empty, so this is 1 byte and g_display members alias whatever the linker puts after it
// (precheck d). Kept by hand rather than generated: its position in .bss decides how those
// out-of-range operands are named, which cTexture::FUN_004da540's score depends on.
// GLOBAL: LEGORACERS2 0x58b140
cUnk0x58b140 g_unk0x58b140;

// cMobileBody slot 0x08 is the shared `return 1` at 0x403920 (annotated elsewhere): not annotated here.
int cMobileBody::Body0x08()
{
	return 1;
}
