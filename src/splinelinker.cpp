#include "maths.h"
#include "splinelinker.h"

#define AT(T, p, off) (*(T*) ((char*) (p) + (off)))

// Static initialisers: 0x4d6ae0/0x4d6af0 (2 pi, from maths.h), 0x4d7330/0x4d7340 (the factory).

// GLOBAL: LEGORACERS2 0x67bb20
cSplineLinkerFactory g_splineLinkerFactory = cSplineLinkerFactory("cSplineLinker");

// GLOBAL: LEGORACERS2 0x54acb8
cObjectFactory* g_unk0x54acb8 = &g_splineLinkerFactory;

// FUNCTION: LEGORACERS2 0x4d6b00
cSplineLinker::cSplineLinker(sSplineLinkerDesc* p_desc)
	: cObject(9, p_desc, 0), m_spline(0), m_target(0), m_unk0x94(p_desc->m_unk0x64), m_unk0xa0(p_desc->m_unk0x6c),
	  m_unk0xa4(p_desc->m_unk0x70), m_unk0xa8(p_desc->m_unk0x74), m_unk0xac(p_desc->m_unk0x78),
	  m_unk0xb0(p_desc->m_unk0x7c)
{
	m_unk0x98 = 0;
	m_unk0x9c = 0;
	if (p_desc->m_unk0x68) {
		m_unk0x9c = 4;
	}

	if (m_unk0xa0 != 0.0f) {
		m_unk0x9c |= 2;
	}

	if (m_unk0xa4 != 0.0f) {
		m_unk0x9c |= 8;
	}

	if (p_desc->m_unk0x80) {
		m_unk0x9c |= 0x10;
	}
}

// FUNCTION: LEGORACERS2 0x4d6c00
void cSplineLinker::FUN_004a2f10()
{
	cObject::FUN_004a2f10();
	m_name = *(sName24*) &m_desc->m_placement;
	m_targetName = *(sName24*) ((char*) m_desc + 0x4c);
	{
		sName24 empty(g_unk0x553888);
		if (!m_name.FUN_inline_Equals(&empty)) {
			m_spline = (cSplineObject*) FUN_004a37f0(&m_name, 1, 0);
		} else {
			m_unk0x9c |= 0x80;
		}
	}

	{
		sName24 empty(g_unk0x553888);
		if (!m_targetName.FUN_inline_Equals(&empty)) {
			cObject* target = FUN_004a37f0(&m_targetName, 1, 0);
			m_target = (cGeneralStatic*) target;
			FUN_inline_SyncBody(target->m_unk0x54);
			cSplineObject* spline = m_spline;
			if (spline) {
				float len = spline->m_length;
				m_length = len;
			} else {
				m_length = 0;
			}

			if (m_unk0x9c & 8) {
				if (m_unk0xa4 > 0.0f) {
					float f = m_length * 0.5f;
					if (f < m_unk0xa4) {
						m_unk0xa4 = f;
					}
				} else {
					float f = m_length * -0.5f;
					if (f > m_unk0xa4) {
						m_unk0xa4 = f;
					}
				}
			}

			m_unk0x98 = m_unk0xb0 * m_length * 0.01f;
			if (!(m_unk0x9c & 0x10)) {
				return;
			}

			if (!m_target) {
				return;
			}

			if (!spline) {
				return;
			}

			sVec3 pos = m_target->m_desc->m_placement.m_pos;
			sVec3 out;
			spline->FUN_004d0f60(&out, 0, 0);
			pos -= out;
			m_unk0xb4 = pos;
			return;
		}

		m_unk0x9c |= 0x80;
	}
}

// FUNCTION: LEGORACERS2 0x4d6e30
int cSplineLinker::VTable0x18(float p_time)
{
	if (m_unk0x9c & 0x80) {
		return 0;
	}

	FUN_004d6e60(m_spline, m_target, p_time);
	return 1;
}

