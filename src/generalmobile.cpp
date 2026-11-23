#include "speedconv.h"
#include "generalmobile.h"
#include "soundmanager.h"

// Static initialisers: 0x4bcd90/0x4bcda0 (2 pi, from maths.h); 0x4bcdd0 constructs g_unk0x67a090
// (0x4bcde0) and registers its destructor (0x4bcdf0 / 0x4bce00); 0x4bd010/0x4bd020 build the
// factory. 0x4bcd80 (sub ecx, 0x58; jmp 0x4391c0) before this unit is the cUnk0x54 adjustor thunk
// of the checkpoint unit's deleting destructor.


// Empty: the linker shares it with the other empty functions (0x479030).
// FUNCTION: LEGORACERS2 0x479030 FOLDED
cUnk0x67a090::~cUnk0x67a090()
{
}
// FUNCTION: LEGORACERS2 0x4bcdb0
cUnk0x67a090::cUnk0x67a090()
{
	// 0x4ef550 is the empty cPS2SoundInterface::FUN_004ef550, which the linker shared with this call.
	((cPS2SoundInterface*) this)->FUN_004ef550(0);
	m_unk0x04 = 0;
	m_unk0x10 = 0;
}

// Defined after its constructor: the initialiser 0x4bcde0 follows the constructor in the original.
// GLOBAL: LEGORACERS2 0x67a090
cUnk0x67a090 g_unk0x67a090;

// FUNCTION: LEGORACERS2 0x4bce10
cGeneralMobile::cGeneralMobile(cTypeId p_type, sGeneralMobileDesc* p_desc)
	: cObject(p_type, p_desc, (cUnk0x54*) (cMobilePhysics*) this), cMobilePhysics(this, (sUnk0x535398Desc*) &p_desc->m_placement)
{
	CreateRenderObject(p_desc->m_model.m_name, &FUN_inline_GetPos()->m_x, &FUN_inline_GetRot()->m_x, p_desc->m_mobileFlags & 1);
}

// FUNCTION: LEGORACERS2 0x4bcea0
cGeneralMobile::~cGeneralMobile()
{
	DeleteRenderObject();
}

// FUNCTION: LEGORACERS2 0x4bced0
void cGeneralMobile::InitialiseObject()
{
	m_unk0x48->Initialise();
	InitMobilePhysics(this);
	cObject::InitialiseObject();
}

// FUNCTION: LEGORACERS2 0x4bcef0 FOLDED
void cGeneralMobile::ShutDownObject()
{
	cObject::ShutDownObject();
	m_unk0x48->ShutDown();
}

// FUNCTION: LEGORACERS2 0x4bcf10
int cGeneralMobile::VTable0x20()
{
	return StandardUpdatePhysics();
}

// FUNCTION: LEGORACERS2 0x4bcf20
int cGeneralMobile::VTable0x24()
{
	return StandardPreparePhysics();
}

// FUNCTION: LEGORACERS2 0x4bcf30
void cGeneralMobile::VTable0x4c(int p_a)
{
	((cUnk0x4d40a0*) p_a)->GetOcclusionLink(&m_unk0x48->m_pos, FUN_inline_Unk0x50(), &m_unk0x4c);
}

// FUNCTION: LEGORACERS2 0x4bcf60
void cUnk0x5308d0::Render()
{
	if (m_unk0x48 && (m_unk0x184 || gpCurrentCamera == m_unk0x188)) {
		if (IsVisible() == 1) {
			if (m_unk0x180 > 0.0f) {
				FUN_inline_SetFade(m_unk0x48, m_unk0x180);
			}

			if (m_unk0x180 < 1.0f) {
				m_unk0x48->Render();
			}
		}
		else {
			if (m_unk0x180 > 0.0f) {
				FUN_inline_SetFade(m_unk0x48, m_unk0x180);
			}

			if (m_unk0x180 < 1.0f) {
				m_unk0x48->RenderShadow();
			}
		}
	}
}

// GLOBAL: LEGORACERS2 0x67a070
cRegisterGenMobile g_generalMobileFactory = cRegisterGenMobile("cGeneralMobile");

// GLOBAL: LEGORACERS2 0x54a430
cObjectFactory* g_unk0x54a430 = &g_generalMobileFactory;

// FUNCTION: LEGORACERS2 0x4bd040
cObject* cRegisterGenMobile::MakeGameObj(int p_unused, sObjectDesc* p_desc)
{
	if ((p_desc->m_flags & 4) != 4) {
		p_desc->m_flags |= 4;
	}

	return new cGeneralMobile(9, (sGeneralMobileDesc*) p_desc);
}
