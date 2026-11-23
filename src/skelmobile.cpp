// The unit's own copies of the gamestatics.h statics below carry the original's names (and so its layout order):
// keep the header's copies out so they are not emitted twice.
#define GAMESTATICS_H

#include "speedconv.h"
#include "skelmobile.h"

#include "maths.h"

#include <math.h>

extern float g_unk0x579118;
extern float g_unk0x5790cc;
#include "gmglobals.h" // g_unk0x55dfd4
#include "screenprinter.h"
#include "bonusai.h"
#include "aisupervisor.h"
#include "collisiongrid.h"
#include "hullmodel.h"

// What GetSurfaceProps returns (copied into the owner at 0xe4 as five dwords).
struct sSkelRecord {
	int m_unk0x00[4];
	short m_type; // 0x10
	short m_unk0x12;
};

class cSkelUnk54 {
public:
	sSkelRecord* GetSurfaceProps() { return (sSkelRecord*) ((cUnk0x54*) this)->GetSurfaceProps(); }
};

// The object the global at 0x53e3c0+0x48 points to (a cObject with a body at +0x58).
class cSkelPlayerBody {
public:
	virtual void VTable0x00();
	virtual void VTable0x04();
	virtual void VTable0x08();
	virtual void VTable0x0c(void* p_a, Vector* p_b, float p_c);
};

// The object the global at 0x53e3c0+0x48 points to (a cObject with a body at +0x58).
class cSkelPlayer : public cObject {
public:
	// 0x4c4200 (cTerrain2::GetSupportPoint, terrain2.h)
	void GetSupportPoint(Vector* p_a, Vector* p_b, Vector* p_c) { ((cTerrain2*) this)->GetSupportPoint(p_a, p_b, p_c); }

	cSkelPlayerBody m_body; // 0x58
};

extern char g_unk0x553888[];


// Compilation unit 0x452360 - 0x453320. It starts with the maths.h 2 pi initialiser
// (0x452360 / 0x452370).

// GLOBAL: LEGORACERS2 0x56f718
String24 g_unk0x56f718 = String24("noname");

// GLOBAL: LEGORACERS2 0x543558
static const float k_unk0x543558 = 0.5f;

static const float k_unk0x52f2d0 = 1.0f;

// GLOBAL: LEGORACERS2 0x531e1c
static const float k_unk0x531e1c = 0.25f;

// GLOBAL: LEGORACERS2 0x531e20
static const float k_unk0x531e20 = 0.8f;

// GLOBAL: LEGORACERS2 0x531e24
static const float k_unk0x531e24 = 0.25f;

static const float k_unk0x52f440 = 3.0f;

// GLOBAL: LEGORACERS2 0x56f704
float g_unk0x56f704 = 1.0f / k_unk0x543558;

// GLOBAL: LEGORACERS2 0x56f70c
float g_unk0x56f70c = 1.0f / k_unk0x531e1c;

// GLOBAL: LEGORACERS2 0x56f708
float g_unk0x56f708 = k_unk0x531e20 * 3.0f - k_unk0x531e20;

// GLOBAL: LEGORACERS2 0x56f700
float g_unk0x56f700 = 1.0f / k_unk0x531e24;

static const float k_unk0x52f2f0 = 0.0f;

// Converts with the FPU's current rounding mode (hand-written fistp, which is why the caller has
// an ebp frame).
static inline int FloatToInt(float p_f)
{
	int i;
	__asm fld p_f
	__asm fistp i
	return i;
}

static inline Vector Add(Vector p_a, const Vector& p_b)
{
	p_a.m_x = p_a.m_x + p_b.m_x;
	p_a.m_y = p_a.m_y + p_b.m_y;
	p_a.m_z = p_a.m_z + p_b.m_z;
	return p_a;
}

// Adds through the vector's address (the store through the pointer makes the caller reload its members).
static inline void AddTo(Vector* p_v, const Vector& p_o)
{
	*p_v = Add(*p_v, p_o);
}

static inline void Scale(Vector* p_dest, float p_s, const Vector& p_v)
{
	p_dest->m_x = p_s * p_v.m_x;
	p_dest->m_y = p_s * p_v.m_y;
	p_dest->m_z = p_s * p_v.m_z;
}

// FUNCTION: LEGORACERS2 0x452460
cWalkerSkeleton::cWalkerSkeleton(sSkeletonDesc* p_desc)
	: cSkeleton(p_desc), m_unk0x2e8(1), m_unk0x2a4(0)
{
	m_footsteps.m_on = 0;
	m_footsteps.m_next = 0;
	m_footsteps.m_wrapped = 0;
	m_footsteps.m_numVoices = 0;
}

