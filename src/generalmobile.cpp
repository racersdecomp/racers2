#include "speedconv.h"
#include "generalmobile.h"
#include "occlusion.h"
#include "soundmanager.h"
#include "camera.h"

// Static initialisers: 0x4bcd90/0x4bcda0 (2 pi, from maths.h); 0x4bcdd0 constructs gTheReplayChecker
// (0x4bcde0) and registers its destructor (0x4bcdf0 / 0x4bce00); 0x4bd010/0x4bd020 build the
// factory. 0x4bcd80 (sub ecx, 0x58; jmp 0x4391c0) before this unit is the cAtomPhysics adjustor thunk
// of the checkpoint unit's deleting destructor.


// Empty: the linker shares it with the other empty functions (0x479030).
// FUNCTION: LEGORACERS2 0x479030 FOLDED
cGeneralMobileReplayChecker::~cGeneralMobileReplayChecker()
{
}
// FUNCTION: LEGORACERS2 0x4bcdb0
cGeneralMobileReplayChecker::cGeneralMobileReplayChecker()
{
	SetMobileReplayCheckerMode(0);
	m_unk0x04 = 0;
	m_unk0x10 = 0;
}

// Defined after its constructor: the initialiser 0x4bcde0 follows the constructor in the original.
// GLOBAL: LEGORACERS2 0x67a090
cGeneralMobileReplayChecker gTheReplayChecker;

// FUNCTION: LEGORACERS2 0x4bce10
cGeneralMobile::cGeneralMobile(cTypeId p_type, sInitGeneralMobile* p_desc)
	: cObject(p_type, p_desc, (cAtomPhysics*) (cMobilePhysics*) this), cMobilePhysics(this, &p_desc->m_body)
{
	CreateRenderObject(p_desc->m_model, FUN_inline_GetPos(), FUN_inline_GetRot(), p_desc->m_mobileFlags.m_bit0);
}

// FUNCTION: LEGORACERS2 0x4bcea0
cGeneralMobile::~cGeneralMobile()
{
	DeleteRenderObject();
}

// FUNCTION: LEGORACERS2 0x4bced0
void cGeneralMobile::InitialiseObject()
{
	m_pRenderObject->Initialise();
	InitMobilePhysics(this);
	cObject::InitialiseObject();
}

// FUNCTION: LEGORACERS2 0x4bcef0 FOLDED
void cGeneralMobile::ShutDownObject()
{
	cObject::ShutDownObject();
	m_pRenderObject->ShutDown();
}

// FUNCTION: LEGORACERS2 0x4bcf10
int cGeneralMobile::UpdatePhysics()
{
	return StandardUpdatePhysics();
}

// FUNCTION: LEGORACERS2 0x4bcf20
int cGeneralMobile::PreparePhysics()
{
	return StandardPreparePhysics();
}

// FUNCTION: LEGORACERS2 0x4bcf30
void cGeneralMobile::RelinkToOcclusion(cOcclusionDeterminer* p_a)
{
	((cUnk0x4d40a0*) p_a)->GetOcclusionLink(m_pRenderObject->m_pos, FUN_inline_Unk0x50(), m_occlusion);
}

// FUNCTION: LEGORACERS2 0x4bcf60
void cGeneralMobileFadable::Render()
{
	if (m_pRenderObject && (m_renderInAllCameras || gpCurrentCamera == m_pRenderCam)) {
		if (IsVisible() == 1) {
			if (m_fadeValue > 0.0f) {
				FUN_inline_SetFade(m_pRenderObject, m_fadeValue);
			}

			if (m_fadeValue < 1.0f) {
				m_pRenderObject->Render();
			}
		}
		else {
			if (m_fadeValue > 0.0f) {
				FUN_inline_SetFade(m_pRenderObject, m_fadeValue);
			}

			if (m_fadeValue < 1.0f) {
				m_pRenderObject->RenderShadow();
			}
		}
	}
}

// GLOBAL: LEGORACERS2 0x67a070
cRegisterGenMobile g_generalMobileFactory = cRegisterGenMobile("cGeneralMobile");

// GLOBAL: LEGORACERS2 0x54a430
cObjectFactory* g_unk0x54a430 = &g_generalMobileFactory;

// Empty on PC; the linker shared the body with the other empty `ret 4` functions.
// FUNCTION: LEGORACERS2 0x4ef550 FOLDED
void cGeneralMobileReplayChecker::SetMobileReplayCheckerMode(int)
{
}

// Empty on PC; shares the `ret 8` body kept in the weapon pickup unit.
// FUNCTION: LEGORACERS2 0x489970 FOLDED
void cGeneralMobileReplayChecker::DoMobileReplayCheck(int, int)
{
}
