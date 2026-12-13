#include "speedconv.h"
#include "spinner.h"

#include "maths.h"
#include "mobilebody.h" // PS2 cSpinner.cpp instantiated cMobilePhysics / cAtomPhysics inlines (hsolve6)

#include <math.h>

// Compilation unit 0x4d73d0 - 0x4d7890: cSpinner and its factory. Not annotated
// (compiler-generated): 0x4d73d0 (jmp thunk) / 0x4d73e0, the maths.h 2 pi initialiser (copy at
// 0x67bb5c, pi at 0x536b20), and 0x4d7830 (jmp thunk) / 0x4d7840, the construction of
// gRegisterSpinner (cRegisterSpinner has no destructor, so there is no atexit).

// The physics frame time (PS2 cAtomPhysics::PhysicsDeltaTime).
#define FRAME_TIME cAtomPhysics::PhysicsDeltaTime

// FUNCTION: LEGORACERS2 0x4d73f0
cSpinner::cSpinner(sObjectDesc* p_desc)
	: cObject(tGeneralP4, p_desc, 0), m_axis(((sSpinnerDesc*) p_desc)->m_axis), m_speed(((sSpinnerDesc*) p_desc)->m_speed),
	  m_direction(1), m_offset(0), m_basePos(0, 0, 0)
{
}

// FUNCTION: LEGORACERS2 0x4d7460
void cSpinner::CalculateRotationQuat()
{
	m_angle = ((g_pi * m_speed * 2.0f) * (1.0f / 60.0f)) * FRAME_TIME;
	m_axis.Normalise();

	// Axis-angle -> quaternion through the PS2 Quaternion(const Vector&, float) constructor: the temporary's
	// copy into m_rot is what keeps &m_rot (esi) and one element (edi) in callee-saved registers.
	float half = m_angle * 0.5f;
	Vector axis = m_axis;
	axis *= sinf(half);
	m_rot = Quaternion(axis, cosf(half));
	m_rot.Normalise();
}

// FUNCTION: LEGORACERS2 0x4d7510
void cSpinner::InitialiseObject()
{
	cObject::InitialiseObject();

	if (m_parent) {
		cAtomPhysics* body = FUN_inline_Body();
		int on = 1;
		if (!body->IsMobile(0)) {
			on = 0;
		}
		body->m_unk0x0cBits.m_bit0 = on;
	}

	m_speed = FUN_inline_Desc()->m_speed;
	m_axis = FUN_inline_Desc()->m_axis;
	CalculateRotationQuat();

	if (FUN_inline_Desc()->m_range < 1e-6f || FUN_inline_Desc()->m_moveSpeed < 1e-6f ||
		FUN_inline_Desc()->m_direction.GetLengthSquared() < 1e-7f) {
		m_direction = 0;
	}
	else {
		m_direction = 1;
	}

	if (m_direction) {
		m_offset = FUN_inline_Desc()->m_start;
		if (m_offset > FUN_inline_Desc()->m_range) {
			m_offset = FUN_inline_Desc()->m_range;
		}

		if (m_parent) {
			Vector p;
			cAtomPhysics* body = FUN_inline_Body();
			if (body) {
				Vector* pos = body->GetPos();
				m_basePos = *pos;
				p = *pos;
				Vector& dir = FUN_inline_Desc()->m_direction; // UNSURE-REF: reference local reproduces original order; author intent unverified
				p.AddScaled(dir, m_offset);
				body->SetPos(p);
			}
		}
	}
}

// FUNCTION: LEGORACERS2 0x4d7680
int cSpinner::UpdateObject(float p_dt)
{
	if (m_parent) {
		cAtomPhysics* body = FUN_inline_Body();
		if (body) {
			{
				Quaternion rot = *body->GetRot();
				rot *= m_rot;
				rot.Normalise();
				body->SetRot(rot);
			}

			sSpinnerDesc* desc = FUN_inline_Desc();
			int direction = m_direction;
			if (direction) {
				float step = direction * desc->m_moveSpeed * p_dt;
				m_offset += step;
				if (m_offset < 0.0f || m_offset > desc->m_range) {
					m_offset -= step;
					m_direction = -direction;
				}

				Vector p = m_basePos;
				float offset = m_offset;
				p.m_x = offset * desc->m_direction.m_x + p.m_x;
				p.m_y = offset * desc->m_direction.m_y + p.m_y;
				p.m_z = offset * desc->m_direction.m_z + p.m_z;
				body->SetPos(p);
			}

			if (FUN_inline_Body()->IsMobile(0)) {
				Vector& spin = ((cMobilePhysics*) body)->m_w; // UNSURE-REF: reference local reproduces original order; author intent unverified
				Vector& move = ((cMobilePhysics*) body)->m_vel; // UNSURE-REF: reference local reproduces original order; author intent unverified
				spin = desc->m_axis;
				spin *= ((g_pi * 2.0f) * (1.0f / 60.0f)) * desc->m_speed;
				move = desc->m_direction;
				move *= m_direction * desc->m_moveSpeed;
			}
			// Own exit for the main path: the early exits then share an epilogue without ebx and the
			// push of ebx is placed after them (shrink-wrapping, notes/vc6_layout.md B).
			return 1;
		}
	}

	return 1;
}

// GLOBAL: LEGORACERS2 0x67bb40
cRegisterSpinner gRegisterSpinner;

// GLOBAL: LEGORACERS2 0x54accc
cObjectFactory* g_unk0x54accc = &gRegisterSpinner;


// FUNCTION: LEGORACERS2 0x4ba270 FOLDED
void cSpinner::ShutDownObject()
{
	cObject::ShutDownObject();
}
