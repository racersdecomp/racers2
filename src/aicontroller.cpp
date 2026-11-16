#include "aicontroller.h"
#include "engineconsts.h"

#include "aitrack.h" // (u12's aisupervisor.h)
#include "inputstate.h"
#include "eventnames.h"
#include "terrain.h"

#include <math.h>

// Unit 0x453320 - 0x454be0 (units.txt: 29 functions; the two vtable slots that the linker folded
// into the siblings' units are written out here, see aicontroller.h). Static initialisers in
// order: 2 pi (0x453330, thunk 0x453320, from maths.h), g_unk0x56f768 (0x453350), g_unk0x56f734
// (0x453370), g_unk0x56f73c (0x4533a0), g_unk0x56f738 (0x4533d0), g_unk0x56f730 (0x453400) and the
// factory (0x453430). The thunks are not annotated.

// g_unk0x554450 (game mode, 4 = a race with the checkpoint supervisor), g_unk0x554474 (+0x64 is the
// checkpoint supervisor) and g_unk0x5544a4 (the event sink, a cObject) are cGameManager members.
#include "gmglobals.h"

// This unit's pi in .rdata (maths.h g_pi as emitted here); match-only name so reccmp pairs it (rule D3).
// GLOBAL: LEGORACERS2 0x531ecc
static const float c_pi = 3.1415927f;

// The unit's constants, in the order of the original's data (0x531ecc is the pi of maths.h).
// GLOBAL: LEGORACERS2 0x531ed0
const float g_unk2237 = 2.237f;

// GLOBAL: LEGORACERS2 0x531ed4
const float g_unk3600 = 3.6f;

// GLOBAL: LEGORACERS2 0x531ed8
const float g_unk0x0250 = 0.25f;

// GLOBAL: LEGORACERS2 0x531edc
const float g_unk0x0800 = 0.8f;

// GLOBAL: LEGORACERS2 0x531ee0
const float g_unk0x0251 = 0.25f;

// GLOBAL: LEGORACERS2 0x531ee4
const float g_unk0x0500 = 0.5f;

// GLOBAL: LEGORACERS2 0x531ee8
const float g_unk0x9000 = 9.0f;

// GLOBAL: LEGORACERS2 0x531eec
const float g_unk0x0600 = 0.6f;

// GLOBAL: LEGORACERS2 0x531ef0
const float g_unk50 = 50.0f;

// GLOBAL: LEGORACERS2 0x531ef4
const float g_unk1p5 = 1.5f;

// GLOBAL: LEGORACERS2 0x531ef8
const float g_unk0x0210 = 0.21f;

// GLOBAL: LEGORACERS2 0x531efc
const float g_unk2p5 = 2.5f;

// GLOBAL: LEGORACERS2 0x531f00
const float g_unk2 = 2.0f;

// GLOBAL: LEGORACERS2 0x531f04
const float g_unk15 = 15.0f;

// GLOBAL: LEGORACERS2 0x531f08
const float g_unk30 = 30.0f;

// GLOBAL: LEGORACERS2 0x531f0c
const float g_unk42 = 42.0f;

// GLOBAL: LEGORACERS2 0x531f10
const float g_unk20 = 20.0f;

// GLOBAL: LEGORACERS2 0x531f14
const float g_unk5 = 5.0f;

// Object classes (cObject flags >> 13) that FUN_00454070 tries to avoid, in order of preference:
// 5 (bonus objects), 0 (cars).
// GLOBAL: LEGORACERS2 0x531f18
const int g_unk0x531f18[2] = {5, 0};

// GLOBAL: LEGORACERS2 0x56f768
sName24 g_unk0x56f768 = sName24("noname");

// GLOBAL: LEGORACERS2 0x56f734
float g_unk0x56f734 = 1.0f / 0.5f;

// GLOBAL: LEGORACERS2 0x56f73c
float g_unk0x56f73c = 1.0f / g_unk0x0250;

// GLOBAL: LEGORACERS2 0x56f738
float g_unk0x56f738 = g_unk0x0800 * 3.0f - g_unk0x0800;

// GLOBAL: LEGORACERS2 0x56f730
float g_unk0x56f730 = 1.0f / g_unk0x0251;

// GLOBAL: LEGORACERS2 0x56f748
cAIControllerFactory g_aiControllerFactory = cAIControllerFactory("cBergAIObject");

