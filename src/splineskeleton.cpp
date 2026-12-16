#include "speedconv.h"
#include "maths.h"
#include "splineskeleton.h"
#include "generalmobile.h"
#include "skeleton.h"
#include "animmaster.h"

// Static initialisers: 0x4d6290/0x4d62a0 (2 pi, from maths.h), 0x4d69d0/0x4d69e0 (the factory).

// FUNCTION: LEGORACERS2 0x4d62b0
cSplineSkeleton::cSplineSkeleton(sInitSplineSkeleton* p_desc)
	: cObject(tGeneralM2, p_desc, 0), m_spline(0), m_target(0), m_speed(0.0f), m_drift(0.0f, 0.0f, 0.0f),
	  m_offsetX(p_desc->m_offsetX), m_offsetY(p_desc->m_offsetY), m_startPercent(p_desc->m_startPercent),
	  m_runSpeed(p_desc->m_runSpeed), m_unk0xbc(0)
{
	m_distance = 0;
	m_unk0x9c = 2;
}

// FUNCTION: LEGORACERS2 0x4d6350
void cSplineSkeleton::InitialiseObject()
{
	cObject::InitialiseObject();
	sInitSplineSkeleton* desc = (sInitSplineSkeleton*) m_desc;
	m_name = desc->m_splineName;
	m_targetName = desc->m_targetName;
	m_target = 0;
	m_spline = 0;
	int same;
	{
		String24 empty(g_emptyName);
		same = m_name.FUN_inline_Equals(&empty);
	}

	if (!same) {
		m_spline = (cSplineObject*) cObject::GetcObject(m_name, 1, 0);
		{
			String24 empty(g_emptyName);
			same = m_targetName.FUN_inline_Equals(&empty);
		}

		if (!same) {
			cObject* target = cObject::GetcObject(m_targetName, 1, 0);
			m_target = (cSkeleton*) target;
			cAtomPhysics* body = target->m_pPhysicsObject;
			FUN_inline_SyncBody(body);
			float len = m_spline->m_length;
			m_length = len;
			float& startPercent = m_startPercent; // UNSURE-REF: reference local reproduces original order; author intent unverified
			len = len * startPercent;
			m_unk0xbc = 1;
			m_distance = len * 0.01f;
			if (m_target->m_unk0x1e4) {
				ResetAnimParams();
			}
			Vector zero;
			zero.m_x = 0;
			zero.m_y = 0;
			zero.m_z = 0;
			m_drift = zero;
			return;
		}
	}

	m_unk0x9c |= 0x20;
}

// FUNCTION: LEGORACERS2 0x4d64d0
void cSplineSkeleton::SetSplineAndSkeleton(cSplineObject* p_spline, cSkeleton* p_target)
{
	m_spline = p_spline;
	m_target = p_target;
	cAtomPhysics* body = p_target->cObject::m_pPhysicsObject;
	FUN_inline_SyncBody(body);
	float len = m_spline->m_length;
	m_length = len;
}

// FUNCTION: LEGORACERS2 0x4d6530
void cSplineSkeleton::StartMotion()
{
	if (m_target && m_spline) {
		float distance = m_startPercent * m_length * 0.01f;
		m_unk0x9c &= 0xffffffdf;
		m_distance = distance;
		cAtomPhysics* body = m_target->cObject::m_pPhysicsObject;
		FUN_inline_SyncBody(body);
	}
}

// FUNCTION: LEGORACERS2 0x4d65a0
void cSplineSkeleton::StopMotion()
{
	if (m_target && m_spline) {
		cAtomPhysics* body = m_target->cObject::m_pPhysicsObject;
		body->SetPathedMobile(0);
		m_unk0x9c |= 0x20;
	}
}


// FUNCTION: LEGORACERS2 0x4d65d0
int cSplineSkeleton::UpdateObject(float p_time)
{
	if (m_unk0x9c & 0x20) {
		return 0;
	}

	if (m_unk0xbc && m_target->m_unk0x1e4) {
		ResetAnimParams();
	}

	// x, y: sideways drift speeds; z: speed along the spline
	Vector drift = m_target->m_unk0x1f8;
	m_speed = drift.m_z;
	m_drift.m_x = drift.m_x * p_time + m_drift.m_x;
	m_drift.m_y = drift.m_y * p_time + m_drift.m_y;

	float distance = drift.m_z * p_time + m_distance;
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
	float fraction = m_spline->GetPointAtDistance(point, distance, segment);
	m_distance = distance;

	Vector up(0.0f, 1.0f, 0.0f);
	if (m_unk0x9c & 4) {
		m_spline->GetNormal(up, segment, fraction);
	}

	Vector tangent;
	m_spline->GetDirection(tangent, segment, fraction);

	Quaternion rot(Vector(0.0f, 0.0f, 0.0f), 1.0f);
	Vector origin(0.0f, 0.0f, 0.0f);
	rot.CreateLineOfSightOri(tangent, origin, up, 0);

	Vector offset = m_drift;
	offset.m_x = offset.m_x + m_offsetX;
	offset.m_y = offset.m_y + m_offsetY;
	Matrix matrix;
	matrix = rot;
	offset *= matrix;
	point += offset;

	if (m_target->IsMobile(0)) {
		// The body is simulated: give it the velocity that reaches the point in this step.
		Vector delta = point;
		delta -= *m_target->GetPos();
		Vector& velocity = m_target->GetVel(); // UNSURE-REF: reference local reproduces original order; author intent unverified
		delta *= 1.0f / p_time;
		velocity = delta;
		m_target->m_w = Vector(0.0f, 0.0f, 0.0f);
		m_target->m_l.SetScaled(m_target->GetVel(), m_target->m_mass);
		m_target->m_p = Vector(0.0f, 0.0f, 0.0f);
	}

	m_target->SetPos(point);
	m_target->SetRot(rot);
	return 1;
}

// GLOBAL: LEGORACERS2 0x67bb00
cRegisterSplineSkeleton g_splineSkeletonFactory = cRegisterSplineSkeleton("cSplineSkeleton");

// GLOBAL: LEGORACERS2 0x54aca4
cObjectFactory* g_unk0x54aca4 = &g_splineSkeletonFactory;

// FUNCTION: LEGORACERS2 0x4d6a30
int cRegisterSplineSkeleton::ConvertInitDataToNewFormat(void* p_aV, unsigned int& p_bV, int p_command, unsigned int p_dV)
{
	sInitSplineSkeleton* desc = (sInitSplineSkeleton*) p_aV;
	switch (p_command) {
	case 2:
		if (p_dV < 0x74) {
			return 0;
		}
		p_bV = 0x74;
		desc->m_offsetX = 0.0f;
		desc->m_offsetY = 0.0f;
		desc->m_startPercent = 0.0f;
		desc->m_runSpeed = 1.0f;
		return 1;
	case 3:
		if (p_dV < 0x74) {
			return 0;
		}
		p_bV = 0x74;
		desc->m_runSpeed = 1.0f;
		return 1;
	}

	return 0;
}

// FUNCTION: LEGORACERS2 0x4d6aa0
void cSplineSkeleton::ResetAnimParams()
{
	m_target->m_unk0x1e4->ResetAnimations();
	float runSpeed = m_runSpeed;
	m_target->m_unk0x1e4->m_runSpeed = runSpeed;
	m_unk0xbc = 0;
}
