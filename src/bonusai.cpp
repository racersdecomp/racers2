#include "speedconv.h"
#include "gamestatics.h"
#include "bonusai.h"
#include "engineconsts.h"

#include "maths.h"
#include <math.h>
#include <stdlib.h>

// LIBRARY: LEGORACERS2 0x51a0d0
// __CIacos

#include "carai.h"
#include "aitrack.h"
#include "aicontroller.h"
#include "legocar.h"
#include "cutscene.h"

// m_supervisor is the cAISupervisor (aitrack.h): its path calls are made on it directly, as the original's argument
// order shows (the pushes come before the GetPos call; an inline forwarding wrapper evaluated GetPos first).

// Unit 0x454be0 - 0x455ae0. 0x454be0 / 0x454bf0 are the maths.h initialiser; 0x454c00 .. 0x454c80
// are the dynamic initialisers of the globals below.

// GLOBAL: LEGORACERS2 0x531fb8
static const float k_unk0x531fb8 = 0.7f;

// GLOBAL: LEGORACERS2 0x531fc0
static const float k_unk0x531fc0 = 0.6f;

// GLOBAL: LEGORACERS2 0x531fbc
static const float k_unk0x531fbc = 18.0f;

// VTABLE: LEGORACERS2 0x531fc4
class cRegisterBonusAIObject : public cObjectFactory {
public:
	cRegisterBonusAIObject(const char* p_name) : cObjectFactory(p_name) {}
	// FUNCTION: LEGORACERS2 0x454cb0
	virtual cObject* MakeGameObj(int p_unused, void* p_desc) { return new cBonusAIObject((sObjectDesc*) p_desc); }
};

// GLOBAL: LEGORACERS2 0x56f788
cRegisterBonusAIObject g_bonusAIObjectFactory = cRegisterBonusAIObject("cBonusAIObject");

// GLOBAL: LEGORACERS2 0x543578
cObjectFactory* g_unk0x543578 = &g_bonusAIObjectFactory;

// GLOBAL: LEGORACERS2 0x56f7c0
int cBonusAIObject::RefCount = 0;

// FUNCTION: LEGORACERS2 0x454ce0
cBonusAIObject::cBonusAIObject(sObjectDesc* p_desc) : cLegoAIObject(p_desc)
{
	m_unk0x2a8 = ++RefCount;
}

// PS2 cBonusAIObject::InitialiseObject: the same body as cCarAIObject's, folded into it by the linker.
// FUNCTION: LEGORACERS2 0x455d60 FOLDED
void cBonusAIObject::InitialiseObject()
{
	cObject::InitialiseObject();
	ResetObject();
}

// FUNCTION: LEGORACERS2 0x454d80
void cBonusAIObject::ResetObject()
{
	m_radiusSq = 1600.0f;
	if (m_supervisor->m_count > 0) {
		m_section = m_supervisor->m_sections[0];
		m_quad = 0;
	}
	float delay = k_unk0x531fbc * 0.5f;
	float randomised = delay;
	randomised *= gpRaceData->m_unk0x20;
	delay = m_unk0x254 = randomised + delay;
	m_dir = FUN_inline_Vec3(0.0f, 0.0f, 1.0f);
	m_unk0x260 = 0;
	m_tick = m_unk0x2a8;
	m_unk0x258 = 1.0f;
	m_unk0x264 = 0;
	m_unk0x268 = 0;
	m_unk0x2ac = 0;
	m_unk0x2b0 = 0;
	m_unk0x25c = 0;
	m_savedPos = *m_car->GetPos();
	m_savedRot = *m_car->GetRot();
	m_input.SetBit0(0);
	m_input.SetBit1(0);
	m_input.SetBit2(0);
	m_input.m_unk0x02 = 0;
	m_input.m_unk0x03 = 0;
}