// GLOBAL: LEGORACERS2 0x543560
cObjectFactory* g_unk0x543560 = &g_aiControllerFactory;

// FUNCTION: LEGORACERS2 0x453450
cObject* cAIControllerFactory::FUN_004a3e60(int p_unused, sObjectDesc* p_desc)
{
	return new cAIController(p_desc);
}

// FUNCTION: LEGORACERS2 0x453480
cAIController::cAIController(sObjectDesc* p_desc) : cAIAgent(p_desc)
{
}

// FUNCTION: LEGORACERS2 0x4534b0
void cAIAgent::VTable0x68()
{
	m_unk0x260 = 1;
	m_unk0x26c = 0;
}

// The deleting destructor (0x4534e0) is compiler generated and shared with the siblings.

// Slot 4 of the vtable; the original's copy was folded into 0x459950 (cMechAIObject's unit).
// FUNCTION: LEGORACERS2 0x459950
void cAIAgent::FUN_004a2f10()
{
	cObject::FUN_004a2f10();
	m_unk0x240 = *(float*) &g_unk0x53e3c0->m_unk0x20;
	m_unk0x24c = *(float*) &g_unk0x53e3c0->m_unk0x20;
	m_unk0x244 = 0.3f;
	m_unk0x250 = 1.0f;
	m_unk0x248 = 1.0f;
	VTable0x50();
}

// FUNCTION: LEGORACERS2 0x453500
void cAIController::VTable0x50()
{
	m_radiusSq = 1400.0f;
	if (m_supervisor->m_count > 0) {
		m_section = m_supervisor->m_sections[0];
		m_quad = 0;
	}

	float f = g_unk42 * 0.5f;
	m_unk0x2a8 = 10000.0f;
	m_dir = FUN_inline_Vec3(0.0f, 0.0f, 1.0f);
	m_forward = 1;
	m_unk0x26c = 1;
	m_unk0x2a4 = 1;
	float scaled = f * *(float*) &g_unk0x53e3c0->m_unk0x20;
	m_unk0x254 = scaled + f;
	m_unk0x2e4 = 10000.0f;
	m_tick = 1;
	m_state = 0;
	m_speed = 0.0f;
	m_unk0x2c0 = 0.0f;
	m_unk0x2ac = 0;
	m_unk0x2c4 = 0;
	m_unk0x2b8 = 0.0f;
	m_unk0x2d8 = 0.0f;
	m_unk0x2bc = 0.0f;
	m_unk0x23c = 0.0f;
	m_unk0x2e0 = 0.0f;
	m_target = 0;
	sAINear* entry = m_near;
	for (; entry != &m_near[32]; entry++) {
		entry->m_dist = 0.0f;
		entry->m_dot = 0.0f;
		entry->m_body = 0;
	}

	m_nearCount = 0;
	*(volatile unsigned char*) &m_input.m_flags &= 0xfe;
	*(volatile unsigned char*) &m_input.m_flags &= 0xfd;
	*(volatile unsigned char*) &m_input.m_flags &= 0xfb;
	m_input.m_steer = 0;
	m_input.m_unk0x03 = 0;
}

// FUNCTION: LEGORACERS2 0x453620
void cAIController::VTable0x5c()
{
	m_unk0x2a8 = g_unk0x0800;
	m_unk0x2e4 = g_unk2;
}

