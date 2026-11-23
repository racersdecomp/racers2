// The unit's own copies of the gamestatics.h statics below carry the original's names (and so its layout order):
// keep the header's copies out so they are not emitted twice.
#define GAMESTATICS_H

// This unit's pi (maths.h's g_pi is made an alias of it: one copy in .rdata, rule D3).
// GLOBAL: LEGORACERS2 0x531fa8
static const float c_pi = 3.1415927f;
#define LR2_UNIT_PI c_pi

#include "speedconv.h"
#include "bonusai.h"
#include "engineconsts.h"

#include "maths.h"
#include <math.h>
#include "objectfactory.h"

// LIBRARY: LEGORACERS2 0x51a0d0
// __CIacos

// ci-ui merge: views of other units forward inline to the real classes.
#include "carai.h"
#include "aitrack.h"
// 0x455d60 / 0x455d10 are carai.cpp's cCarAIObject slots (the vtable at 0x531fd4 shares them).
inline void cBonusAIObject::InitialiseObject() { ((cCarAIObject*) this)->cCarAIObject::InitialiseObject(); }
inline void cBonusAIObject::VTable0x6c() { ((cCarAIObject*) this)->cCarAIObject::VTable0x6c(); }
#include "aicontroller.h"

// 0x4534b0 is cAIObject::VTable0x68 (the vtable at 0x531fd4 shares it).
inline void cBonusAIObject::VTable0x68() { ((cAIObject*) this)->cAIObject::VTable0x68(); }
inline void cBonusAIObject::PerceiveEnvironment() { ((sAIAgent*) this)->PerceiveEnvironment(); }
inline int cBonusAIObject::FindQuadrant(Vector* p_a, Vector* p_b, Vector* p_c) { return ((sAIAgent*) this)->FindQuadrant(p_a, p_b, p_c); }
// m_unk0x60 is the cAISupervisor (aitrack.h): its path calls are made on it directly, as the original's argument
// order shows (the pushes come before the GetPos call; an inline forwarding wrapper evaluated GetPos first).

// Unit 0x454be0 - 0x455ae0. 0x454be0 / 0x454bf0 are the maths.h initialiser; 0x454c00 .. 0x454c80
// are the dynamic initialisers of the globals below.

// GLOBAL: LEGORACERS2 0x56f7a8
static String24 g_unk0x56f7a8 = String24("noname");

// GLOBAL: LEGORACERS2 0x543574
static const float k_unk0x543574 = 0.5f;

// GLOBAL: LEGORACERS2 0x531fb4
static const float k_unk0x531fb4 = 0.25f;

// GLOBAL: LEGORACERS2 0x531fb8
static const float k_unk0x531fb8 = 0.7f;

// GLOBAL: LEGORACERS2 0x531fc0
static const float k_unk0x531fc0 = 0.6f;

// GLOBAL: LEGORACERS2 0x531fbc
static const float k_unk0x531fbc = 18.0f;

// GLOBAL: LEGORACERS2 0x56f780
static float g_unk0x56f780 = 1.0f / k_unk0x543574;

// GLOBAL: LEGORACERS2 0x56f784
static float g_unk0x56f784 = 1.0f / k_unk0x531fb4;

// VTABLE: LEGORACERS2 0x531fc4
class cRegisterBonusAIObject : public cObjectFactory {
public:
	cRegisterBonusAIObject(const char* p_name) : cObjectFactory(p_name) {}
	virtual cObject* MakeGameObj(int p_unused, sObjectDesc* p_desc);
};

// GLOBAL: LEGORACERS2 0x56f788
cRegisterBonusAIObject g_bonusAIObjectFactory = cRegisterBonusAIObject("cBonusAIObject");

// GLOBAL: LEGORACERS2 0x543578
cObjectFactory* g_unk0x543578 = &g_bonusAIObjectFactory;

// GLOBAL: LEGORACERS2 0x56f7c0
int cBonusAIObject::s_count = 0;

// FUNCTION: LEGORACERS2 0x454cb0
cObject* cRegisterBonusAIObject::MakeGameObj(int p_unused, sObjectDesc* p_desc)
{
	return new cBonusAIObject(p_desc);
}

// FUNCTION: LEGORACERS2 0x454ce0
cBonusAIObject::cBonusAIObject(sObjectDesc* p_desc) : cObject(9, p_desc, 0)
{
	m_unk0x2a8 = ++s_count;
}

