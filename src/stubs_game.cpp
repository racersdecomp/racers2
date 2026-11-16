// Stubs and placeholder globals the game cluster needs for code outside it (cluster ci-game).
// Remove an entry when the real function or global is merged.

#include "gmglobals.h"
#include "stubs.h"

// ---------------------------------------------------------------------------
// Unit 0x4c1d80 (skeleton.cpp) support
// ---------------------------------------------------------------------------
#include "skeleton.h"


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
extern const float g_unk0x531938 = 90.0f; // bonusai.cpp

// cOverlayText::VTable0x08's pulse (alpha = sin(...) * 95 + 160) reads these through memory (fmul/fadd dword):
// they are overlay.cpp's own .rdata, right after cOverlayManager's vftable. Defined here (not in overlay.cpp) so
// that VC6 does not fold them into double literals there.
extern const float g_unk0x535d00;
extern const float g_unk0x535d04;
// GLOBAL: LEGORACERS2 0x535d00
const float g_unk0x535d00 = 160.0f;
// GLOBAL: LEGORACERS2 0x535d04
const float g_unk0x535d04 = 95.0f;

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


// ---------------------------------------------------------------------------
// g43 support: legocar.cpp (cLegoCar, cCarShellManager)
// ---------------------------------------------------------------------------
#include "legocar.h"

// ---------------------------------------------------------------------------
// g42 support: minifig.cpp (cMiniFig, cMiniFigPart)
// ---------------------------------------------------------------------------
#include "minifig.h"

#include "bloodhound.h"
#include "corkscrew.h"
