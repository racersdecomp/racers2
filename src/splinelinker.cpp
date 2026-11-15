#include "maths.h"
#include "splinelinker.h"

// Static initialisers: 0x4d6ae0/0x4d6af0 (2 pi, from maths.h), 0x4d7330/0x4d7340 (the factory).

// GLOBAL: LEGORACERS2 0x67bb20
cSplineLinkerFactory g_splineLinkerFactory("cSplineLinker");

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

// 0x4d6e60 (1021 bytes): not decompiled yet.
// STUB: LEGORACERS2 0x4d6e60
void __stdcall FUN_004d6e60(cSplineObject* p_spline, cGeneralStatic* p_target, float p_time)
{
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
int cSplineLinkerFactory::VTable0x0c(int p_a, int p_b, int p_c, int p_d)
{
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

// STUB: LEGORACERS2 0x4d0f60
void cSplineObject::FUN_004d0f60(sVec3* p_out, int p_a, int p_b)
{
}