// FUNCTION: LEGORACERS2 0x454d80
void cBonusAIObject::VTable0x50()
{
	m_unk0x70 = 1600.0f;
	if (m_unk0x60->m_unk0x58 > 0) {
		m_unk0x68 = m_unk0x60->m_unk0x5c;
		m_unk0x6c = 0;
	}
	float f = k_unk0x531fbc * 0.5f;
	float t = f;
	t *= gpRaceData->m_unk0x20;
	f = m_unk0x254 = t + f;
	m_unk0x278 = FUN_inline_Vec3(0.0f, 0.0f, 1.0f);
	m_unk0x260 = 0;
	m_unk0x1f8 = m_unk0x2a8;
	m_unk0x258 = 1.0f;
	m_unk0x264 = 0;
	m_unk0x268 = 0;
	m_unk0x2ac = 0;
	m_unk0x2b0 = 0;
	m_unk0x25c = 0;
	m_unk0x1fc = *m_unk0x58->m_body.VTable0x14();
	m_unk0x208 = *m_unk0x58->m_body.VTable0x1c();
	m_unk0x5c.SetBit0(0);
	m_unk0x5c.SetBit1(0);
	m_unk0x5c.SetBit2(0);
	m_unk0x5c.m_unk0x02 = 0;
	m_unk0x5c.m_unk0x03 = 0;
}

