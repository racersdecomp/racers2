#include "maths.h"
#include "splineskeleton.h"

// Static initialisers: 0x4d6290/0x4d62a0 (2 pi, from maths.h), 0x4d69d0/0x4d69e0 (the factory).

// GLOBAL: LEGORACERS2 0x67bb00
cSplineSkeletonFactory g_splineSkeletonFactory("cSplineSkeleton");

// FUNCTION: LEGORACERS2 0x4d62b0
cSplineSkeleton::cSplineSkeleton(sSplineSkeletonDesc* p_desc)
	: cObject(7, p_desc, 0), m_spline(0), m_target(0), m_unk0x94(0), m_unk0xa0(0), m_unk0xa4(0), m_unk0xa8(0),
	  m_unk0xac(p_desc->m_unk0x64), m_unk0xb0(p_desc->m_unk0x68), m_unk0xb4(p_desc->m_unk0x6c),
	  m_unk0xb8(p_desc->m_unk0x70), m_unk0xbc(0)
{
	m_unk0x98 = 0;
	m_unk0x9c = 2;
}

// FUNCTION: LEGORACERS2 0x4d6350
void cSplineSkeleton::FUN_004a2f10()
{
	cObject::FUN_004a2f10();
	m_name = *(sName24*) &m_desc->m_placement;
	m_targetName = *(sName24*) ((char*) m_desc + 0x4c);
	m_target = 0;
	m_spline = 0;
	int same;
	{
		sName24 empty(g_unk0x553888);
		same = m_name.FUN_inline_Equals(&empty);
	}

	if (!same) {
		m_spline = (cSplineObject*) FUN_004a37f0(&m_name, 1, 0);
		{
			sName24 empty(g_unk0x553888);
			same = m_targetName.FUN_inline_Equals(&empty);
		}

		if (!same) {
			cObject* target = FUN_004a37f0(&m_targetName, 1, 0);
			m_target = target;
			cUnk0x54* body = target->m_unk0x54;
			FUN_inline_SyncBody(body);
			float len = m_spline->m_length;
			m_length = len;
			len = len * *(float*) &m_unk0xb4;
			m_unk0xbc = 1;
			m_unk0x98 = len * 0.01f;
			if (((cSplineTarget*) m_target)->m_unk0x1e4) {
				FUN_004d6aa0();
			}
			sVec3 zero;
			zero.m_x = 0;
			zero.m_y = 0;
			zero.m_z = 0;
			*(sVec3*) &m_unk0xa0 = zero;
			return;
		}
	}

	m_unk0x9c |= 0x20;
}

// FUNCTION: LEGORACERS2 0x4d64d0
void cSplineSkeleton::FUN_004d64d0(cSplineObject* p_spline, cObject* p_target)
{
	m_spline = p_spline;
	m_target = p_target;
	cUnk0x54* body = p_target->m_unk0x54;
	FUN_inline_SyncBody(body);
	float len = m_spline->m_length;
	m_length = len;
}

// FUNCTION: LEGORACERS2 0x4d6530
void cSplineSkeleton::FUN_004d6530()
{
	if (m_target && m_spline) {
		float v = *(float*) &m_unk0xb4 * m_length * 0.01f;
		m_unk0x9c &= 0xffffffdf;
		m_unk0x98 = v;
		cUnk0x54* body = m_target->m_unk0x54;
		FUN_inline_SyncBody(body);
	}
}

// FUNCTION: LEGORACERS2 0x4d65a0
void cSplineSkeleton::FUN_004d65a0()
{
	if (m_target && m_spline) {
		cUnk0x54* body = m_target->m_unk0x54;
		body->m_unk0x0c.m_bit0 = 0;
		m_unk0x9c |= 0x20;
	}
}

// STUB: LEGORACERS2 0x4d65d0
int cSplineSkeleton::VTable0x18(float p_time)
{
	return 1;
}

// FUNCTION: LEGORACERS2 0x4d6a00
cObject* cSplineSkeletonFactory::FUN_004a3e60(int p_unused, sObjectDesc* p_desc)
{
	return new cSplineSkeleton((sSplineSkeletonDesc*) p_desc);
}

// FUNCTION: LEGORACERS2 0x4d6a30
int cSplineSkeletonFactory::VTable0x0c(int p_a, int p_b, int p_c, int p_d)
{
	sSplineSkeletonDesc* desc = (sSplineSkeletonDesc*) p_a;
	switch (p_c) {
	case 2:
		if ((unsigned int) p_d < 0x74) {
			return 0;
		}
		*(unsigned int*) p_b = 0x74;
		desc->m_unk0x64 = 0;
		desc->m_unk0x68 = 0;
		desc->m_unk0x6c = 0;
		*(float*) &desc->m_unk0x70 = 1.0f;
		return 1;
	case 3:
		if ((unsigned int) p_d < 0x74) {
			return 0;
		}
		*(unsigned int*) p_b = 0x74;
		*(float*) &desc->m_unk0x70 = 1.0f;
		return 1;
	}

	return 0;
}

// FUNCTION: LEGORACERS2 0x4d6aa0
void cSplineSkeleton::FUN_004d6aa0()
{
	((cSplineTarget*) m_target)->m_unk0x1e4->FUN_004c5790();
	float v = *(float*) &m_unk0xb8;
	((cSplineTarget*) m_target)->m_unk0x1e4->m_unk0x8c = v;
	m_unk0xbc = 0;
}

// STUB: LEGORACERS2 0x4c5790
void cSplineAnim::FUN_004c5790()
{
}
