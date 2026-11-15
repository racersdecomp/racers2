// Stubs and placeholder globals the game cluster needs for code outside it (cluster ci-game).
// Remove an entry when the real function or global is merged.

#include "stubs.h"

// ---------------------------------------------------------------------------
// Unit 0x4c1d80 (skeleton.cpp) support
// ---------------------------------------------------------------------------
#include "skeleton.h"

// STUB: LEGORACERS2 0x43f8d0
cUnk0x5308d0::cUnk0x5308d0(cTypeId p_type, sGeneralMobileDesc* p_desc)
	: cGeneralMobile(p_type, p_desc), m_unk0x180(0), m_unk0x184(1), m_unk0x188(0)
{
}

// GLOBAL: LEGORACERS2 0x530c58
float g_unk0x530c58 = 0.0055555557f;

// Unit 0x4c77b0 (car.cpp) support
#include "car.h"

// 0x530928 (not annotated: legocar.cpp uses 12.0f literals that the original reads from here)
float g_unk0x530928 = 12.0f;

// ---------------------------------------------------------------------------
// Weapon units (g17: stealth.cpp, slizerdisk.cpp) support
// ---------------------------------------------------------------------------
#include "engineconsts.h"
#include "slizerdisk.h"
#include "stealth.h"

// Shared engine float constants (0x52f2d0 ...): deliberately NOT annotated (annotating them
// regresses other units, see worktree_brief.md).
const float g_unk0x52f2d0 = 1.0f;
const float g_unk0x52f2d4 = -1.0f;
const float g_unk0x52f2f0 = 0.0f;
const float g_unk0x52f3e4 = 10.0f;
const float g_unk0x52f3f8 = 0.8f;
const float g_unk0x52f408 = 0.5f;
const float g_unk0x52f440 = 3.0f;
// g_unk0x52f49c (0.25) is defined (annotated) in watersheet.cpp.
const float g_unk0x52f7a4 = -0.25f;
const float g_unk0x52f89c = 255.0f;
const float g_unk0x52fb14 = -0.5f;

#include "camerarig.h"
#include "icecrystal.h"
#include "event.h"
#include "scripttrigger.h"
#include "bonusgame.h"
#include "bonusmars.h"
#include "bonuspeople.h"
#include "oilslick.h"
#include "boulderspitter.h"
#include "cutscene.h"
#include "bonusgame.h"
#include "unk447190.h"
#include "unk463b60.h"
#include "carbuilder.h"
#include "gamenet.h"
// ---------------------------------------------------------------------------
// g9 support: laser.cpp, skidmark.cpp, starfx.cpp, weaponpickup.cpp
// ---------------------------------------------------------------------------
#include "laser.h"
#include "skidmark.h"
#include "starfx.h"
#include "weaponpickup.h"
#include "clouds.h"

// The real constructor is sCloudMesh::sCloudMesh (0x46ae60, clouds.cpp); the same body.
sLaserQuad::sLaserQuad() : m_type(2), m_unk0x08(0) {}

// The real destructor is sModelMesh::~sModelMesh (0x4a7cc0, model.cpp).
sSkidMesh::~sSkidMesh() { ((sModelMesh*) this)->~sModelMesh(); }

#include "bonuspickup.h"
// ---------------------------------------------------------------------------
// g47 support: aisupervisor.cpp (cAIObject), carai.cpp (cCarAIObject)
// ---------------------------------------------------------------------------
#include "aiinput.h"
#include "aisupervisor.h"
#include "carai.h"

// STUB: LEGORACERS2 0x445ef0
cAIObject0x445ef0::cAIObject0x445ef0(sObjectDesc* p_desc) : cAIObject(p_desc) {}

// STUB: LEGORACERS2 0x43e0e0
cAIObject0x43e0e0::cAIObject0x43e0e0(sObjectDesc* p_desc) : cAIObject(p_desc) {}

// ---------------------------------------------------------------------------
// g43 support: legocar.cpp (cLegoCar, cCarShellManager)
// ---------------------------------------------------------------------------
#include "legocar.h"

// STUB: LEGORACERS2 0x43ff70
void cUnk0x48::FUN_0043ff70()
{
	if (m_unk0xa8 == -1 && *(int*) ((char*) this + 0xac) == -1) {
		m_flags &= ~0x10;
	}
	else {
		m_flags |= 0x10;
	}
}

// STUB: LEGORACERS2 0x44b2f0
cLegoWheel::cLegoWheel(sObjectDesc* p_desc)
	: cUnk0x5308d0(9, (sGeneralMobileDesc*) p_desc)
{
}

// STUB: LEGORACERS2 0x43eb40
cUnk0x43eb40::cUnk0x43eb40(sObjectDesc* p_desc)
	: cObject(9, p_desc, 0)
{
}

// ---------------------------------------------------------------------------
// g42 support: minifig.cpp (cMiniFig, cMiniFigPart)
// ---------------------------------------------------------------------------
#include "minifig.h"

// STUB: LEGORACERS2 0x452460
cMiniFigBase::cMiniFigBase(sGeneralMobileDesc* p_desc) : cUnk0x5308d0(0, p_desc) {}

#include "bloodhound.h"
#include "corkscrew.h"