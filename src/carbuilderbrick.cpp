#include "speedconv.h"
#include "carbuilderbrick.h"
#include "generalmobile.h"

#include "maths.h"
#include "objflags.h"

#include <math.h>

// 0x403870 / 0x403880: the maths.h 2 pi initialiser of this unit.
// 0x4038d0 - 0x403930 are trivial inline virtuals of cObject and cUnk0x54 (ret, ret 8,
// return 0 / ret 8, return 0 / ret 4, return 0, return 1, ret 4) that this unit emitted first; the
// original linker folded every identical copy, from every class, into them. Several source
// functions map to each address, and reccmp reports a collision when more than one is annotated
// FOLDED, so they are left unannotated (the slots are commented in stubs.h / objectlist.h).
// 0x403940 - 0x403960 (cUnk0x54) and 0x403970 (VTable0x50) have one source function each and
// are annotated in the headers.

// Duration of one animation phase.
// GLOBAL: LEGORACERS2 0x52f314
const float g_unk0x52f314 = 0.3f;

// FUNCTION: LEGORACERS2 0x403890
cLegoBrickObject::cLegoBrickObject(sObjectDesc* p_desc) : cGeneralStatic(9, p_desc), m_origModel(0)
{
}

// SYNTHETIC: LEGORACERS2 0x403980
// cLegoBrickObject::`scalar deleting destructor'

// FUNCTION: LEGORACERS2 0x4039a0
cLegoBrickObject::~cLegoBrickObject()
{
}

// FUNCTION: LEGORACERS2 0x4039c0
void cLegoBrickObject::InitialiseObject()
{
	cGeneralStatic::InitialiseObject();
	m_state = 1;
	m_unk0xc8 = 0;
	m_unk0xdc = 0;
	m_offset = FUN_inline_Vec3(0.0f, 0.0f, 0.0f);
	m_origModel = m_model = GetModelPointer();
	Deactivate();
}

// FUNCTION: LEGORACERS2 0x403a30
void cLegoBrickObject::ShutDownObject()
{
	if (m_origModel) {
		m_unk0x48->m_unk0x08 = m_origModel;
	}

	((cGeneralMobile*) this)->cGeneralMobile::ShutDownObject(); // the original shares 0x4bcef0 with cGeneralMobile
}

// FUNCTION: LEGORACERS2 0x403a50
int cLegoBrickObject::UpdateObject(float p_time)
{
	if (m_state & 0x80) {
		((sObjectFlags&) m_flags).FUN_inline_SetFlagNotify(8);
	}
	else {
		((sObjectFlags&) m_flags).FUN_inline_ClearFlagNotify(8);
	}

	if (m_state & 0x100) {
		if (m_unk0xf4 && fabs(m_curY - m_destY) < 0.01f) {
			m_phase = 1;
			m_timer = g_unk0x52f314;
		}
		else {
			float step = *(float*) &p_time;
			if (*(float*) &p_time > m_timer) {
				step = m_timer;
			}

			m_timer -= step;

			if (m_phase) {
				float y = step * m_speed + m_curY;
				m_curY = y;
				float goal = FUN_inline_GoalY();
				if ((goal - y) * m_speed < 0.0f) {
					m_curY = goal;
				}
			}

			if (m_timer < 0.01f) {
				m_phase--;
				if (m_phase < -1) {
					m_phase = 1;
				}

				m_timer = g_unk0x52f314;
				if (m_phase && !m_unk0xf4) {
					m_speed = (FUN_inline_GoalY() - m_curY) * (1.0f / g_unk0x52f314);
				}
			}
		}
	}

	if (m_unk0x48->m_unk0x08 != m_model) {
		m_unk0x48->m_unk0x08 = m_model;
	}

	return 1;
}

