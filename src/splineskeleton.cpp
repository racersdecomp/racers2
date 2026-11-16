#include "maths.h"
#include "splineskeleton.h"

#define AT(T, p, off) (*(T*) ((char*) (p) + (off)))

// Static initialisers: 0x4d6290/0x4d62a0 (2 pi, from maths.h), 0x4d69d0/0x4d69e0 (the factory).

// GLOBAL: LEGORACERS2 0x67bb00
cSplineSkeletonFactory g_splineSkeletonFactory = cSplineSkeletonFactory("cSplineSkeleton");

// GLOBAL: LEGORACERS2 0x54aca4
cObjectFactory* g_unk0x54aca4 = &g_splineSkeletonFactory;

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

// FUNCTION: LEGORACERS2 0x4d65d0
int cSplineSkeleton::VTable0x18(float p_time)
{
	if (m_unk0x9c & 0x20) {
		return 0;
	}

	if (m_unk0xbc && ((cSplineTarget*) m_target)->m_unk0x1e4) {
		FUN_004d6aa0();
	}

	char* target = (char*) m_target;
	float driftX = AT(float, target, 0x1f8);
	float driftY = AT(float, target, 0x1fc);
	float speed = AT(float, target, 0x200);
	*(float*) &m_unk0x94 = speed;
	*(float*) &m_unk0xa0 = driftX * p_time + *(float*) &m_unk0xa0;
	*(float*) &m_unk0xa4 = driftY * p_time + *(float*) &m_unk0xa4;

	float t = speed * p_time + m_unk0x98;
	if (t < m_length) {
		if (t < 0.0f) {
			if (m_unk0x9c & 2) {
				t = t + m_length;
			}
			else {
				t = 0.0f;
			}
		}
	}
	else if (m_unk0x9c & 2) {
		t = t - m_length;
	}
	else {
		t = m_length;
	}

	sVec3 point;
	int segment;
	float fraction = m_spline->FUN_004d1d90(&point, t, &segment);
	m_unk0x98 = t;

	sVec3 up;
	up.m_x = 0.0f;
	up.m_y = 1.0f;
	up.m_z = 0.0f;
	if (m_unk0x9c & 4) {
		m_spline->FUN_004d1390(&up, segment, fraction);
	}

	sVec3 tangent;
	m_spline->FUN_004d11c0(&tangent, segment, fraction);

	sVec3 to;
	to.m_x = 0.0f;
	to.m_y = 0.0f;
	to.m_z = 0.0f;
	sQuat rot;
	rot.m_x = 0.0f;
	rot.m_y = 0.0f;
	rot.m_z = 0.0f;
	rot.m_w = 1.0f;
	rot.FUN_004a5850(tangent, to, up, 0);

	sVec3 offset;
	offset.m_x = *(float*) &m_unk0xa0 + *(float*) &m_unk0xac;
	offset.m_y = *(float*) &m_unk0xa4 + *(float*) &m_unk0xb0;
	offset.m_z = *(float*) &m_unk0xa8;
	sMatrix33 matrix;
	matrix.FUN_004a4d30(&rot);
	offset.FUN_004a4e00(matrix);

	sVec3 pos;
	pos.m_x = point.m_x + offset.m_x;
	pos.m_y = point.m_y + offset.m_y;
	pos.m_z = point.m_z + offset.m_z;

	cUnk0x54* body = (cUnk0x54*) (target + 0x58);
	if (body->VTable0x00(0)) {
		sVec3 goal = pos;
		sVec3* current = body->VTable0x14();
		sVec3 delta;
		delta.m_x = goal.m_x - current->m_x;
		delta.m_y = goal.m_y - current->m_y;
		delta.m_z = goal.m_z - current->m_z;
		float inverse = 1.0f / p_time;
		AT(float, target, 0x118) = inverse * delta.m_x;
		AT(float, target, 0x11c) = delta.m_y * inverse;
		AT(float, target, 0x120) = delta.m_z * inverse;
		AT(float, target, 0x124) = 0.0f;
		AT(float, target, 0x128) = 0.0f;
		AT(float, target, 0x12c) = 0.0f;
		float mass = AT(float, target, 0x178);
		AT(float, target, 0x10c) = mass * AT(float, target, 0x118);
		AT(float, target, 0x110) = mass * AT(float, target, 0x11c);
		AT(float, target, 0x114) = mass * AT(float, target, 0x120);
		AT(float, target, 0x100) = 0.0f;
		AT(float, target, 0x104) = 0.0f;
		AT(float, target, 0x108) = 0.0f;
	}

	body->VTable0x20(&pos);
	body->VTable0x24(&rot);
	return 1;
}

// FUNCTION: LEGORACERS2 0x4d6a00
cObject* cSplineSkeletonFactory::FUN_004a3e60(int p_unused, sObjectDesc* p_desc)
{
	return new cSplineSkeleton((sSplineSkeletonDesc*) p_desc);
}

// FUNCTION: LEGORACERS2 0x4d6a30
int cSplineSkeletonFactory::VTable0x0c(void* p_aV, int* p_bV, int p_c, unsigned int p_dV)
{
	int p_a = (int) p_aV;
	int p_b = (int) p_bV;
	int p_d = (int) p_dV;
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
	((cSplineTarget*) m_target)->m_unk0x1e4->m_runSpeed = v;
	m_unk0xbc = 0;
}