// FUNCTION: LEGORACERS2 0x454eb0
int cBonusAIObject::UpdateObject(float p_time)
{
	if (m_supervisor->m_count > 0 && m_section != 0) {
		if (++m_tick == 4) {
			PerceiveEnvironment();
		}

		if (m_tick & 1) {
			Matrix* matrix = m_car->GetMatrix();
			Vector dir;
			float fx = matrix->m_m[0][2];
			dir.m_x = fx;
			float fy = matrix->m_m[1][2];
			dir.m_y = fy;
			float fz = matrix->m_m[2][2];
			dir.m_z = fz;
			m_supervisor->FindNextPoint(&m_section, &m_quad,
													   *m_car->GetPos(), dir, 1, 0, 0);
		}
		else {
			Vector velocity = m_car->GetVel();
			// The parens round the y product are a paren layer: they set the x87 term order (SUMWALK); the terms
			// keep PS2's x, y, z order.
			if (velocity.m_x * velocity.m_x + (velocity.m_y * velocity.m_y) + velocity.m_z * velocity.m_z <
				0.001f) {
				m_unk0x264 = 0;
			}
			else {
				m_unk0x264 = velocity.Normalise();
			}
			if (m_unk0x260 != 3) {
				ChaseStuff();
			}
		}

		if (m_tick == 5) {
			m_tick = 0;
		}

		switch (m_unk0x260) {
		case 3:
			Following(p_time);
			break;
		case 7:
			Recovering();
			break;
		}

		if (m_unk0x260 == 0) {
			m_unk0x258 -= p_time;
			if (m_unk0x258 < 0.0f) {
				m_supervisor->FindWhereIAm(&m_section, &m_quad,
														   *m_car->GetPos());
				m_unk0x260 = 1;
			}
		}
		else {
			DecideWhereToGo(p_time);
		}
	}

	if (m_unk0x2b0 > 0.0f) {
		m_unk0x2b0 -= p_time;
	}
	return 1;
}

// Steering. Works out the direction the car should head in (towards the path ahead, or the stored
// target direction), the angle between that and the car's heading (scaled to -1 .. 1 over 90
// degrees, signed by which side the target is on), corrects it by how far the car is to either side
// of the current node's line, sets the control bits and writes the steering axis (-127 .. 127).
// 90.0 is a literal: it pairs with the shared pool constant 0x531938 (g_pi is read through memory, so the product is not folded).

