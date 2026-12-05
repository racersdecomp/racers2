#include "speedconv.h"
#include "maths.h"
#include "splineskeleton.h"
#include "vec3init.h"
#include "bodybits.h"

#define AT(T, p, off) (*(T*) ((char*) (p) + (off)))

// Static initialisers: 0x4d6290/0x4d62a0 (2 pi, from maths.h), 0x4d69d0/0x4d69e0 (the factory).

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
void cSplineSkeleton::InitialiseObject()
{
	cObject::InitialiseObject();
	m_name = *(String24*) &m_desc->m_placement;
	m_targetName = *(String24*) ((char*) m_desc + 0x4c);
	m_target = 0;
	m_spline = 0;
	int same;
	{
		String24 empty(g_unk0x553888);
		same = m_name.FUN_inline_Equals(&empty);
	}

	if (!same) {
		m_spline = (cSplineObject*) FUN_004a37f0(&m_name, 1, 0);
		{
			String24 empty(g_unk0x553888);
			same = m_targetName.FUN_inline_Equals(&empty);
		}

		if (!same) {
			cObject* target = FUN_004a37f0(&m_targetName, 1, 0);
			m_target = target;
			cUnk0x54* body = target->m_unk0x54;
			FUN_inline_SyncBody(body);
			float len = m_spline->m_length;
			m_length = len;
			float* scale = (float*) &m_unk0xb4;
			len = len * *scale;
			m_unk0xbc = 1;
			m_unk0x98 = len * 0.01f;
			if (((cSplineTarget*) m_target)->m_unk0x1e4) {
				ResetAnimParams();
			}
			Vector zero;
			zero.m_x = 0;
			zero.m_y = 0;
			zero.m_z = 0;
			*(Vector*) &m_unk0xa0 = zero;
			return;
		}
	}

	m_unk0x9c |= 0x20;
}

// FUNCTION: LEGORACERS2 0x4d64d0
void cSplineSkeleton::SetSplineAndSkeleton(cSplineObject* p_spline, cObject* p_target)
{
	m_spline = p_spline;
	m_target = p_target;
	cUnk0x54* body = p_target->m_unk0x54;
	FUN_inline_SyncBody(body);
	float len = m_spline->m_length;
	m_length = len;
}

// FUNCTION: LEGORACERS2 0x4d6530
void cSplineSkeleton::StartMotion()
{
	if (m_target && m_spline) {
		float distance = *(float*) &m_unk0xb4 * m_length * 0.01f;
		m_unk0x9c &= 0xffffffdf;
		m_unk0x98 = distance;
		cUnk0x54* body = m_target->m_unk0x54;
		FUN_inline_SyncBody(body);
	}
}

// FUNCTION: LEGORACERS2 0x4d65a0
void cSplineSkeleton::FUN_004d65a0()
{
	if (m_target && m_spline) {
		cUnk0x54* body = m_target->m_unk0x54;
		FUN_inline_SetBit0(body, 0);
		m_unk0x9c |= 0x20;
	}
}

// The moved object's body (the sub-object at 0x58), read through m_target at each use.
#define SKEL_BODY(o) ((cUnk0x54*) ((char*) (o) + 0x58))

// The identity rotation (inline constructor); the caller then aims it with CreateLineOfSightOri.
struct sQuatLook : public Quaternion {
	sQuatLook()
	{
		*(Vector*) this = sVec3Init(0.0f, 0.0f, 0.0f);
		m_w = 1.0f;
	}
};

// p_out = p_in * p_s (the scale stays on the FPU stack).
inline void FUN_inline_SkelScale(Vector& p_out, const Vector& p_in, float p_s)
{
	p_out.m_x = p_s * p_in.m_x;
	p_out.m_y = p_s * p_in.m_y;
	p_out.m_z = p_s * p_in.m_z;
}