// FUNCTION: LEGORACERS2 0x4d6e60
void cSplineLinker::FUN_004d6e60(cSplineObject* p_spline, cGeneralStatic* p_target, float p_time)
{
	float t = p_time * m_unk0x94 + m_unk0x98;
	if (t < m_length) {
		if (t < 0.0f) {
			t = t + m_length;
		}
	}
	else {
		t = t - m_length;
	}

	sVec3 point;
	int segment;
	float fraction = p_spline->FUN_004d1d90(&point, t, &segment);
	m_unk0x98 = t;

	sQuat rot;
	rot.m_x = 0.0f;
	rot.m_y = 0.0f;
	rot.m_z = 0.0f;
	rot.m_w = 1.0f;

	if (m_unk0x9c & 4) {
		sVec3 from;
		sVec3 to;
		sVec3 up;

		// The original leaves 'to' unset when bit 3 is set.
		to.m_x = 0.0f;
		to.m_y = 0.0f;
		to.m_z = 0.0f;
		if (!(m_unk0x9c & 8)) {
			p_spline->FUN_004d11c0(&from, segment, fraction);
		}
		else {
			p_spline->FUN_004d1d90(&from, t, &segment);
		}

		p_spline->FUN_004d1390(&up, segment, fraction);
		if (m_unk0x94 < 0.0f) {
			up.m_x = up.m_x * -1.0f;
			up.m_y = up.m_y * -1.0f;
			up.m_z = up.m_z * -1.0f;
		}

		rot.FUN_004a5850(from, to, up, 0);
	}

	sVec3 offset;
	offset.m_x = m_unk0xa8;
	offset.m_y = m_unk0xac;
	offset.m_z = 0.0f;
	sMatrix33 matrix;
	matrix.FUN_004a4d30(&rot);
	offset.FUN_004a4e00(matrix);

	sVec3 pos;
	pos.m_x = point.m_x + offset.m_x;
	pos.m_y = offset.m_y + point.m_y;
	pos.m_z = offset.m_z + point.m_z;
	if (m_unk0x9c & 0x10) {
		pos.m_x = pos.m_x + m_unk0xb4.m_x;
		pos.m_y = pos.m_y + m_unk0xb4.m_y;
		pos.m_z = pos.m_z + m_unk0xb4.m_z;
	}

	cUnk0x54* body = p_target;
	if (body->VTable0x00(0)) {
		sVec3 target = pos;
		sVec3* current = body->VTable0x14();
		sVec3 delta;
		delta.m_x = target.m_x - current->m_x;
		delta.m_y = target.m_y - current->m_y;
		delta.m_z = target.m_z - current->m_z;
		float inverse = 1.0f / p_time;
		AT(float, p_target, 0x118) = inverse * delta.m_x;
		AT(float, p_target, 0x11c) = delta.m_y * inverse;
		AT(float, p_target, 0x120) = delta.m_z * inverse;
		AT(float, p_target, 0x124) = 0.0f;
		AT(float, p_target, 0x128) = 0.0f;
		AT(float, p_target, 0x12c) = 0.0f;
		float mass = AT(float, p_target, 0x178);
		AT(float, p_target, 0x10c) = mass * AT(float, p_target, 0x118);
		AT(float, p_target, 0x110) = mass * AT(float, p_target, 0x11c);
		AT(float, p_target, 0x114) = mass * AT(float, p_target, 0x120);
		AT(float, p_target, 0x100) = 0.0f;
		AT(float, p_target, 0x104) = 0.0f;
		AT(float, p_target, 0x108) = 0.0f;
	}

	sVec3 target = pos;
	sVec3* current = body->VTable0x14();
	sVec3 delta;
	delta.m_x = target.m_x - current->m_x;
	delta.m_y = target.m_y - current->m_y;
	delta.m_z = target.m_z - current->m_z;
	float inverse = 1.0f / p_time;
	AT(float, p_target, 0x118) = inverse * delta.m_x;
	AT(float, p_target, 0x11c) = delta.m_y * inverse;
	AT(float, p_target, 0x120) = delta.m_z * inverse;

	body->VTable0x20(&pos);
	if (m_unk0x9c & 4) {
		body->VTable0x24(&rot);
	}
}

// FUNCTION: LEGORACERS2 0x4d7260
void cSplineLinker::FUN_004d7260(float p_a)
{
	m_unk0x94 = p_a;
}

// FUNCTION: LEGORACERS2 0x4d7270
void cSplineLinker::FUN_004d7270(cSplineObject* p_spline, cGeneralStatic* p_target, int p_flag, float p_a)
{
	if (p_flag) {
		m_unk0x9c = 4;
	} else {
		m_unk0x9c = 0;
	}

	m_unk0x94 = p_a;
	m_spline = p_spline;
	m_target = p_target;
	FUN_inline_SyncBody((cUnk0x54*) ((char*) p_target + 0x58));
	float len = m_spline->m_length;
	m_length = len;
	m_unk0x98 = 0;
}

// FUNCTION: LEGORACERS2 0x4d7300
void cSplineLinker::FUN_004d7300()
{
	cGeneralStatic* target = m_target;
	if (target) {
		cUnk0x54* body = (cUnk0x54*) ((char*) target + 0x58);
		body->m_unk0x0c.m_bit0 = 0;
	}

	m_unk0x9c |= 0x80;
}

// FUNCTION: LEGORACERS2 0x4d7360
cObject* cSplineLinkerFactory::FUN_004a3e60(int p_unused, sObjectDesc* p_desc)
{
	return new cSplineLinker((sSplineLinkerDesc*) p_desc);
}

// FUNCTION: LEGORACERS2 0x4d7390
int cSplineLinkerFactory::VTable0x0c(void* p_aV, int* p_bV, int p_c, unsigned int p_dV)
{
	int p_a = (int) p_aV;
	int p_b = (int) p_bV;
	int p_d = (int) p_dV;
	sSplineLinkerDesc* desc = (sSplineLinkerDesc*) p_a;
	switch (p_c) {
	case 2:
		if ((unsigned int) p_d < 0x84) {
			return 0;
		}

		*(unsigned int*) p_b = 0x84;
		desc->m_unk0x74 = 0;
		desc->m_unk0x78 = 0;
		desc->m_unk0x7c = 0;
		return 1;
	}

	return 0;
}
