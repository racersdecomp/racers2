#include "speedconv.h"
#include "constraint.h"

#include "maths.h"

// Compilation unit 0x4cd7a0 - 0x4cdd50: cPassiveForceObject. 0x4cd7a0 (jmp thunk) / 0x4cd7b0: the
// compiler-generated maths.h 2 pi initialiser (not annotated).

// GLOBAL: LEGORACERS2 0x5368d8
const float cPassiveForceObject::m_MaxContactDepth = 0.03f;

// GLOBAL: LEGORACERS2 0x5368dc
const float cPassiveForceObject::m_MaxContactNormalSpeed = 0.3f;

// FUNCTION: LEGORACERS2 0x4cd7c0
cPassiveForceObject::cPassiveForceObject() : m_force(0, 0, 0)
{
	m_ends[0].Initialise(0);
	m_ends[1].Initialise(0);
}

// FUNCTION: LEGORACERS2 0x4cd820
int cPassiveForceObject::ForceObjectIsSleeping()
{
	int i;
	cMaterialPoint* end;
	for (i = 0, end = m_ends; i < 2; i++, end++) {
		cUnk0x54RigidView* body = end->m_body;
		if (body->VTable0x00(0) && !body->FUN_inline_IsFrozen()) {
			return 0;
		}
	}

	return 1;
}

// FUNCTION: LEGORACERS2 0x4cd870
void cPassiveForceObject::GetWorldPositionDiff(Vector* p_out)
{
	Vector otherPos;
	m_ends[0].GetWorldPos(&otherPos);
	m_ends[1].GetWorldPos(p_out);
	*p_out -= otherPos;
}

// FUNCTION: LEGORACERS2 0x4cd8c0
void cPassiveForceObject::GetWorldVelocityDiff(Vector* p_out)
{
	Vector otherVel;
	m_ends[0].GetWorldVel(p_out);
	m_ends[1].GetWorldVel(&otherVel);
	*p_out -= otherVel;
}

// FUNCTION: LEGORACERS2 0x4cd910
void cPassiveForceObject::ApplyForce(int p_reverse)
{
	if (ForceObjectIsSleeping()) {
		return;
	}

	int applied = 0;
	for (int i = 0; i < 2; i++) {
		if (!m_ends[i].m_static) {
			cUnk0x54RigidView* body = m_ends[i].m_body;
			if (!body->FUN_inline_IsFrozen()) {
				applied = 1;
				Vector impulse = m_force;
				if (i == 1) {
					impulse *= -1.0f;
				}
				if (p_reverse) {
					impulse *= -1.0f;
				}

				body->m_unk0xfc += impulse;
				Vector offset = m_ends[i].m_unk0x1c;
				Vector torque;
				torque.FUN_inline_Cross(offset, impulse);
				body->m_unk0x108 += torque;
			}
		}
	}

	if (applied) {
		cMaterialPoint* end = m_ends;
		for (int j = 2; j != 0; j--, end++) {
			if (!end->m_static && end->m_body->FUN_inline_IsFrozen()) {
				end->m_body->m_unk0xa0 = 1;
			}
		}
	}
	int static0 = m_ends[0].m_static;
	int static1 = m_ends[1].m_static;
	if (!static0 && static1) {
		((cAtomPhysics*) m_ends[0].m_body)->TryToSleep();
	}
	else if (static0 && !static1) {
		((cAtomPhysics*) m_ends[1].m_body)->TryToSleep();
	}
}

// FUNCTION: LEGORACERS2 0x4cdb00
void cPassiveForceObject::SetupContactPoints(const sUnk0x4cdb00Desc* p_desc)
{
	for (int i = 0; i < 2; i++) {
		cUnk0x54RigidView* body = p_desc->m_body[i];
		const Vector* src = i == 0 ? &p_desc->m_point0 : &p_desc->m_point1;

		Vector point = *src;
		cUnk0x54RigidView* parent = body->VTable0x28();
		while (parent) {
			Vector offset;
			((cAtomPhysics*) body)->GetRelativeAttachedPos(&offset);
			point += offset;
			body = parent;
			parent = body->VTable0x28();
		}

		if (body->VTable0x00(0)) {
			point.TransposedMatMul(*body->VTable0x18());
		}
		else {
			point += *body->VTable0x14();
		}

		sUnk0x4cdd70Attach attach;
		attach.m_point = point;
		attach.m_body = body;
		m_ends[i].InitialiseWR(&attach, 0);
	}
}

// FUNCTION: LEGORACERS2 0x4cdc10
void cReactiveForceObject::GetWorldAccelDiff(Vector* p_out)
{
	Vector otherAccel;
	m_ends[0].GetWorldAcceleration(p_out);
	m_ends[1].GetWorldAcceleration(&otherAccel);
	*p_out -= otherAccel;
}

// FUNCTION: LEGORACERS2 0x4cdc60
void cReactiveForceObject::GetWorldForceToProduceAccelerationInDirection(Vector* p_out, const Vector* p_target, const Vector* p_dir)
{
	*p_out = *p_dir;
	p_out->FUN_004a4e00(m_unk0x68);
	Vector response = *p_out;
	float scale = p_target->Dot(*p_dir) / response.Dot(*p_dir);
	p_out->m_x = scale * p_dir->m_x;
	p_out->m_y = scale * p_dir->m_y;
	p_out->m_z = scale * p_dir->m_z;
}

// FUNCTION: LEGORACERS2 0x4cdd00
void cReactiveForceObject::CacheMassMatrix(int p_invert)
{
	Matrix otherInvMass;
	m_ends[0].GetEffectiveInvMassMatrix(&m_unk0x68);
	m_ends[1].GetEffectiveInvMassMatrix(&otherInvMass);
	m_unk0x68.FUN_004a5110(otherInvMass);
	if (p_invert) {
		m_unk0x8c.Invert(m_unk0x68);
	}
}