// FUNCTION: LEGORACERS2 0x4d65d0
int cSplineSkeleton::UpdateObject(float p_time)
{
	if (m_unk0x9c & 0x20) {
		return 0;
	}

	if (m_unk0xbc && ((cSplineTarget*) m_target)->m_unk0x1e4) {
		ResetAnimParams();
	}

	// x, y: sideways drift speeds; z: speed along the spline
	Vector drift = AT(Vector, m_target, 0x1f8);
	*(float*) &m_unk0x94 = drift.m_z;
	*(float*) &m_unk0xa0 = drift.m_x * p_time + *(float*) &m_unk0xa0;
	*(float*) &m_unk0xa4 = drift.m_y * p_time + *(float*) &m_unk0xa4;

	float distance = drift.m_z * p_time + m_unk0x98;
	if (distance >= m_length) {
		if (m_unk0x9c & 2) {
			distance = distance - m_length;
		}
		else {
			distance = m_length;
		}
	}
	else if (distance < 0.0f) {
		if (m_unk0x9c & 2) {
			distance = distance + m_length;
		}
		else {
			distance = 0.0f;
		}
	}

	Vector point;
	int segment;
	float fraction = m_spline->GetPointAtDistance(&point, distance, &segment);
	m_unk0x98 = distance;

	sVec3Init up(0.0f, 1.0f, 0.0f);
	if (m_unk0x9c & 4) {
		m_spline->GetNormal(&up, segment, fraction);
	}

	Vector tangent;
	m_spline->GetDirection(&tangent, segment, fraction);

	sQuatLook rot;
	sVec3Init origin(0.0f, 0.0f, 0.0f);
	rot.CreateLineOfSightOri(tangent, origin, up, 0);

	Vector offset = *(Vector*) &m_unk0xa0;
	offset.m_x = offset.m_x + *(float*) &m_unk0xac;
	offset.m_y = offset.m_y + *(float*) &m_unk0xb0;
	Matrix matrix;
	matrix.FUN_004a4d30(&rot);
	offset.FUN_004a4e00(matrix);
	point += offset;

	if (SKEL_BODY(m_target)->VTable0x00(0)) {
		// The body is simulated: give it the velocity that reaches the point in this step.
		Vector delta = point;
		delta -= *SKEL_BODY(m_target)->GetPos();
		Vector& velocity = AT(Vector, m_target, 0x118);
		delta *= 1.0f / p_time;
		velocity = delta;
		AT(Vector, m_target, 0x124) = sVec3Init(0.0f, 0.0f, 0.0f);
		FUN_inline_SkelScale(AT(Vector, m_target, 0x10c), AT(Vector, m_target, 0x118), AT(float, m_target, 0x178));
		AT(Vector, m_target, 0x100) = sVec3Init(0.0f, 0.0f, 0.0f);
	}

	SKEL_BODY(m_target)->SetPos(&point);
	SKEL_BODY(m_target)->SetRot(&rot);
	return 1;
}

// GLOBAL: LEGORACERS2 0x67bb00
cRegisterSplineSkeleton g_splineSkeletonFactory = cRegisterSplineSkeleton("cSplineSkeleton");

// GLOBAL: LEGORACERS2 0x54aca4
cObjectFactory* g_unk0x54aca4 = &g_splineSkeletonFactory;

// FUNCTION: LEGORACERS2 0x4d6a30
int cRegisterSplineSkeleton::ConvertInitDataToNewFormat(void* p_aV, int* p_bV, int p_command, unsigned int p_dV)
{
	int p_a = (int) p_aV;
	int p_b = (int) p_bV;
	int p_d = (int) p_dV;
	sSplineSkeletonDesc* desc = (sSplineSkeletonDesc*) p_a;
	switch (p_command) {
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
void cSplineSkeleton::ResetAnimParams()
{
	((cSplineTarget*) m_target)->m_unk0x1e4->ResetAnimations();
	float runSpeed = *(float*) &m_unk0xb8;
	((cSplineTarget*) m_target)->m_unk0x1e4->m_runSpeed = runSpeed;
	m_unk0xbc = 0;
}
