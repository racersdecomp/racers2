#include "spinner.h"

#include "maths.h"
#include "memmanager.h"

#include <math.h>

// Compilation unit 0x4d73d0 - 0x4d7890: cSpinner and its factory. Not annotated
// (compiler-generated): 0x4d73d0 (jmp thunk) / 0x4d73e0, the maths.h 2 pi initialiser (copy at
// 0x67bb5c, pi at 0x536b20), and 0x4d7830 (jmp thunk) / 0x4d7840, the construction of
// g_unk0x67bb40 (cSpinnerFactory has no destructor, so there is no atexit).

// maths.h's per-unit pi (annotated so that reccmp resolves this unit's copy).
// GLOBAL: LEGORACERS2 0x536b20
extern const float g_pi;

// GLOBAL: LEGORACERS2 0x67bb40
cSpinnerFactory g_unk0x67bb40;

// GLOBAL: LEGORACERS2 0x54accc
cObjectFactory* g_unk0x54accc = &g_unk0x67bb40;

// g_unk0x5790d0 (stubs.h, declared int) is the frame time as a float.
#define FRAME_TIME (*(float*) &g_unk0x5790d0)

// FUNCTION: LEGORACERS2 0x4d73f0
cSpinner::cSpinner(sObjectDesc* p_desc)
	: cObject(13, p_desc, 0), m_axis(((sSpinnerDesc*) p_desc)->m_axis), m_speed(((sSpinnerDesc*) p_desc)->m_speed),
	  m_direction(1), m_offset(0), m_basePos(0, 0, 0)
{
}

// FUNCTION: LEGORACERS2 0x4d7460
void cSpinner::FUN_004d7460()
{
	m_angle = ((g_pi * m_speed * 2.0f) * (1.0f / 60.0f)) * FRAME_TIME;
	m_axis.FUN_004a4c80();

	// sQuat (stubs.h) does not derive from sVec3 yet, hence the casts.
	float half = m_angle * 0.5f;
	sQuat rot;
	(sVec3&) rot = m_axis;
	(sVec3&) rot *= (float) sin(half);
	rot.m_w = (float) cos(half);
	m_rot = rot;
	m_rot.FUN_004a5310();
}

// FUNCTION: LEGORACERS2 0x4d7510
void cSpinner::FUN_004a2f10()
{
	cObject::FUN_004a2f10();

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
	FUN_004d7460();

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
			cSpinnerBodyView* body = FUN_inline_Body();
			if (body) {
				sVec3* pos = body->VTable0x14();
				m_basePos = *pos;
				sVec3 p = *pos;
				FUN_inline_AddScaled(p, FUN_inline_Desc()->m_direction, m_offset);
				body->VTable0x20(&p);
			}
		}
	}
}

// Slot 0x18 is int (float p_dt) in the original (cObject's default 0x403900 is xor eax, eax;
// ret 4) and this override returns 1 on every path, but objectlist.h declares the slot
// void (int p_time). With the true signature (and `return 1;` on both paths) this reaches 95.8%.
// FUNCTION: LEGORACERS2 0x4d7680
void cSpinner::VTable0x18(int p_time)
{
	float p_dt = *(float*) &p_time;

	if (m_parent) {
		cSpinnerBodyView* body = FUN_inline_Body();
		if (body) {
			{
				sQuat rot = *body->VTable0x1c();
				rot.FUN_004a5500(m_rot);
				rot.FUN_004a5310();
				body->VTable0x24(&rot);
			}

			sSpinnerDesc* desc = FUN_inline_Desc();
			int direction = m_direction;
			if (direction) {
				float step = direction * desc->m_moveSpeed * p_dt;
				m_offset += step;
				if (m_offset < 0.0f || m_offset > desc->m_range) {
					m_direction = -direction;
					m_offset -= step;
				}

				sVec3 p = m_basePos;
				float offset = m_offset;
				p.m_x = offset * desc->m_direction.m_x + p.m_x;
				p.m_y = offset * desc->m_direction.m_y + p.m_y;
				p.m_z = offset * desc->m_direction.m_z + p.m_z;
				body->VTable0x20(&p);
			}

			if (FUN_inline_Body()->VTable0x00(0)) {
				sVec3& spin = body->m_unk0xcc;
				sVec3& move = body->m_unk0xc0;
				spin = desc->m_axis;
				spin *= ((g_pi * 2.0f) * (1.0f / 60.0f)) * desc->m_speed;
				move = desc->m_direction;
				move *= m_direction * desc->m_moveSpeed;
			}
		}
	}
}

// FUNCTION: LEGORACERS2 0x4d7860
cObject* cSpinnerFactory::FUN_004a3e60(int p_unused, sObjectDesc* p_desc)
{
	return new cSpinner(p_desc);
}