// FUNCTION: LEGORACERS2 0x4524b0
int cWalkerSkeleton::VTable0x50()
{
	return sizeof(cWalkerSkeleton);
}

// FUNCTION: LEGORACERS2 0x4524c0
void cWalkerSkeleton::InitialiseWalkingValues(cLegoRacer* p_owner, int p_a)
{
	// Statement order measured (b138): the int zero store first gives the original's zero register,
	// and 0x2d0 is a copy of 0x2c4 (the original builds four temporaries for five vectors).
	m_unk0x2a8 = 0;
	m_unk0x2ac = FUN_inline_Vec3(0.0f, 1.0f, 0.0f);
	m_unk0x2c4 = FUN_inline_Vec3(0.0f, 1.0f, 0.0f);
	m_unk0x2f8 = 0;
	m_unk0x2f0 = 0.0f;
	m_unk0x2b8 = FUN_inline_Vec3(0.0f, 0.0f, 0.0f);
	m_unk0x2f4 = 1.0f;
	m_unk0x2d0 = m_unk0x2c4;
	m_unk0x2a4 = p_owner;
	m_unk0x2ec = p_a;
	m_unk0x2dc = FUN_inline_Vec3(0.0f, 0.0f, 0.0f);
	m_unk0x2fc = 0;
}

// Per-frame update. Rotates the owner's requested movement (at 0x1f8) into the body's frame, turns it
// into a force that cancels the part of the velocity change along the axis at 0x2ac and applies it
// to the skeleton (not while 0x2f8, a timer, runs or when the "on ground" bit 4 is clear), then
// turns the axis at 0x2b8 towards the one at 0x2c4 and the body's rotation to match.
// FUNCTION: LEGORACERS2 0x4525b0
void cWalkerSkeleton::MoveWalkerSkeleton(float p_time, int p_a)
{
	Vector v = m_unk0x1f8;
	Matrix mat;
	mat.FUN_004a4d30(GetRot());
	v.FUN_004a4e00(mat);
	m_unk0x2a8 &= 0xfffffff7;
	if (v.FUN_inline_LengthSq() < 0.001f) {
		m_unk0x2a8 |= 8;
	}

	v *= p_time;
	v *= m_unk0x2f4;
	Vector d = v;
	d -= m_unk0xc0;
	float dot = d.FUN_inline_Dot(m_unk0x2ac);
	Vector e = d;
	if (dot != 0.0f && (float) sqrt(e.FUN_00431ef0(e)) != 0.0f) {
		e.FUN_004a4c80();
		e *= dot;
		d -= e;
	}

	Vector w = d;
	w *= 1.0f / g_unk0x5790d4;
	w *= m_unk0x120 * 0.4f;
	if (p_a == 0) {
		m_unk0x2f8 = 0;
	}

	if (m_unk0x2f8 > 0.0f || !(m_unk0x2a8 & 4)) {
		w = FUN_inline_Vec3(0.0f, 0.0f, 0.0f);
	}

	SetExternalForce(&w);
	m_unk0x2a8 |= 0x10;
	{
	Vector a = m_unk0x2b8;
	Vector b = m_unk0x2c4;
	Vector c;
	c.FUN_inline_Cross(b, a);
	float len = (float) sqrt(c.FUN_00431ef0(c));
	if (len != 0.0f) {
		c *= -1.0f / len;
		Vector n;
		n.FUN_inline_Cross(b, c);
		float nlen = (float) sqrt((n.m_y * n.m_y + n.m_z * n.m_z) + n.m_x * n.m_x);
		if (nlen != 0.0f) {
			n *= 1.0f / nlen;
			m_unk0x2b8 = n;
		}
	}
	}

	if (m_unk0x2e8 != 0) {
		Vector zero;
		zero.m_x = 0.0f;
		zero.m_y = 0.0f;
		zero.m_z = 0.0f;
		Quaternion q;
		q.CreateLineOfSightOri(m_unk0x2b8, zero, m_unk0x2c4, 0);
		SetRot(&q);
	}

	m_unk0x2f8 = m_unk0x2f8 - g_unk0x5790d4;
	if (m_unk0x2f8 < 0.0f) {
		m_unk0x2f8 = 0;
	}
}

