#include "collisionbody.h"

#include "stubs.h"

// The unit starts with the maths.h initialiser (0x4d7890 thunk, 0x4d78a0).

// FUNCTION: LEGORACERS2 0x4d78b0
cUnk0x4d7bc0::cUnk0x4d7bc0(cUnk0x505300* p_box)
	: m_unk0x00(0x82), m_unk0x4c(0)
{
	m_unk0x04.FUN_004f9150();
	m_unk0x04.FUN_004f9490(0, 1, 0, 0);
	FUN_004d7910(p_box);
}

// FUNCTION: LEGORACERS2 0x4d7910
void cUnk0x4d7bc0::FUN_004d7910(cUnk0x505300* p_box)
{
	m_unk0x04.m_unk0x14 = 1;
	*m_unk0x04.m_unk0x0c = *p_box;
	FUN_inline_UpdateBounds();
}

// FUNCTION: LEGORACERS2 0x4d7bc0
cUnk0x4d7bc0::~cUnk0x4d7bc0()
{
}

// FUNCTION: LEGORACERS2 0x4d7be0
cUnk0x4d7bc0::cUnk0x4d7bc0(int p_source)
	: m_unk0x00(0x82), m_unk0x04(p_source), m_unk0x4c(0)
{
	FUN_inline_UpdateBounds();
}

// FUNCTION: LEGORACERS2 0x4d7eb0
cUnk0x4d7eb0::cUnk0x4d7eb0(cUnk0x4d7bc0* p_model, cUnk0x54* p_owner)
	: m_model(p_model), m_unk0x38(0), m_unk0x3c(this)
{
	m_owner = p_owner;
	if (m_model) {
		m_children = m_model->m_unk0x38.FUN_004fa7f0(this, &m_numChildren);
		m_parent = 0;
		m_unk0x88 = 0;
		FUN_inline_UpdatePriority();
	}
}

// FUNCTION: LEGORACERS2 0x4d7fa0
cUnk0x4d7eb0::~cUnk0x4d7eb0()
{
	if (m_children) {
		for (int i = m_numChildren - 1; i >= 0; i--) {
			FUN_004b9870((int*) &m_children[i]);
		}

		delete m_children;
		m_numChildren = 0;
	}
}

// FUNCTION: LEGORACERS2 0x4d7ff0
void cUnk0x4d7eb0::FUN_004d7ff0(const sVec3* p_pos, const sMatrix33* p_rot, int* p_c)
{
	m_placement.FUN_inline_Set(*p_pos, *p_rot);
	m_unk0x3c.FUN_004fb740(p_c);
	m_unk0x3c.FUN_004fb7a0();
	if (m_numChildren) {
		for (int i = 0; i < m_numChildren; i++) {
			m_children[i]->FUN_004d8090(
				&m_placement,
				m_model->m_unk0x38.FUN_004fa8b0(m_children[i]->m_unk0x88 & 0x7fffffff),
				p_c
			);
		}
	}
}

// FUNCTION: LEGORACERS2 0x4d8090
void cUnk0x4d7eb0::FUN_004d8090(const cUnk0x4f50e0* p_parent, const cUnk0x4f50e0* p_local, int* p_c)
{
	m_placement.FUN_inline_Combine(*p_parent, *p_local);
	m_unk0x3c.FUN_004fb740(p_c);
	m_unk0x3c.FUN_004fb7a0();
}

// FUNCTION: LEGORACERS2 0x4d8110
void cUnk0x4d7eb0::FUN_004d8110()
{
	m_unk0x3c.FUN_004fb690();
	if (m_numChildren) {
		for (int i = 0; i < m_numChildren; i++) {
			m_children[i]->FUN_004d8110();
		}
	}
}

// FUNCTION: LEGORACERS2 0x4d8150
void cUnk0x4d7eb0::FUN_004d8150()
{
	m_unk0x3c.FUN_004fb710();
	if (m_numChildren) {
		for (int i = 0; i < m_numChildren; i++) {
			m_children[i]->FUN_004d8150();
		}
	}
}

// FUNCTION: LEGORACERS2 0x4d8190
int cUnk0x4d7bc0::FUN_004d8190(sVec3* p_start, sVec3* p_dir, sUnk0x4d81b0* p_out)
{
	return m_unk0x04.FUN_004fa210(p_start, p_dir, p_out);
}