// The per-frame update. Work is spread over a 25 frame cycle (m_tick): every odd frame the track
// position and velocity are refreshed, frame 1 collects the nearby objects, 9 chooses the
// direction, 17 chooses an object to avoid.
// FUNCTION: LEGORACERS2 0x453640
int cAIController::VTable0x18(float p_time)
{
	if (g_unk0x554450 == 3) {
		return 0;
	}

	m_unk0x2bc += p_time;
	m_unk0x23c -= p_time;
	if (m_unk0x23c < 0.0f) {
		m_savedPos = *m_car->GetPos();
		m_savedRot = *m_car->GetRot();
		m_unk0x23c = 2.0f;
	}

	m_unk0x2e0 += p_time;
	if (m_unk0x2e0 > m_unk0x2e4) {
		FUN_00454b00();
	}

	m_tick++;
	if (m_tick & 1) {
		sMatrix33* matrix = m_car->GetMatrix();
		sVec3 dir;
		dir.m_x = matrix->FUN_inline_Get(2);
		dir.m_y = matrix->FUN_inline_Get(5);
		dir.m_z = matrix->FUN_inline_Get(8);
		m_vel = m_car->m_unk0xc0;
		if (m_supervisor->m_count > 0 && m_section != 0) {
			m_lastSection = m_section;
			m_lastQuad = m_quad;
			m_supervisor->FUN_004b6230(&m_section, &m_quad, (float*) m_car->GetPos(), (float*) &dir, m_forward, 0, 0);
		}

		if (m_vel.FUN_inline_LengthSq() < 0.001f) {
			m_speed = 0.0f;
		}
		else {
			m_speed = m_vel.FUN_004a4c80();
		}
	}

	if (m_tick == 0x19) {
		m_tick = 0;
	}

	if (m_supervisor->m_count > 0 && m_section != 0) {
		float limit = *(float*) &m_section->m_unk0xa4;
		if (m_car->GetPos()->m_y < limit) {
			m_lastSection = m_section;
			m_lastQuad = m_quad;
			m_supervisor->FUN_004b6930(&m_section, &m_quad, (float*) m_car->GetPos());
			float limit2 = *(float*) &m_section->m_unk0xa4;
			if (m_car->GetPos()->m_y < limit2 - 100.0f) {
				VTable0x60();
			}
		}
	}

	if (m_tick == 1) {
		FUN_004b6fa0();
	}

	if (m_tick == 9) {
		if (g_unk0x554450 == 4) {
			FUN_00454990(m_unk0x2bc);
		}

		m_unk0x2bc = 0.0f;
	}

	if (m_tick == 0x11 && m_unk0x26c == 0) {
		FUN_00454070();
	}

	switch (m_state) {
	case 7:
		FUN_0045a4e0();
		break;
	case 2:
	case 5:
	case 6:
		m_unk0x2a8 -= p_time;
		if (m_unk0x2a8 < 0.0f) {
			m_state = 1;
			m_unk0x26c = 0;
		}
		break;
	}

	if (m_state != 0 && m_state != 7 && m_supervisor->m_count > 0 && m_section != 0) {
		if (m_lastSection == m_section && m_lastQuad == m_quad) {
			m_unk0x2c0 += p_time;
		}
		else {
			m_unk0x2c0 = 0.0f;
		}
	}
	if (m_state == 0) {
		m_unk0x2a8 -= p_time;
		if (m_unk0x2a8 < 0.0f) {
			m_state = 1;
			m_unk0x26c = 0;
		}
	}
	else if (m_unk0x2c0 > g_unk2p5) {
		m_input.m_steer = 0x7f;
		m_input.SetBit0(0);
		m_input.SetBit2(1);
		VTable0x60();
		m_unk0x26c = 1;
		m_unk0x2c0 = 0.0f;
	}
	else {
		FUN_00453a60(p_time);
	}

	if (m_unk0x2d8 > 0.0f) {
		m_unk0x2d8 -= p_time;
	}
	else {
		m_input.SetBit3(0);
	}
	return 1;
}

// Dot and horizontal length as the original evaluates them (z first).
inline float FUN_inline_AIDot(const sVec3& p_a, const sVec3& p_b)
{
	return p_a.m_z * p_b.m_z + p_a.m_x * p_b.m_x + p_a.m_y * p_b.m_y;
}

inline float FUN_inline_AILenXZ(const sVec3& p_v)
{
	return p_v.m_z * p_v.m_z + p_v.m_x * p_v.m_x;
}

inline void FUN_inline_AIPerp(sVec3& p_out, sVec3 p_dir, float p_k)
{
	p_out.m_y = 0.0f;
	p_out.m_z = p_k - p_dir.m_x;
	p_out.m_x = p_dir.m_z - p_k;
}