// FUNCTION: LEGORACERS2 0x455070
void cBonusAIObject::DecideWhereToGo(float p_time)
{
	sAIQuadRec* node = &m_section->m_quads[m_quad];
	Vector target;
	Matrix* m;
	Vector heading;
	if (m_unk0x260 == 1) {
		m = m_car->GetMatrix();
		m_supervisor->GetAverageCurve(&m_section, &m_quad, *m_car->GetPos(), 1, target, 0, FUN_inline_Vec3(m->m_m[0][2], m->m_m[1][2], m->m_m[2][2]));
	}
	else {
		target = m_dir;
	}

	m = m_car->GetMatrix();
	heading.m_x = m->FUN_inline_Get(2);
	heading.m_y = m->FUN_inline_Get(5);
	heading.m_z = m->FUN_inline_Get(8);
	heading.m_y = 0.0f;
	target.m_y = 0.0f;
	if (cAIObject::FUN_inline_LenXZ(target) < 0.001f) {
		target = FUN_inline_Vec3(0.0f, 0.0f, 1.0f);
	}
	if (cAIObject::FUN_inline_LenXZ(heading) < 0.001f) {
		heading = FUN_inline_Vec3(0.0f, 0.0f, 1.0f);
	}
	heading.Normalise();
	target.Normalise();
	float steer = cAIObject::FUN_inline_Dot(target, heading);
	if (steer > 1.0f) {
		steer = 1.0f;
	}
	else if (steer < -1.0f) {
		steer = -1.0f;
	}
	steer = (float) acos(steer);
	steer = steer / ((g_pi * 0.0055555557f) * 90.0f);

	m = m_car->GetMatrix();
	heading.m_x = m->FUN_inline_Get(0);
	heading.m_y = m->FUN_inline_Get(3);
	heading.m_z = m->FUN_inline_Get(6);
	heading.m_y = 0.0f;
	if (cAIObject::FUN_inline_LenXZ(heading) < 0.001f) {
		heading = FUN_inline_Vec3(1.0f, 0.0f, 0.0f);
	}
	heading.Normalise();
	if (cAIObject::FUN_inline_Dot(target, heading) < 0.0f) {
		steer = -steer;
	}

	if (m_unk0x260 == 1) {
		heading = node->m_pos;
		heading -= *m_car->GetPos();
		heading.m_y = 0.0f;
		Vector side;
		cAIObject::FUN_inline_Perp(side, node->m_dir);
		side.Normalise();
		float lateral = cAIObject::FUN_inline_Dot(side, heading);
		if (lateral >= 0.0f) {
			float t = lateral / node->m_width0;
			steer = (t - k_unk0x531fb8 * t) + steer;
		}
		else {
			lateral = -lateral; // negated before the divide (fchs precedes fdiv in the original)
			float t = lateral / node->m_width1;
			steer = steer - (t - k_unk0x531fb8 * t);
		}
		m_input.SetBit1(0);
		m_input.SetBit0(1);
		m_input.SetBit2(0);
		m_unk0x258 = 0;
		if (m_unk0x264 > m_unk0x254) {
			m_input.SetBit1(1);
		}
	}

	if (((cLegoCar*) m_car)->m_unk0x1d8 == 0) {
		m_unk0x268 = p_time + m_unk0x268;
		if (m_unk0x268 > k_unk0x531fc0) {
			steer = 0.0f;
			m_input.SetBit1(1);
		}
	}
	else {
		m_unk0x268 = 0;
	}

	float out = steer;
	if (out < -1.0f) {
		out = -1.0f;
	}
	else if (out > 1.0f) {
		out = 1.0f;
	}
	m_input.m_unk0x02 = (unsigned char) (int) (out * 127.0f);
}

// FUNCTION: LEGORACERS2 0x4554e0
void cBonusAIObject::Recovering()
{
	sAIQuadRec* node = &m_section->m_quads[m_quad];
	m_dir = node->m_pos;
	m_dir -= *m_car->GetPos();
	if (m_dir.GetLengthSquared() < 0.001f) {
		m_dir = FUN_inline_Vec3(0.0f, 0.0f, 1.0f);
	}
	float len = m_dir.Normalise();
	float limit = __min(node->m_width0, node->m_width1);
	if (len < limit) {
		m_unk0x260 = 1;
	}
	m_unk0x2ac = cMobilePhysics::DeltaTime + m_unk0x2ac;
	if (m_unk0x2ac > 5.0f) {
		PinkMe();
	}
	m_input.SetBit0(1);
	m_input.SetBit1(0);
	m_input.SetBit2(0);
}

// FUNCTION: LEGORACERS2 0x455610
void cBonusAIObject::Following(float p_time)
{
	Matrix* matrix = m_car->GetMatrix();
	Vector fwd;
	float fx = matrix->m_m[0][2];
	fwd.m_x = fx;
	float fy = matrix->m_m[1][2];
	fwd.m_y = fy;
	float fz = matrix->m_m[2][2];
	fwd.m_z = fz;
	m_dir = *m_target->GetPos();
	m_dir -= *m_car->GetPos();
	if (m_dir.GetLengthSquared() < 0.001f) {
		m_dir = FUN_inline_Vec3(0.0f, 0.0f, 1.0f);
	}
	float len = m_dir.Normalise();
	if (m_unk0x25c < len) {
		m_unk0x258 -= p_time;
	}
	m_unk0x25c = len;
	int quadrant;
	{
		Vector up;
		up.m_x = 0.0f;
		up.m_y = 1.0f;
		up.m_z = 0.0f;
		quadrant = FindQuadrant(fwd, m_dir, up);
	}
	if (m_unk0x258 < 0.0f || quadrant) {
		m_unk0x2ac = 0;
		m_unk0x2b0 = 10.0f;
		m_unk0x260 = 7;
	}
	m_input.SetBit0(1);
	m_input.SetBit1(0);
	m_input.SetBit2(0);
	if (len < 4.0f) {
		m_input.SetBit0(0);
	}
}