// FUNCTION: LEGORACERS2 0x452a40
void cWalkerSkeleton::SetForwardDirFromQuat(const Quaternion* p_rot)
{
	Matrix m;
	m.FUN_004a4d30(p_rot);
	float x = m.m_m[0][2];
	m_unk0x2b8.m_x = x;
	float y = m.m_m[1][2];
	m_unk0x2b8.m_y = y;
	float z = m.m_m[2][2];
	m_unk0x2b8.m_z = z;
}

// FUNCTION: LEGORACERS2 0x452a80
void cWalkerSkeleton::SteerWalkerSkeletonByAngle(float p_time)
{
	// the unit's own pi (maths.h) times the pooled 1 / 180 literal: orig fld [pi]; fmul [1/180]
	p_time = (((g_pi * 0.0055555557f) * p_time) * g_unk0x5790d4) * 0.5f;
	float c = (float) cos(p_time);
	Vector v = m_unk0x2c4;
	v *= (float) sin(p_time);
	Quaternion q;
	(Vector&) q = v;
	q.m_w = c;
	Matrix m;
	m.FUN_004a4d30(&q);
	m_unk0x2b8.FUN_004a4e00(m);
}

// A constant vector temporary with an inline constructor (file-local).
struct sSkelVec3 : public Vector {
	sSkelVec3(float p_x, float p_y, float p_z)
	{
		m_x = p_x;
		m_y = p_y;
		m_z = p_z;
	}
};

// FUNCTION: LEGORACERS2 0x452b30
int cWalkerSkeleton::VTable0x34(sContact* p_contact)
{
	sCollisionShape* side = p_contact->m_shapeA;
	// rt8: the original compares the SHAPE with this object's own (0x452b3d: cmp [contact+0x28], [this+0x54]); ours
	// compared the shape's owner, never equal, so `other` was this object itself whenever it was shape A
	if (side == (sCollisionShape*) cObject::m_unk0x54) {
		side = p_contact->m_shapeB;
	}
	cObject* other = side->m_owner;
	m_unk0x300 = (int) other;
	m_unk0x2a8 |= 1;
	m_unk0x2ac = sSkelVec3(0.0f, 1.0f, 0.0f);
	if (m_unk0x2a4) {
		int* record = (int*) &m_unk0x2a4->m_unk0xe4;
		g_unk0x55dfd4->PrintSpec(0, g_unk0x553888);
		if (other == gpRaceData->m_unk0x48) {
			Vector pos = *GetPos();
			Vector out;
			char scratch[12];
			((cSkelPlayer*) gpRaceData->m_unk0x48)->GetSupportPoint(&pos, (Vector*) scratch, &out);
			m_unk0x2ac = out;
			m_unk0x2a8 |= 2;
			if (m_unk0x2ec) {
				m_unk0x2c4 = m_unk0x2ac;
			}
			else {
				m_unk0x2c4 = sSkelVec3(0.0f, 1.0f, 0.0f);
			}
			// rt8: the original passes the body position (lea edx, [ebx+0x20]), not +0x2dc (set only further down)
			((cSkelPlayer*) gpRaceData->m_unk0x48)->m_body.VTable0x0c(record, &m_pos, 2.0f);
		}
		else if (other->m_unk0x54) {
			sSkelRecord* rec = ((cSkelUnk54*) other->m_unk0x54)->GetSurfaceProps();
			if (rec && rec->m_type == 100) {
				m_unk0x2c4 = p_contact->m_unk0x0c;
				m_unk0x2ac = p_contact->m_unk0x0c;
				m_unk0x2a8 |= 2;
				if (m_unk0x2a4) {
					*(sSkelRecord*) record = *rec;
				}
			}
		}
	}
	m_unk0x2dc = *GetPos();
	Vector up;
	up.m_x = 0.0f;
	up.m_y = 1.0f;
	up.m_z = 0.0f;
	if (m_unk0x2a4 && (m_unk0x2a4->m_unk0xd8 & 4)) {
		up = m_unk0x2ac;
	}
	float d = up.FUN_inline_Dot(m_unk0x2ac);
	if (d < 0.2f) {
		// rt8: the original starts the 0.5 s no-drive timer here (mov [ebx+0x2a0], 0x3f000000); 0 let a
		// minifig that lands on a steep contact keep driving (demo divergence at frame 30038)
		m_unk0x2f8 = 0.5f;
		if (d < 0.0f) {
			d = 0.0f;
		}
	}
	m_unk0x2f4 = d;
	return 0;
}