// Decide the steering from the car's heading, the direction to follow and the lateral position in
// the current quad, and update the button bits. Writes m_input.
// FUNCTION: LEGORACERS2 0x453a60
void cAIController::FUN_00453a60(float p_time)
{
	sAIQuadRec* quad = 0;
	if (m_supervisor->m_count > 0 && m_section != 0) {
		quad = &m_section->m_quads[m_quad];
	}

	sVec3 target;
	if (m_state == 1) {
		sMatrix33* matrix = m_car->GetMatrix();
		sVec3 forward = FUN_inline_Vec3(matrix->m_m[0][2], matrix->m_m[1][2], matrix->m_m[2][2]);
		if (m_supervisor->m_count > 0 && m_section != 0) {
			m_supervisor->FUN_004b67f0(&m_section, &m_quad, (float*) m_car->GetPos(), m_forward, (float*) &target, 0, forward);
		}
		else {
			target = m_dir;
		}
	}
	else {
		target = m_dir;
	}

	sMatrix33* matrix = m_car->GetMatrix();
	sVec3 fwd;
	fwd.FUN_inline_Set(matrix->m_m[0][2], matrix->m_m[1][2], matrix->m_m[2][2]);
	fwd.m_y = 0.0f;
	target.m_y = 0.0f;
	if (FUN_inline_AILenXZ(target) < 0.001f) {
		target = FUN_inline_Vec3(0.0f, 0.0f, 1.0f);
	}

	if (FUN_inline_AILenXZ(fwd) < 0.001f) {
		fwd = FUN_inline_Vec3(0.0f, 0.0f, 1.0f);
	}

	fwd.FUN_004a4c80();
	target.FUN_004a4c80();
	float dot = FUN_inline_AIDot(target, fwd);
	if (dot > 1.0f) {
		dot = 1.0f;
	}
	else if (dot < -1.0f) {
		dot = -1.0f;
	}

	float steer = (float) sqrt(1.0f - dot);
	matrix = m_car->GetMatrix();
	fwd.FUN_inline_Set(matrix->m_m[0][0], matrix->m_m[1][0], matrix->m_m[2][0]);
	fwd.m_y = 0.0f;
	if (FUN_inline_AILenXZ(fwd) < 0.001f) {
		fwd = FUN_inline_Vec3(1.0f, 0.0f, 0.0f);
	}

	fwd.FUN_004a4c80();
	float side = FUN_inline_AIDot(target, fwd);
	if (side < 0.0f) {
		steer = -steer;
	}

	if (m_state == 1 && quad != 0) {
		fwd = quad->m_pos;
		fwd -= *m_car->GetPos();
		fwd.m_y = 0.0f;
		sVec3 qdir = quad->m_dir;
		if (m_forward == 0) {
			qdir.m_x = -qdir.m_x;
			qdir.m_z = -qdir.m_z;
		}

		sVec3 perp;
		FUN_inline_AIPerp(perp, qdir, g_unk0x52f2f0);
		perp.FUN_004a4c80();
		float lat = FUN_inline_AIDot(perp, fwd);
		float w0 = quad->m_width0;
		float w1 = quad->m_width1;
		float ratio;
		if (lat >= 0.0f) {
			if (m_forward != 0) {
				ratio = lat / w0;
			}
			else {
				ratio = lat / w1;
			}

			steer = steer + (ratio - g_unk0x0500 * ratio);
		}
		else {
			lat = -lat;
			if (m_forward != 0) {
				ratio = lat / w1;
			}
			else {
				ratio = lat / w0;
			}

			steer = steer - (ratio - g_unk0x0500 * ratio);
		}

		if (lat < g_unk0x9000 && ratio > g_unk0x0600 && m_speed > g_unk15) {
			m_input.m_flags |= 2;
			steer = (m_unk0x244 + 1.0f) * steer;
			m_unk0x2a8 = p_time + m_unk0x2a8;
		}
		else if (ratio > 1.0f) {
			m_input.m_flags &= 0xfe;
			steer = (m_unk0x244 + 1.0f) * steer;
			m_unk0x2a8 = p_time + m_unk0x2a8;
		}
		else {
			m_input.SetBit1(0);
			m_input.SetBit0(1);
			m_input.SetBit2(0);
			m_unk0x2a8 = 0.0f;
		}

		unsigned short extra = *(unsigned short*) &quad->m_unk0x20;
		if (extra > 0) {
			float f = 1.0f - (float) extra * 0.00125f;
			float lo = (g_unk42 - g_unk15) * f + g_unk15;
			float hi = (g_unk42 - g_unk30) * f + g_unk30;
			if (m_speed > hi) {
				m_input.m_flags |= 2;
			}
			else if (m_speed > lo) {
				m_input.m_flags &= 0xfe;
			}
		}

		if (m_speed > m_unk0x254) {
			m_input.m_flags &= 0xfe;
		}

		if (m_unk0x2a8 > g_unk1p5) {
			m_lastSection = m_section;
			m_lastQuad = m_quad;
			m_supervisor->FUN_004b6930(&m_section, &m_quad, (float*) m_car->GetPos());
			m_state = 7;
		}
	}

	float out = steer;
	if (out < -1.0f) {
		out = -1.0f;
	}
	else if (out > 1.0f) {
		out = 1.0f;
	}

	m_input.m_steer = (signed char) (out * 127.0f);
}

