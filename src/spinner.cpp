// This unit's pi (maths.h's g_pi is made an alias of it: one copy in .rdata, rule D3).
// GLOBAL: LEGORACERS2 0x536b20
static const float c_pi = 3.1415927f;
#define LR2_UNIT_PI c_pi

#include "speedconv.h"
#include "spinner.h"

#include "maths.h"
#include "memmanager.h"

#include <math.h>

// Compilation unit 0x4d73d0 - 0x4d7890: cSpinner and its factory. Not annotated
// (compiler-generated): 0x4d73d0 (jmp thunk) / 0x4d73e0, the maths.h 2 pi initialiser (copy at
// 0x67bb5c, pi at 0x536b20), and 0x4d7830 (jmp thunk) / 0x4d7840, the construction of
// g_unk0x67bb40 (cRegisterSpinner has no destructor, so there is no atexit).

// g_unk0x5790d0 (stubs.h, declared int) is the frame time as a float.
#define FRAME_TIME (*(float*) &g_unk0x5790d0)

// FUNCTION: LEGORACERS2 0x4d73f0
cSpinner::cSpinner(sObjectDesc* p_desc)
	: cObject(13, p_desc, 0), m_axis(((sSpinnerDesc*) p_desc)->m_axis), m_speed(((sSpinnerDesc*) p_desc)->m_speed),
	  m_direction(1), m_offset(0), m_basePos(0, 0, 0)
{
}

// FUNCTION: LEGORACERS2 0x4d7460
void cSpinner::CalculateRotationQuat()
{
	m_angle = ((g_pi * m_speed * 2.0f) * (1.0f / 60.0f)) * FRAME_TIME;
	m_axis.FUN_004a4c80();

	// Quaternion (stubs.h) does not derive from Vector yet, hence the casts.
	float half = m_angle * 0.5f;
	Quaternion rot;
	(Vector&) rot = m_axis;
	(Vector&) rot *= (float) sin(half);
	rot.m_w = (float) cos(half);
	m_rot = rot;
	m_rot.Normalise();
}

// The base position is written through a reference parameter: the m_offset load after it stays below
// the stores (REF-1; a plain Vector copy lets it rise above them).
static inline void FUN_inline_SetBasePos(Vector& p_dst, const Vector& p_src)
{
	p_dst = p_src;
}

// FUNCTION: LEGORACERS2 0x4d7510
void cSpinner::InitialiseObject()
{
	cObject::InitialiseObject();

	if (m_parent) {
		cSpinnerBodyView* body = FUN_inline_Body();
		int on = 1;
		if (!body->VTable0x00(0)) {
			on = 0;
		}
		body->m_unk0x0c.m_bit0 = on;
	}

	m_speed = FUN_inline_Desc()->m_speed;
	m_axis = FUN_inline_Desc()->m_axis;
	CalculateRotationQuat();

	if (FUN_inline_Desc()->m_range < 1e-6f || FUN_inline_Desc()->m_moveSpeed < 1e-6f ||
		FUN_inline_Desc()->m_direction.FUN_inline_LengthSq() < 1e-7f) {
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
			cSpinnerBodyView* body = FUN_inline_Body();
			if (body) {
				Vector* pos = body->VTable0x14();
				FUN_inline_SetBasePos(*(Vector*) &m_basePos, *pos);
				p = *pos;
				Vector& dir = FUN_inline_Desc()->m_direction;
				FUN_inline_AddScaled(p, dir, m_offset);
				body->VTable0x20(&p);
			}
		}
	}
}

// FUNCTION: LEGORACERS2 0x4d7680
int cSpinner::VTable0x18(float p_dt)
{
	if (m_parent) {
		cSpinnerBodyView* body = FUN_inline_Body();
		if (body) {
			{
				Quaternion rot = *body->VTable0x1c();
				rot.FUN_004a5500(m_rot);
				rot.Normalise();
				body->VTable0x24(&rot);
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
				body->VTable0x20(&p);
			}

			if (FUN_inline_Body()->VTable0x00(0)) {
				Vector& spin = body->m_unk0xcc;
				Vector& move = body->m_unk0xc0;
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
cRegisterSpinner g_unk0x67bb40;

// GLOBAL: LEGORACERS2 0x54accc
cObjectFactory* g_unk0x54accc = &g_unk0x67bb40;