// FUNCTION: LEGORACERS2 0x4d81b0
int cUnk0x4d7eb0::FUN_004d81b0(const sVec3* p_start, const sVec3* p_dir, sUnk0x4d81b0* p_out)
{
	cUnk0x4f50e0 inv;
	inv.FUN_inline_Invert(m_placement);

	sVec3 start = *p_start;
	sVec3 dir = *p_dir;
	inv.FUN_inline_Transform(start);
	dir.FUN_004a4e00(inv.m_rot);

	int result;

	if (!m_model->FUN_004d8190(&start, &dir, p_out)) {
		result = 0;
	}
	else {
		m_placement.FUN_inline_Transform(p_out->m_pos);
		p_out->m_normal.FUN_004a4e00(m_placement.m_rot);
		p_out->m_unk0x28 = m_owner;
		p_out->m_unk0x2c = m_owner;
		result = 1;
	}
	return result;
}

// FUNCTION: LEGORACERS2 0x4d8300
void cUnk0x4d7eb0::FUN_004d8300(int p_index, const sVec3* p_pos, int p_unused)
{
	if (p_index >= 0 && p_index <= m_model->m_unk0x04.m_unk0x10) {
		m_model->m_unk0x04.m_unk0x08[p_index].m_pos = *p_pos;
	}
}

// FUNCTION: LEGORACERS2 0x4d8330
void cUnk0x4d7eb0::FUN_004d8330(cUnk0x505300* p_box)
{
	cUnk0x4d7bc0* model = m_model;
	if (!model) {
		return;
	}

	p_box->m_centre = model->m_bounds.m_max;
	p_box->m_centre += model->m_bounds.m_min;
	p_box->m_centre *= 0.5f;

	p_box->m_half = model->m_bounds.m_max;
	p_box->m_half -= model->m_bounds.m_min;
	p_box->m_half *= 0.5f;

	sMatrix33* axes = (sMatrix33*) p_box->m_axis;
	for (unsigned int i = 0; i < 3; i++) {
		for (unsigned int j = 0; j < 3; j++) {
			if (i == j) {
				axes->m_m[i][j] = 1.0f;
			}
			else {
				axes->m_m[i][j] = 0.0f;
			}
		}
	}

	p_box->m_centre.FUN_004a4e00(m_placement.m_rot);
	p_box->m_centre += m_placement.m_pos;
	p_box->m_axis[0].FUN_004a4e00(m_placement.m_rot);
	p_box->m_axis[1].FUN_004a4e00(m_placement.m_rot);
	p_box->m_axis[2].FUN_004a4e00(m_placement.m_rot);
}

// Place the body: the box gets the rotation that takes the x axis to p_axis, the centre p_pos and
// half extents (p_scale, 0, 0); the model bounds are recomputed and the body re-inserted.
// FUNCTION: LEGORACERS2 0x4d8460
void cUnk0x4d7eb0::FUN_004d8460(const sVec3* p_pos, const sVec3* p_axis, float p_scale)
{
	cUnk0x505300* box = m_model->m_unk0x04.m_unk0x0c;
	sVec3 from;
	from.m_x = 1.0f;
	from.m_y = 0.0f;
	from.m_z = 0.0f;
	sMatrix33 rot;
	rot.FUN_004a5290(from, *p_axis);

	box->m_axis[0].m_x = rot.m_m[0][0];
	box->m_axis[0].m_y = rot.m_m[1][0];
	box->m_axis[0].m_z = rot.m_m[2][0];
	box->m_axis[1].m_x = rot.m_m[0][1];
	box->m_axis[1].m_y = rot.m_m[1][1];
	box->m_axis[1].m_z = rot.m_m[2][1];
	box->m_axis[2].m_x = rot.m_m[0][2];
	box->m_axis[2].m_y = rot.m_m[1][2];
	box->m_axis[2].m_z = rot.m_m[2][2];
	box->m_centre = *p_pos;
	from.m_y = 0.0f;
	from.m_z = 0.0f;
	box->m_half.m_x = p_scale;
	from.m_x = p_scale;
	box->m_half.m_y = from.m_y;
	box->m_half.m_z = from.m_z;

	FUN_inline_UpdatePriority();
	m_model->FUN_inline_UpdateBounds();

	if (m_unk0x3c.m_index != -1) {
		FUN_004d8110();
		FUN_004d8150();
	}

	m_unk0x88 |= 0x80000000;
}
