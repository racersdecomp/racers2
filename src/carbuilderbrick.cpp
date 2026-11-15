#include "carbuilderbrick.h"
#include "generalmobile.h"

#include "maths.h"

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
cCarBuilderBrick::cCarBuilderBrick(sObjectDesc* p_desc) : cGeneralStatic(9, p_desc), m_origModel(0)
{
}

// SYNTHETIC: LEGORACERS2 0x403980
// cCarBuilderBrick::`scalar deleting destructor'

// FUNCTION: LEGORACERS2 0x4039a0
cCarBuilderBrick::~cCarBuilderBrick()
{
}

// FUNCTION: LEGORACERS2 0x4039c0
void cCarBuilderBrick::FUN_004a2f10()
{
	cGeneralStatic::FUN_004a2f10();
	m_state = 1;
	m_unk0xc8 = 0;
	m_unk0xdc = 0;
	m_offset = FUN_inline_Vec3(0.0f, 0.0f, 0.0f);
	m_origModel = m_model = FUN_004037e0();
	FUN_00403d50();
}

// FUNCTION: LEGORACERS2 0x403a30
void cCarBuilderBrick::FUN_004a2fe0()
{
	if (m_origModel) {
		m_unk0x48->m_unk0x08 = m_origModel;
	}

	((cGeneralMobile*) this)->cGeneralMobile::FUN_004a2fe0(); // the original shares 0x4bcef0 with cGeneralMobile
}

// FUNCTION: LEGORACERS2 0x403a50
int cCarBuilderBrick::VTable0x18(float p_time)
{
	if (m_state & 0x80) {
		FUN_inline_Show();
	}
	else {
		FUN_inline_Hide();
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
void cCarBuilderBrick::FUN_004aa790()
{
	if (m_unk0x48 && FUN_004aa540()) {
		cUnk0x48* inst = m_unk0x48;

		if (m_state & 0x100) {
			cModel* model = inst->m_unk0x08;
			int i, j;

			for (i = 0; i < model->m_numGroups; i++) {
				sModelGroup* group = &model->m_groups[i];
				int count = group->m_numMeshes;
				sModelMesh* mesh = group->m_meshes;
				for (j = 0; j < count; j++) {
					(unsigned short&) mesh[j].m_unk0x06 |= 6;
				}
			}

			inst->m_fade = 0.0f;
			inst->FUN_004a9d90((int) &m_target);
			model->FUN_004a7510(inst);

			sVec3 pos = m_target;
			pos.m_y = m_curY;

			for (i = 0; i < model->m_numGroups; i++) {
				sModelGroup* group = &model->m_groups[i];
				int count = group->m_numMeshes;
				sModelMesh* mesh = group->m_meshes;
				for (j = 0; j < count; j++) {
					(unsigned short&) mesh[j].m_unk0x06 &= ~6; // unsigned in the original
				}
			}

			inst->m_fade = 0.5f;
			inst->FUN_004a9d90((int) &pos);
			inst->FUN_004a9bd0();
		}
		else {
			inst->m_fade = 0.0f;
			inst->FUN_004a9bd0();
		}
	}
}

// FUNCTION: LEGORACERS2 0x403d10
void cCarBuilderBrick::FUN_00403d10()
{
	m_unk0xdc = 0;
	m_state |= 0x30;
	FUN_inline_Hide();
	if (m_flags & 4) {
		m_flags &= ~4;
	}
}

// FUNCTION: LEGORACERS2 0x403d50
void cCarBuilderBrick::FUN_00403d50()
{
	m_state &= ~0x10;
	FUN_inline_Show();
	if ((m_flags & 4) != 4) {
		m_flags |= 4;
	}
	FUN_00403db0();
}

// FUNCTION: LEGORACERS2 0x403da0
void cCarBuilderBrick::FUN_00403da0()
{
	m_state |= 0x20;
}

// FUNCTION: LEGORACERS2 0x403db0
void cCarBuilderBrick::FUN_00403db0()
{
	m_state &= ~0x20;
	if (m_state & 0x10) {
		FUN_inline_Hide();
	}
	else {
		FUN_inline_Show();
	}
}

// FUNCTION: LEGORACERS2 0x403e00
void cCarBuilderBrick::FUN_00403e00(const sVec3* p_target, const sVec3* p_from, int p_unk)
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
void cCarBuilderBrick::FUN_00403ea0(const sVec3* p_target, const sVec3* p_from, int p_unk)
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

// FUNCTION: LEGORACERS2 0x4037b0
void cCarBuilderBrick::FUN_004037b0(int p_a, int p_b, cModel* p_model)
{
	if (p_model != 0) {
		m_unk0x48->m_unk0x08 = p_model;
		m_model = p_model;
		m_unk0xcc = p_a;
		m_unk0xd0 = p_b;
	}
}

// FUNCTION: LEGORACERS2 0x4037e0
cModel* cCarBuilderBrick::FUN_004037e0()
{
	return m_unk0x48->m_unk0x08;
}

// FUNCTION: LEGORACERS2 0x4037f0
void cCarBuilderBrick::FUN_004037f0(const sVec3* p_delta)
{
	cUnk0x54* base = (cUnk0x54*) ((char*) this + 0x58);
	sVec3* pos = base->VTable0x14();
	sVec3 target;
	target.m_x = pos->m_x + p_delta->m_x;
	target.m_y = pos->m_y + p_delta->m_y;
	target.m_z = pos->m_z + p_delta->m_z;
	base->VTable0x20(&target);
}

// FUNCTION: LEGORACERS2 0x403850
void cCarBuilderBrick::FUN_00403850(const sVec3* p_pos)
{
	cUnk0x54* base = (cUnk0x54*) ((char*) this + 0x58);
	base->VTable0x20((sVec3*) p_pos);
}

// FUNCTION: LEGORACERS2 0x403f90
void cCarBuilderBrick::FUN_00403f90()
{
	m_state &= ~0x100;
}

// SYNTHETIC: LEGORACERS2 0x403fa0 SYMBOL
// ??_EcCarBuilderBrick@@WFI@AEPAXI@Z