// FUNCTION: LEGORACERS2 0x454eb0
int cBonusAIObject::VTable0x18(float p_time)
{
	if (m_unk0x60->m_unk0x58 > 0 && m_unk0x68 != 0) {
		if (++m_unk0x1f8 == 4) {
			PerceiveEnvironment();
		}

		if (m_unk0x1f8 & 1) {
			Matrix* m = m_unk0x58->m_body.VTable0x18();
			Vector dir;
			float fx = m->m_m[0][2];
			dir.m_x = fx;
			float fy = m->m_m[1][2];
			dir.m_y = fy;
			float fz = m->m_m[2][2];
			dir.m_z = fz;
			((cAISupervisor*) m_unk0x60)->FindNextPoint((cAISection**) &m_unk0x68, &m_unk0x6c,
													   (float*) m_unk0x58->m_body.VTable0x14(), (float*) &dir, 1, 0, 0);
		}
		else {
			Vector v = m_unk0x58->m_unk0x118;
			if (v.FUN_inline_LengthSq() < 0.001f) {
				m_unk0x264 = 0;
			}
			else {
				m_unk0x264 = v.FUN_004a4c80();
			}
			if (m_unk0x260 != 3) {
				ChaseStuff();
			}
		}

		if (m_unk0x1f8 == 5) {
			m_unk0x1f8 = 0;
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
				((cAISupervisor*) m_unk0x60)->FindWhereIAm((cAISection**) &m_unk0x68, &m_unk0x6c,
														   (float*) m_unk0x58->m_body.VTable0x14());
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
// 90.0 from the engine pool (0x531938): read through memory, so (pi * (1/180)) * 90 is not folded to pi / 2.
extern const float g_unk0x531938;

// Dot and horizontal length as the original evaluates them (z first).
inline float FUN_inline_BonusDot(const Vector& p_a, const Vector& p_b)
{
	return p_a.m_z * p_b.m_z + p_a.m_x * p_b.m_x + p_a.m_y * p_b.m_y;
}

inline float FUN_inline_BonusLenXZ(const Vector& p_v)
{
	return p_v.m_z * p_v.m_z + p_v.m_x * p_v.m_x;
}

inline void FUN_inline_BonusPerp(Vector& p_out, Vector p_dir, float p_k)
{
	p_out.m_y = 0.0f;
	p_out.m_z = p_k - p_dir.m_x;
	p_out.m_x = p_dir.m_z - p_k;
}

// FUNCTION: LEGORACERS2 0x455070
void cBonusAIObject::DecideWhereToGo(float p_time)
{
	sBonusAINode* node = &m_unk0x68->m_nodes[m_unk0x6c];
	Vector target;
	Matrix* m;
	Vector heading;
	if (m_unk0x260 == 1) {
		m = m_unk0x58->m_body.VTable0x18();
		((cAISupervisor*) m_unk0x60)->GetAverageCurve((cAISection**) &m_unk0x68, &m_unk0x6c, (float*) m_unk0x58->m_body.VTable0x14(), 1, (float*) &target, 0, FUN_inline_Vec3(m->m_m[0][2], m->m_m[1][2], m->m_m[2][2]));
	}
	else {
		target = m_unk0x278;
	}

	m = m_unk0x58->m_body.VTable0x18();
	heading.FUN_inline_Set(m->m_m[0][2], m->m_m[1][2], m->m_m[2][2]);
	heading.m_y = 0.0f;
	target.m_y = 0.0f;
	if (FUN_inline_BonusLenXZ(target) < 0.001f) {
		target = FUN_inline_Vec3(0.0f, 0.0f, 1.0f);
	}
	if (FUN_inline_BonusLenXZ(heading) < 0.001f) {
		heading = FUN_inline_Vec3(0.0f, 0.0f, 1.0f);
	}
	heading.FUN_004a4c80();
	target.FUN_004a4c80();
	float steer = FUN_inline_BonusDot(target, heading);
	if (steer > 1.0f) {
		steer = 1.0f;
	}
	else if (steer < -1.0f) {
		steer = -1.0f;
	}
	steer = (float) (acos(steer) / ((c_pi * 0.0055555557f) * g_unk0x531938));

	m = m_unk0x58->m_body.VTable0x18();
	heading.FUN_inline_Set(m->m_m[0][0], m->m_m[1][0], m->m_m[2][0]);
	heading.m_y = 0.0f;
	if (FUN_inline_BonusLenXZ(heading) < 0.001f) {
		heading = FUN_inline_Vec3(1.0f, 0.0f, 0.0f);
	}
	heading.FUN_004a4c80();
	if (FUN_inline_BonusDot(target, heading) < 0.0f) {
		steer = -steer;
	}

	if (m_unk0x260 == 1) {
		heading = node->m_pos;
		heading -= *m_unk0x58->m_body.VTable0x14();
		heading.m_y = 0.0f;
		Vector side;
		FUN_inline_BonusPerp(side, node->m_dir, g_unk0x52f2f0);
		side.FUN_004a4c80();
		float lateral = FUN_inline_BonusDot(side, heading);
		if (lateral >= 0.0f) {
			float t = lateral / node->m_unk0x18;
			steer = (t - k_unk0x531fb8 * t) + steer;
		}
		else {
			lateral = -lateral; // negated before the divide (fchs precedes fdiv in the original)
			float t = lateral / node->m_unk0x1c;
			steer = steer - (t - k_unk0x531fb8 * t);
		}
		m_unk0x5c.SetBit1(0);
		m_unk0x5c.SetBit0(1);
		m_unk0x5c.SetBit2(0);
		m_unk0x258 = 0;
		if (m_unk0x264 > m_unk0x254) {
			m_unk0x5c.SetBit1(1);
		}
	}

	if (m_unk0x58->m_unk0x1d8 == 0) {
		m_unk0x268 = p_time + m_unk0x268;
		if (m_unk0x268 > k_unk0x531fc0) {
			steer = 0.0f;
			m_unk0x5c.SetBit1(1);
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
	m_unk0x5c.m_unk0x02 = (unsigned char) (int) (out * 127.0f);
}

// FUNCTION: LEGORACERS2 0x4554e0
void cBonusAIObject::Recovering()
{
	sBonusAINode* node = &m_unk0x68->m_nodes[m_unk0x6c];
	m_unk0x278 = node->m_pos;
	m_unk0x278 -= *m_unk0x58->m_body.VTable0x14();
	if (m_unk0x278.FUN_inline_LengthSq() < 0.001f) {
		m_unk0x278 = FUN_inline_Vec3(0.0f, 0.0f, 1.0f);
	}
	float len = m_unk0x278.FUN_004a4c80();
	float limit = (node->m_unk0x18 < (double) node->m_unk0x1c) ? node->m_unk0x18 : node->m_unk0x1c;
	if (len < limit) {
		m_unk0x260 = 1;
	}
	m_unk0x2ac = g_unk0x5790d4 + m_unk0x2ac;
	if (m_unk0x2ac > 5.0f) {
		VTable0x60();
	}
	m_unk0x5c.SetBit0(1);
	m_unk0x5c.SetBit1(0);
	m_unk0x5c.SetBit2(0);
}

// FUNCTION: LEGORACERS2 0x455610
void cBonusAIObject::Following(float p_time)
{
	Matrix* m = m_unk0x58->m_body.VTable0x18();
	Vector fwd;
	float fx = m->m_m[0][2];
	fwd.m_x = fx;
	float fy = m->m_m[1][2];
	fwd.m_y = fy;
	float fz = m->m_m[2][2];
	fwd.m_z = fz;
	m_unk0x278 = *m_unk0x284->VTable0x14();
	m_unk0x278 -= *m_unk0x58->m_body.VTable0x14();
	if (m_unk0x278.FUN_inline_LengthSq() < 0.001f) {
		m_unk0x278 = FUN_inline_Vec3(0.0f, 0.0f, 1.0f);
	}
	float len = m_unk0x278.FUN_004a4c80();
	if (m_unk0x25c < len) {
		m_unk0x258 -= p_time;
	}
	m_unk0x25c = len;
	int r;
	{
		Vector up;
		up.m_x = 0.0f;
		up.m_y = 1.0f;
		up.m_z = 0.0f;
		r = FindQuadrant(&fwd, &m_unk0x278, &up);
	}
	if (m_unk0x258 < 0.0f || r) {
		m_unk0x2ac = 0;
		m_unk0x2b0 = 10.0f;
		m_unk0x260 = 7;
	}
	m_unk0x5c.SetBit0(1);
	m_unk0x5c.SetBit1(0);
	m_unk0x5c.SetBit2(0);
	if (len < 4.0f) {
		m_unk0x5c.SetBit0(0);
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
	if (g_unk0x572f94 == 0 && m_unk0x2b0 <= 0.0f) {
		m_unk0x284 = (cBonusAIBody*) ((sBonusAIPlayer*) gpRaceData->m_players[0])->m_unk0x1e8->m_unk0x54;
		Vector* target = m_unk0x284->VTable0x14();
		Vector d;
		if (FUN_inline_DistSq(m_unk0x58->m_body.VTable0x14(), target) <= m_unk0x70) {
			Matrix* m = m_unk0x58->m_body.VTable0x18();
			Vector fwd;
			float fx = m->m_m[0][2];
			fwd.m_x = fx;
			float fy = m->m_m[1][2];
			fwd.m_y = fy;
			float fz = m->m_m[2][2];
			fwd.m_z = fz;
			d = *m_unk0x284->VTable0x14();
			d -= *m_unk0x58->m_body.VTable0x14();
			if (FindQuadrant(&fwd, &d, &sVec3C(0.0f, 1.0f, 0.0f)) == 0) {
				m_unk0x258 = 20.0f;
				m_unk0x260 = 3;
			}
		}
	}
}

// FUNCTION: LEGORACERS2 0x455900
void cBonusAIObject::VTable0x60()
{
	Vector pos;
	pos.m_x = 0.0f;
	pos.m_y = 0.0f;
	pos.m_z = 0.0f;
	Quaternion rot;
	*(Vector*) &rot = pos;
	rot.m_w = 1.0f;
	sBonusAINode* node = &m_unk0x68->m_nodes[m_unk0x6c];
	m_unk0x1fc = node->m_pos;
	m_unk0x1fc.m_y += 2.0f;
	Vector dir = node->m_dir;
	m_unk0x208.CreateLineOfSightOri(dir, sVec3C(0.0f, 0.0f, 0.0f), sVec3C(0.0f, 1.0f, 0.0f), 0);
	pos = m_unk0x1fc;
	rot = m_unk0x208;
	cBonusAICar* car = m_unk0x58;
	if ((char) (car->m_flags >> 13) != 3) {
		m_unk0x58->m_body.VTable0x20(&pos);
		m_unk0x58->m_body.VTable0x24(&rot);
		m_unk0x58->m_body.VTable0x4c();
	}
	else {
		car->m_unk0x1bc->VTable0x5c(&pos, 0);
		car->m_unk0x1bc->VTable0x60((Vector*) &rot, 0);
		car->m_body.VTable0x20(&pos);
		car->m_body.VTable0x24(&rot);
		car->VTable0x54(g_unk0x5790d0 * 4.0f);
	}

	m_unk0x260 = 1;
	m_unk0x26c = 0;
	m_unk0x5c.SetBit0(0);
	m_unk0x5c.SetBit1(0);
	m_unk0x5c.SetBit2(0);
}

// SYNTHETIC: LEGORACERS2 0x454d40
// cBonusAIObject::`scalar deleting destructor'