// Choose which nearby object to avoid: sort the list by m_dot, then look for an object of each
// class in g_unk0x531f18 that is close enough and for which an avoidance manoeuvre can be started.
// FUNCTION: LEGORACERS2 0x454070
void cAIController::FUN_00454070()
{
	if ((unsigned char) (m_car->m_flags >> 13) == 3 && m_nearCount != 0) {
		if (m_nearCount > 1) {
			int swapped;
			do {
				swapped = 0;
				if (m_nearCount - 1 <= 0) {
					break;
				}

				sAINear* e = &m_near[0];
				for (int i = 0; i < m_nearCount - 1; i++, e++) {
					if (e[0].m_dot < e[1].m_dot) {
						swapped = 1;
						sAINear tmp = e[1];
						e[1] = e[0];
						e[0] = tmp;
					}
				}
			} while (swapped);
		}

		cUnk0x54* oldTarget = m_target;
		const int* wanted = g_unk0x531f18;
		do {
			int found = 0;
			int i = 0;
			if (m_nearCount > 0) {
				do {
					cUnk0x54* body = m_near[i].m_body;
					m_target = body;
					char cls = (char) (body->m_owner->m_flags >> 13);
					if (cls == *wanted) {
						if (cls == 0) {
							if (m_near[i].m_dist < m_radiusSq * 0.5f) {
								found = FUN_004541f0();
							}
						}
						else if (cls == 5) {
							if (m_near[i].m_dist < m_radiusSq * 0.5f) {
								found = FUN_004544a0();
							}
						}
						else {
							found = 0;
						}
					}

					if (found != 0) {
						i = m_nearCount;
					}
					else {
						i++;
					}
				} while (i < m_nearCount);

				if (found != 0) {
					return;
				}
			}

			wanted++;
		} while (wanted < &g_unk0x531f18[2]);

		m_target = oldTarget;
	}
}

// Start an avoidance manoeuvre around the car m_target (class 0). Returns 1 if one was started.
// FUNCTION: LEGORACERS2 0x4541f0
int cAIController::FUN_004541f0()
{
	if (m_speed < g_unk5) {
		return 0;
	}

	sVec3 tp = *m_target->VTable0x14();
	float radius = m_target->m_owner->m_unk0x50;
	float d = FUN_004b7250(&tp, radius);
	if (d > 1.0f) {
		return 0;
	}

	float gap = 1.0f - d;
	tp = *m_target->VTable0x14();
	sVec3* carPos = m_car->GetPos();
	tp.m_x = tp.m_x - carPos->m_x;
	tp.m_y = tp.m_y - carPos->m_y;
	tp.m_z = tp.m_z - carPos->m_z;
	sMatrix33* matrix = m_car->GetMatrix();
	sVec3 fwd;
	fwd.m_x = matrix->m_m[0][2];
	fwd.m_y = matrix->m_m[1][2];
	fwd.m_z = matrix->m_m[2][2];
	sVec3 dir;
	if (m_state == 1 && m_supervisor->m_count > 0 && m_section != 0) {
		m_supervisor->FUN_004b67f0(&m_section, &m_quad, (float*) m_car->GetPos(), m_forward, (float*) &dir, 0, fwd);
	}
	else {
		dir = fwd;
	}

	sVec3 perp;
	sVec3 up;
	perp.m_z = g_unk0x52f2f0 - tp.m_x;
	up.m_x = 0.0f;
	up.m_y = 1.0f;
	up.m_z = 0.0f;
	perp.m_x = tp.m_z - g_unk0x52f2f0;
	perp.m_y = 0.0f;
	perp.FUN_004a4c80();
	float angle = c_pi * (1.0f / 180.0f);
	angle = angle * g_unk50;
	if ((perp.m_z * dir.m_z + perp.m_y * dir.m_y) + perp.m_x * dir.m_x < 0.0f) {
		angle = -angle;
	}

	float scale = gap * 0.5f;
	scale = scale + 0.5f;
	FUN_004a5d20(&dir, &up, scale * angle, 0);
	m_dir = dir;
	m_state = 2;
	m_unk0x2a8 = g_unk0x0210;
	m_input.m_flags |= 1;
	m_input.m_flags &= 0xfd;
	m_input.m_flags &= 0xfb;
	if (m_speed > g_unk30) {
		if (gap > 0.5f) {
			m_input.m_flags &= 0xfe;
		}

		if (gap > 0.8f) {
			m_input.m_flags |= 2;
		}
	}

	return 1;
}