// FUNCTION: LEGORACERS2 0x403bf0
void cLegoBrickObject::Render()
{
	if (m_unk0x48 && IsVisible()) {
		cRenderObject* inst = m_unk0x48;

		if (m_state & 0x100) {
			cModel* model = inst->m_unk0x08;
			int i, j;

			for (i = 0; i < model->m_numGroups; i++) {
				int count = model->m_groups[i].m_numMeshes;
				cRenderGroup* mesh = model->m_groups[i].m_meshes;
				for (j = 0; j < count; j++) {
					(unsigned short&) mesh[j].m_flags.m_word |= 6;
				}
			}

			inst->m_fade = 0.0f;
			inst->SetPosition(m_target);
			model->RenderDirectly(inst);

			Vector pos = m_target;
			pos.m_y = m_curY;

			for (i = 0; i < model->m_numGroups; i++) {
				int count = model->m_groups[i].m_numMeshes;
				cRenderGroup* mesh = model->m_groups[i].m_meshes;
				for (j = 0; j < count; j++) {
					(unsigned short&) mesh[j].m_flags.m_word &= ~6; // unsigned in the original
				}
			}

			inst->m_fade = 0.5f;
			inst->SetPosition(pos);
			inst->Render();
		}
		else {
			inst->m_fade = 0.0f;
			inst->Render();
		}
	}
}

// FUNCTION: LEGORACERS2 0x403d10
void cLegoBrickObject::Activate()
{
	m_unk0xdc = 0;
	m_state |= 0x30;
	((sObjectFlags&) m_flags).FUN_inline_ClearFlagNotify(8);
	if (m_flags & 4) {
		m_flags &= ~4;
	}
}

// FUNCTION: LEGORACERS2 0x403d50
void cLegoBrickObject::Deactivate()
{
	m_state &= ~0x10;
	((sObjectFlags&) m_flags).FUN_inline_SetFlagNotify(8);
	if ((m_flags & 4) != 4) {
		m_flags |= 4;
	}
	DeselectBrick();
}

// FUNCTION: LEGORACERS2 0x403da0
void cLegoBrickObject::SelectBrick()
{
	m_state |= 0x20;
}

// FUNCTION: LEGORACERS2 0x403db0
void cLegoBrickObject::DeselectBrick()
{
	m_state &= ~0x20;
	if (m_state & 0x10) {
		((sObjectFlags&) m_flags).FUN_inline_ClearFlagNotify(8);
	}
	else {
		((sObjectFlags&) m_flags).FUN_inline_SetFlagNotify(8);
	}
}

// FUNCTION: LEGORACERS2 0x403e00
void cLegoBrickObject::StartFadingWireframeEffect(const Vector* p_target, const Vector* p_from, int p_unk)
{
	m_state |= 0x100;
	m_target = *p_target;
	m_target.m_y = m_offset.m_y + m_target.m_y;
	m_curY = m_target.m_y;
	m_destY = p_from->m_y + m_offset.m_y;
	m_unk0xf4 = p_unk;
	m_phase = -1;
	m_timer = g_unk0x52f314;
	m_speed = (m_destY - m_curY) * (1.0f / g_unk0x52f314);
}

// FUNCTION: LEGORACERS2 0x403ea0
void cLegoBrickObject::SetNewWireframeEffectPos(const Vector* p_target, const Vector* p_from, int p_unk)
{
	m_target = *p_target;
	m_target.m_y = m_offset.m_y + m_target.m_y;
	m_destY = p_from->m_y + m_offset.m_y;
	m_unk0xf4 = p_unk;

	float scale;
	if (m_timer > g_unk0x52f314 * 0.1f) {
		scale = 1.0f / m_timer;
	}
	else {
		m_timer = g_unk0x52f314;
		scale = 1.0f / g_unk0x52f314;
		m_phase--;
		if (m_phase < -1) {
			m_phase = 1;
		}
	}

	m_speed = (FUN_inline_GoalY() - m_curY) * scale;
}

// FUNCTION: LEGORACERS2 0x403f90
void cLegoBrickObject::EndFadingWireframeEffect()
{
	m_state &= ~0x100;
}

// SYNTHETIC: LEGORACERS2 0x403fa0 SYMBOL
// ??_EcCarBuilderBrick@@WFI@AEPAXI@Z

// Shared pool constants (not annotated, tools/shared_constants.txt): other units load them from memory.
extern const float g_unk0x52f3bc;
const float g_unk0x52f3bc = 0.01f;
extern const float g_unk0x52f408;
const float g_unk0x52f408 = 0.5f;