// FUNCTION: LEGORACERS2 0x452dd0
int cWalkerSkeleton::VTable0x24()
{
	m_unk0x108 = FUN_inline_Vec3(0.0f, 0.0f, 0.0f);
	m_unk0xcc = FUN_inline_Vec3(0.0f, 0.0f, 0.0f);
	m_unk0xb4 = FUN_inline_Vec3(0.0f, 0.0f, 0.0f);
	if (m_unk0x2a8 & 2) {
		m_unk0x18c |= 0x40000;
		return 0;
	}
	cLegoRacer* owner = m_unk0x2a4;
	if (owner == 0 || !(owner->m_unk0xd8 & 4)) {
		StandardPreparePhysics();
		return 0;
	}
	m_unk0xfc = FUN_inline_Vec3(0.0f, 0.0f, 0.0f);
	float mass = owner->m_unk0xf8.m_unk0x04;
	Scale(&m_unk0x108, g_unk0x579118, m_unk0xb4);
	Scale(&m_unk0xfc, g_unk0x579118, m_unk0xa8);
	float s = g_unk0x5790cc * m_unk0x120;
	Vector t = m_unk0x2c4;
	t *= s * mass;
	m_unk0xfc += t;
	m_unk0xfc.m_y = (1.0f - mass) * s + m_unk0xfc.m_y;
	return 0;
}

// FUNCTION: LEGORACERS2 0x452fc0
int cWalkerSkeleton::VTable0x20()
{
	if (m_unk0x18c & 0x40000) {
		m_unk0x18c &= ~0x40000;
		m_unk0xfc.FUN_inline_Set(0.0f, 0.0f, 0.0f);
	}
	if (m_unk0x18c & 0x20000) {
		AddTo(&m_unk0xfc, m_unk0x288);
		m_unk0x18c &= ~0x20000;
	}
	if ((m_unk0x2a8 & 8) && m_unk0xc0.FUN_inline_LengthSq() < 0.1f) {
		m_unk0xc0 = FUN_inline_Vec3(0.0f, 0.0f, 0.0f);
		Vector& momentum = m_unk0xa8;
		momentum = FUN_inline_Vec3(0.0f, 0.0f, 0.0f);
	}
	m_unk0x2a8 &= ~4;
	if (m_unk0x2fc != 0) {
		m_unk0x2fc--;
	}
	if (m_unk0x2a8 & 3) {
		m_unk0x2fc = 5;
		m_unk0x2a8 |= 4;
	}
	m_unk0x2a8 &= ~3;
	if (m_unk0x300 != 0) {
		m_unk0x2f0 = 0.0f;
		m_unk0x300 = 0;
		m_unk0x2d0 = m_unk0x2c4;
		return StandardUpdatePhysics();
	}
	m_unk0x2f0 = g_unk0x5790d4 + m_unk0x2f0;
	float t = m_unk0x2f0;
	if (t > 1.0f) {
		t = 1.0f;
	}
	m_unk0x2c4.LinearInterpolation(sSkelVec3(0.0f, 1.0f, 0.0f), m_unk0x2d0, t);
	m_unk0x300 = 0;
	return StandardUpdatePhysics();
}

// FUNCTION: LEGORACERS2 0x453210
void cWalkerSkeleton::ProcessFootsteps(int p_index)
{
	if (m_footsteps.m_on != 0) {
		cAnimPlayer* track = m_unk0x1e4->m_tracks[p_index];
		float time = track->m_pose.m_frame;
		float rate;
		if (track->m_entry) {
			rate = track->m_entry->m_unk0x138;
		}
		else {
			rate = 30.0f;
		}
		float t = (30.0f / rate) * time;
		if (m_footsteps.m_wrapped != 0 && t < m_footsteps.m_lastFrame) {
			m_footsteps.m_wrapped = 0;
		}
		sSkelStep* entry = &m_footsteps.m_steps[m_footsteps.m_next];
		FloatToInt(t);
		if (!(t < entry->m_unk0x00) && m_footsteps.m_wrapped == 0) {
			GetPos();
			m_footsteps.m_next++;
			if (m_footsteps.m_next >= m_footsteps.m_numSteps) {
				m_footsteps.m_next = 0;
				m_footsteps.m_wrapped = 1;
				m_footsteps.m_lastFrame = t;
			}
			if (m_unk0x2fc != 0) {
				int v = entry->m_unk0x08;
				if (v >= 0) {
					m_footsteps.m_voices[v]->VTable0x34();
				}
			}
		}
	}
}