// Same for a bonus object (class 5). Returns 1 if a manoeuvre was started.
// FUNCTION: LEGORACERS2 0x4544a0
int cAIController::FUN_004544a0()
{
	int result = 0;
	sMatrix33* matrix = m_car->GetMatrix();
	sVec3 fwd;
	fwd.m_x = matrix->m_m[0][2];
	fwd.m_y = matrix->m_m[1][2];
	fwd.m_z = matrix->m_m[2][2];
	sVec3 diff = *m_target->VTable0x14();
	sVec3* carPos = m_car->GetPos();
	diff.m_x = diff.m_x - carPos->m_x;
	diff.m_y = diff.m_y - carPos->m_y;
	diff.m_z = diff.m_z - carPos->m_z;
	sVec3 up;
	up.m_x = 0.0f;
	up.m_y = 1.0f;
	up.m_z = 0.0f;
	if (FUN_004b73d0(&fwd, &diff, &up) == 0) {
		sMatrix33* targetMatrix = m_target->VTable0x18();
		sVec3 tf;
		tf.m_x = targetMatrix->m_m[0][2];
		tf.m_y = targetMatrix->m_m[1][2];
		tf.m_z = targetMatrix->m_m[2][2];
		if (m_forward != 0) {
			tf.m_x = -tf.m_x;
			tf.m_y = -tf.m_y;
			tf.m_z = -tf.m_z;
		}

		sVec3 negDiff;
		negDiff.m_x = -diff.m_x;
		negDiff.m_y = -diff.m_y;
		negDiff.m_z = -diff.m_z;
		up.m_x = 0.0f;
		up.m_y = 1.0f;
		up.m_z = 0.0f;
		if (FUN_004b73d0(&tf, &negDiff, &up) == 0) {
			sVec3 tp = *m_target->VTable0x14();
			float radius = m_target->m_owner->m_unk0x50;
			float d = FUN_004b7250(&tp, radius);
			if (d <= 1.0f) {
				if (d < 0.8f) {
					return 0;
				}
			}
			else {
				d = 1.0f;
			}

			sVec3 perp;
			sVec3 axis;
			perp.m_z = g_unk0x52f2f0 - diff.m_x;
			axis.m_x = 0.0f;
			axis.m_y = 1.0f;
			axis.m_z = 0.0f;
			perp.m_x = diff.m_z - g_unk0x52f2f0;
			perp.m_y = 0.0f;
			perp.FUN_004a4c80();
			float angle = c_pi * (1.0f / 180.0f);
			if (perp.m_z * fwd.m_z + perp.m_y * fwd.m_y + perp.m_x * fwd.m_x < 0.0f) {
				angle = angle * 90.0f;
			}
			else {
				angle = angle * -90.0f;
			}

			FUN_004a5d20(&fwd, &axis, d * 0.5f * angle, 0);
			m_state = 2;
			m_dir = fwd;
			m_unk0x2a8 = g_unk0x0210;
			m_input.m_flags |= 1;
			m_input.m_flags &= 0xfd;
			m_input.m_flags &= 0xfb;
			if (d > 0.9f && m_speed > g_unk20) {
				m_input.m_flags &= 0xfe;
			}

			result = 1;
		}
	}

	return result;
}