// The first point is copied into a local inside the helper (the original loads its three words before
// storing them; a by-value parameter interleaves the loads and stores).
static inline float FUN_inline_DistSq(const Vector* p_a, Vector* p_b)
{
	Vector a = *p_a;
	float dx = a.m_x - p_b->m_x;
	float dy = a.m_y - p_b->m_y;
	float dz = a.m_z - p_b->m_z;
	return dx * dx + dy * dy + dz * dz;
}

// FUNCTION: LEGORACERS2 0x4557a0
void cBonusAIObject::ChaseStuff()
{
	if (cEventList::m_bAnyScriptActive == 0 && m_unk0x2b0 <= 0.0f) {
		m_target = (cAtomPhysics*) gpRaceData->m_players[0]->GetCurrentMobile()->cObject::m_pPhysicsObject;
		Vector* target = m_target->GetPos();
		Vector toTarget;
		if (FUN_inline_DistSq(m_car->GetPos(), target) <= m_radiusSq) {
			Matrix* matrix = m_car->GetMatrix();
			Vector fwd;
			float fx = matrix->m_m[0][2];
			fwd.m_x = fx;
			float fy = matrix->m_m[1][2];
			fwd.m_y = fy;
			float fz = matrix->m_m[2][2];
			fwd.m_z = fz;
			toTarget = *m_target->GetPos();
			toTarget -= *m_car->GetPos();
			if (FindQuadrant(fwd, toTarget, Vector(0.0f, 1.0f, 0.0f)) == 0) {
				m_unk0x258 = 20.0f;
				m_unk0x260 = 3;
			}
		}
	}
}

// FUNCTION: LEGORACERS2 0x455900
void cBonusAIObject::PinkMe()
{
	Vector pos;
	pos.m_x = 0.0f;
	pos.m_y = 0.0f;
	pos.m_z = 0.0f;
	Quaternion rot;
	*(Vector*) &rot = pos;
	rot.m_w = 1.0f;
	sAIQuadRec* node = &m_section->m_quads[m_quad];
	m_savedPos = node->m_pos;
	m_savedPos.m_y += 2.0f;
	Vector dir = node->m_dir;
	m_savedRot.CreateLineOfSightOri(dir, Vector(0.0f, 0.0f, 0.0f), Vector(0.0f, 1.0f, 0.0f), 0);
	pos = m_savedPos;
	rot = m_savedRot;
	cLegoCar* car = (cLegoCar*) m_car;
	if ((char) (car->m_flags.FUN_inline_Bits() >> 13) != 3) {
		m_car->FUN_inline_MobileBody()->SetPos(&pos);
		m_car->FUN_inline_MobileBody()->SetRot(&rot);
		m_car->FUN_inline_MobileBody()->ZeroKineticEnergy();
	}
	else {
		car->m_unk0x1bc->SetPosition(&pos, 0);
		car->m_unk0x1bc->SetOrientation(&rot, 0);
		car->FUN_inline_MobileBody()->SetPos(&pos);
		car->FUN_inline_MobileBody()->SetRot(&rot);
		car->DamageChassis(cAtomPhysics::PhysicsDeltaTime * 4.0f);
	}

	m_unk0x260 = 1;
	m_unk0x26c = 0;
	m_input.SetBit0(0);
	m_input.SetBit1(0);
	m_input.SetBit2(0);
}

// SYNTHETIC: LEGORACERS2 0x454d40
// cBonusAIObject::`scalar deleting destructor'