// Put the car back on the track at the last saved position (m_savedPos2 when m_hasSaved2, else the
// position saved every two seconds, or the centre of the current quad in a race), facing along the
// track, and restart the controller in state 1.
// FUNCTION: LEGORACERS2 0x454790
void cAIController::VTable0x60()
{
	sVec3 pos = FUN_inline_Vec3(0.0f, 0.0f, 0.0f);
	sQuat rot;
	rot.m_x = 0.0f;
	rot.m_y = 0.0f;
	rot.m_z = 0.0f;
	rot.m_w = 1.0f;
	sVec3 dir = FUN_inline_Vec3(0.0f, 0.0f, 0.0f);
	sVec3 up = FUN_inline_Vec3(0.0f, 1.0f, 0.0f);
	sVec3 zero = FUN_inline_Vec3(0.0f, 0.0f, 0.0f);

	if (m_hasSaved2 != 0) {
		pos = m_savedPos2;
		rot = m_savedRot2;
	}
	else {
		if (g_unk0x554450 == 4 && m_supervisor->m_count > 0 && m_section != 0) {
			sAIQuadRec* quad = &m_section->m_quads[m_quad];
			pos = quad->m_pos;
			pos.m_y = pos.m_y + 2.0f;
			dir = quad->m_dir;
			if (m_forward == 0) {
				dir.m_x = -dir.m_x;
				dir.m_y = -dir.m_y;
				dir.m_z = -dir.m_z;
			}

			rot.FUN_004a5850(dir, zero, up, 0);
		}
		else {
			pos = m_savedPos;
			pos.m_y = pos.m_y + 2.0f;
			rot = m_savedRot;
		}
	}

	m_car->SetPos(&pos);
	m_car->SetRot(&rot);
	((cMobileBody*) m_car)->VTable0x4c();
	m_state = 1;
	m_unk0x26c = 0;
	m_input.m_flags &= 0xfe;
	m_input.m_flags &= 0xfd;
	m_input.m_flags &= 0xfb;
}

// Choose the direction of travel (m_forward) in a race: reverse it when the next checkpoint is
// behind the car and the car has been heading away from it for 1.5 s.
// FUNCTION: LEGORACERS2 0x454990
void cAIController::FUN_00454990(float p_time)
{
	if (m_supervisor->m_count <= 0) {
		return;
	}

	cAISection* section = m_section;
	if (section == 0) {
		return;
	}

	cCheckPointSupervisor* race = ((sAIRaceView*) g_unk0x554474)->m_checkPoints;
	if (race == 0) {
		return;
	}

	sRacerProgress* progress = race->FUN_inline_Find(m_car);
	if (progress == 0) {
		return;
	}

	if (progress->m_lap > progress->m_laps) {
		m_forward = 1;
		return;
	}

	int next = progress->m_nextCheckPoint;
	if (next == 0) {
		return;
	}

	int quad = m_quad;
	cAISection* sec = section;
	cCheckPoint* cp = race->m_checkPoints[next - 1];
	sVec3 pos = *((cUnk0x54*) ((char*) cp + 0x58))->VTable0x14();
	m_supervisor->FUN_004b6930(&sec, &quad, (float*) &pos);
	int r = m_supervisor->FUN_004b6a60(m_section, m_quad, sec, quad, m_forward, 0);
	int forward = m_forward;
	if (forward == 0) {
		if (r == 0) {
			m_unk0x2b8 = 0.0f;
		}
		else {
			m_unk0x2b8 = p_time + m_unk0x2b8;
		}
	}
	else if (r == 0) {
		m_unk0x2b8 = p_time + m_unk0x2b8;
	}
	else {
		m_unk0x2b8 = 0.0f;
	}

	if (m_unk0x2b8 > g_unk1p5) {
		m_forward = (forward == 0);
		m_unk0x2b8 = 0.0f;
	}
}

// Use a weapon: sends "PLAYER DEMANDS WEAPON" and "PLAYER FIRES WEAPON" for the car's owner, unless
// the car has already finished the race.
// FUNCTION: LEGORACERS2 0x454b00
void cAIController::FUN_00454b00()
{
	if (g_unk0x554450 == 4) {
		cCheckPointSupervisor* race = ((sAIRaceView*) g_unk0x554474)->m_checkPoints;
		if (race != 0) {
			sRacerProgress* progress = race->FUN_inline_Find(m_car);
			if (progress != 0 && progress->m_lap > progress->m_laps) {
				return;
			}
		}
	}

	sAIEventData data;
	data.m_a = ((sAICarView*) m_car)->m_unk0x39c;
	data.m_b = 9;
	((cObject*) g_unk0x5544a4)->VTable0x3c(&g_playerDemandsWeapon, &data);
	((cObject*) g_unk0x5544a4)->VTable0x3c(&g_playerFiresWeapon, (void*) ((sAICarView*) m_car)->m_unk0x39c);
	m_unk0x2e0 = 0.0f;
	m_unk0x2e4 = m_unk0x2e4 - 0.05f;
	if (m_unk0x2e4 < 1.0f) {
		m_unk0x2e4 = 1.0f;
	}
}
