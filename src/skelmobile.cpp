#include "skelmobile.h"

#include "maths.h"

#include <math.h>

extern float g_unk0x579118;
extern float g_unk0x5790cc;
#include "gmglobals.h" // g_unk0x55dfd4
#include "screenprinter.h"
#include "skeleton.h"

// ci-ui merge: views of other units forward inline to the real classes.
inline sSkelRecord* cSkelUnk54::FUN_004a6440() { return (sSkelRecord*) ((cUnk0x54*) this)->FUN_004a6440(); }
inline void cSkelBase::FUN_004c24b0(const sVec3* p_vec) { ((cSkeleton*) this)->FUN_004c24b0(p_vec); }
extern char g_unk0x553888[];


// Compilation unit 0x452360 - 0x453320. It starts with the maths.h 2 pi initialiser
// (0x452360 / 0x452370).

// GLOBAL: LEGORACERS2 0x56f718
sName24 g_unk0x56f718 = sName24("noname");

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
float g_unk0x56f704 = k_unk0x52f2d0 / k_unk0x543558;

// GLOBAL: LEGORACERS2 0x56f70c
float g_unk0x56f70c = k_unk0x52f2d0 / k_unk0x531e1c;

// GLOBAL: LEGORACERS2 0x56f708
float g_unk0x56f708 = k_unk0x531e20 * k_unk0x52f440 - k_unk0x531e20;

// GLOBAL: LEGORACERS2 0x56f700
float g_unk0x56f700 = k_unk0x52f2d0 / k_unk0x531e24;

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

static inline sVec3 Add(sVec3 p_a, const sVec3& p_b)
{
	p_a.m_x = p_a.m_x + p_b.m_x;
	p_a.m_y = p_a.m_y + p_b.m_y;
	p_a.m_z = p_a.m_z + p_b.m_z;
	return p_a;
}

static inline void Scale(sVec3* p_dest, float p_s, const sVec3& p_v)
{
	p_dest->m_x = p_s * p_v.m_x;
	p_dest->m_y = p_s * p_v.m_y;
	p_dest->m_z = p_s * p_v.m_z;
}

// Shared pool constant (1 / 180); deliberately not annotated, other units use the same address.
static const float k_unk0x530c58 = 1.0f / 180.0f;

// FUNCTION: LEGORACERS2 0x452460
cSkelMobile::cSkelMobile(void* p_desc)
	: cSkelBase(p_desc), m_unk0x2e8(1), m_unk0x2a4(0), m_unk0x304(0), m_unk0x32c(0), m_unk0x334(0), m_unk0x308(0)
{
}

// FUNCTION: LEGORACERS2 0x4524b0
int cSkelMobile::VTable0x50()
{
	return sizeof(cSkelMobile);
}

// FUNCTION: LEGORACERS2 0x4524c0
void cSkelMobile::FUN_004524c0(cSkelOwner* p_owner, int p_a)
{
	m_unk0x2ac = FUN_inline_Vec3(0.0f, 1.0f, 0.0f);
	m_unk0x2c4 = FUN_inline_Vec3(0.0f, 1.0f, 0.0f);
	m_unk0x2a8 = 0;
	m_unk0x2f8 = 0;
	m_unk0x2f0 = 0.0f;
	m_unk0x2b8 = FUN_inline_Vec3(0.0f, 0.0f, 0.0f);
	m_unk0x2fc = 0;
	m_unk0x2f4 = 1.0f;
	m_unk0x2d0 = FUN_inline_Vec3(0.0f, 1.0f, 0.0f);
	m_unk0x2ec = p_a;
	m_unk0x2a4 = p_owner;
	m_unk0x2dc = FUN_inline_Vec3(0.0f, 0.0f, 0.0f);
}

// Per-frame update. Rotates the owner's requested movement (at 0x1f8) into the body's frame, turns it
// into a force that cancels the part of the velocity change along the axis at 0x2ac and applies it
// to the skeleton (not while 0x2f8, a timer, runs or when the "on ground" bit 4 is clear), then
// turns the axis at 0x2b8 towards the one at 0x2c4 and the body's rotation to match.
// FUNCTION: LEGORACERS2 0x4525b0
void cSkelMobile::FUN_004525b0(float p_time, int p_a)
{
	sVec3 v = *(sVec3*) ((char*) this + 0x1f8);
	sMatrix33 mat;
	mat.FUN_004a4d30(Body0x1c());
	v.FUN_004a4e00(mat);
	m_unk0x2a8 &= 0xfffffff7;
	if (v.m_y * v.m_y + v.m_z * v.m_z + v.m_x * v.m_x < 0.001f) {
		m_unk0x2a8 |= 8;
	}

	float scale = m_unk0x2f4;
	sVec3 d;
	d.m_x = v.m_x * p_time * scale - m_unk0x118.m_x;
	d.m_y = v.m_y * p_time * scale - m_unk0x118.m_y;
	d.m_z = v.m_z * p_time * scale - m_unk0x118.m_z;
	float dot = d.m_z * m_unk0x2ac.m_z + d.m_y * m_unk0x2ac.m_y + d.m_x * m_unk0x2ac.m_x;
	sVec3 e = d;
	if (dot != 0.0f && sqrt(e.FUN_00431ef0(e)) != 0.0f) {
		e.FUN_004a4c80();
		e.m_x = e.m_x * dot;
		e.m_y = e.m_y * dot;
		e.m_z = e.m_z * dot;
		d.m_x = d.m_x - e.m_x;
		d.m_y = d.m_y - e.m_y;
		d.m_z = d.m_z - e.m_z;
	}

	float inv = 1.0f / g_unk0x5790d4;
	sVec3 w;
	w.m_x = inv * d.m_x;
	w.m_y = inv * d.m_y;
	w.m_z = inv * d.m_z;
	float f = m_unk0x178 * 0.4f;
	w.m_x = f * w.m_x;
	w.m_y = w.m_y * f;
	w.m_z = w.m_z * f;
	if (p_a == 0) {
		m_unk0x2f8 = 0;
	}

	if (m_unk0x2f8 > 0.0f || !(m_unk0x2a8 & 4)) {
		w = FUN_inline_Vec3(0.0f, 0.0f, 0.0f);
	}

	FUN_004c24b0(&w);
	m_unk0x2a8 |= 0x10;
	sVec3 a = m_unk0x2b8;
	sVec3 b = m_unk0x2c4;
	sVec3 c;
	c.m_z = a.m_y * b.m_x - b.m_y * a.m_x;
	c.m_x = a.m_z * b.m_y - a.m_y * b.m_z;
	c.m_y = b.m_z * a.m_x - a.m_z * b.m_x;
	float len = sqrt(c.FUN_00431ef0(c));
	if (len != 0.0f) {
		float negInv = -1.0f / len;
		c.m_x = negInv * c.m_x;
		c.m_y = c.m_y * negInv;
		c.m_z = c.m_z * negInv;
		sVec3 n;
		n.m_z = c.m_y * b.m_x - b.m_y * c.m_x;
		n.m_x = c.m_z * b.m_y - c.m_y * b.m_z;
		n.m_y = b.m_z * c.m_x - c.m_z * b.m_x;
		float nlen = sqrt(n.m_y * n.m_y + n.m_z * n.m_z + n.m_x * n.m_x);
		if (nlen != 0.0f) {
			float nInv = 1.0f / nlen;
			m_unk0x2b8.m_x = n.m_x * nInv;
			m_unk0x2b8.m_y = n.m_y * nInv;
			m_unk0x2b8.m_z = n.m_z * nInv;
		}
	}

	if (m_unk0x2e8 != 0) {
		sVec3 zero;
		zero.m_x = 0.0f;
		zero.m_y = 0.0f;
		zero.m_z = 0.0f;
		sQuat q;
		q.FUN_004a5850(m_unk0x2b8, zero, m_unk0x2c4, 0);
		Body0x24(&q);
	}

	m_unk0x2f8 = m_unk0x2f8 - g_unk0x5790d4;
	if (m_unk0x2f8 < 0.0f) {
		m_unk0x2f8 = 0;
	}
}

// FUNCTION: LEGORACERS2 0x452a40
void cSkelMobile::FUN_00452a40(const sQuat* p_rot)
{
	sMatrix33 m;
	m.FUN_004a4d30(p_rot);
	float x = m.m_m[0][2];
	m_unk0x2b8.m_x = x;
	float y = m.m_m[1][2];
	m_unk0x2b8.m_y = y;
	float z = m.m_m[2][2];
	m_unk0x2b8.m_z = z;
}

// FUNCTION: LEGORACERS2 0x452a80
void cSkelMobile::FUN_00452a80(float p_time)
{
	p_time = (((k_unk0x530c58 * 3.1415927f) * p_time) * g_unk0x5790d4) * 0.5f;
	sVec3 v = m_unk0x2c4;
	sQuat q;
	q.m_w = cos(p_time);
	v *= sin(p_time);
	q.m_x = v.m_x;
	q.m_y = v.m_y;
	q.m_z = v.m_z;
	sMatrix33 m;
	m.FUN_004a4d30(&q);
	m_unk0x2b8.FUN_004a4e00(m);
}

// FUNCTION: LEGORACERS2 0x452b30
int cSkelMobile::Body0x34(sSkelContact* p_contact)
{
	sSkelContactBody* side = p_contact->m_a;
	if (side->m_owner == (cObject*) m_unk0x54) {
		side = p_contact->m_b;
	}
	cObject* other = side->m_owner;
	m_unk0x300 = (int) other;
	m_unk0x2a8 |= 1;
	m_unk0x2ac = FUN_inline_Vec3(0.0f, 1.0f, 0.0f);
	if (m_unk0x2a4) {
		int* record = m_unk0x2a4->m_record;
		g_unk0x55dfd4->FUN_0045f950(0, g_unk0x553888);
		if (other == g_unk0x53e3c0->m_unk0x48) {
			sVec3 pos = *Body0x14();
			sVec3 out;
			char scratch[12];
			((cSkelPlayer*) g_unk0x53e3c0->m_unk0x48)->FUN_004c4200(&pos, (sVec3*) scratch, &out);
			m_unk0x2ac = out;
			m_unk0x2a8 |= 2;
			if (m_unk0x2ec) {
				m_unk0x2c4 = m_unk0x2ac;
			}
			else {
				m_unk0x2c4 = FUN_inline_Vec3(0.0f, 1.0f, 0.0f);
			}
			((cSkelPlayer*) g_unk0x53e3c0->m_unk0x48)->m_body.VTable0x0c(record, (sVec3*) &m_unk0x2dc, 2.0f);
		}
		else if (other->m_unk0x54) {
			sSkelRecord* rec = ((cSkelUnk54*) other->m_unk0x54)->FUN_004a6440();
			if (rec && rec->m_type == 100) {
				m_unk0x2c4 = p_contact->m_pos;
				m_unk0x2ac = p_contact->m_pos;
				m_unk0x2a8 |= 2;
				if (m_unk0x2a4) {
					for (int i = 0; i < 5; i++) {
						record[i] = ((int*) rec)[i];
					}
				}
			}
		}
	}
	sVec3 up = FUN_inline_Vec3(0.0f, 1.0f, 0.0f);
	m_unk0x2dc = *Body0x14();
	if (m_unk0x2a4 && (m_unk0x2a4->m_flags & 4)) {
		up = m_unk0x2ac;
	}
	float d = up.m_x * m_unk0x2ac.m_x + up.m_y * m_unk0x2ac.m_y + up.m_z * m_unk0x2ac.m_z;
	if (d < 0.2f) {
		m_unk0x2f8 = 0.0f;
		if (d < k_unk0x52f2f0) {
			d = k_unk0x52f2f0;
		}
	}
	m_unk0x2f4 = d;
	return 0;
}

// FUNCTION: LEGORACERS2 0x452dd0
int cSkelMobile::VTable0x24()
{
	m_unk0x160 = FUN_inline_Vec3(0.0f, 0.0f, 0.0f);
	m_unk0x124 = FUN_inline_Vec3(0.0f, 0.0f, 0.0f);
	m_unk0x10c = FUN_inline_Vec3(0.0f, 0.0f, 0.0f);
	if (m_unk0x2a8 & 2) {
		m_unk0x18c |= 0x40000;
		return 0;
	}
	cSkelOwner* owner = m_unk0x2a4;
	if (owner == 0 || !(owner->m_flags & 4)) {
		FUN_004a6620();
		return 0;
	}
	m_unk0x154 = FUN_inline_Vec3(0.0f, 0.0f, 0.0f);
	float mass = owner->m_mass;
	Scale(&m_unk0x160, g_unk0x579118, m_unk0x10c);
	Scale(&m_unk0x154, g_unk0x579118, m_unk0x100);
	float s = g_unk0x5790cc * m_unk0x178;
	sVec3 t = m_unk0x2c4;
	t *= s * mass;
	m_unk0x154 += t;
	m_unk0x154.m_y = (1.0f - mass) * s + m_unk0x154.m_y;
	return 0;
}

// FUNCTION: LEGORACERS2 0x452fc0
int cSkelMobile::VTable0x20()
{
	if (m_unk0x18c & 0x40000) {
		m_unk0x18c &= ~0x40000;
		m_unk0x154.m_x = 0.0f;
		m_unk0x154.m_y = 0.0f;
		m_unk0x154.m_z = 0.0f;
	}
	if (m_unk0x18c & 0x20000) {
		m_unk0x154 = Add(m_unk0x154, m_unk0x288);
		m_unk0x18c &= ~0x20000;
	}
	if ((m_unk0x2a8 & 8) && m_unk0x118.FUN_inline_LengthSq() < 0.1f) {
		m_unk0x118 = FUN_inline_Vec3(0.0f, 0.0f, 0.0f);
		m_unk0x100 = FUN_inline_Vec3(0.0f, 0.0f, 0.0f);
	}
	unsigned int flags = m_unk0x2a8 & ~4;
	m_unk0x2a8 = flags;
	if (m_unk0x2fc != 0) {
		m_unk0x2fc--;
	}
	if (flags & 3) {
		m_unk0x2fc = 5;
		m_unk0x2a8 = flags | 4;
	}
	m_unk0x2a8 &= ~3;
	if (m_unk0x300 != 0) {
		m_unk0x2f0 = 0.0f;
		m_unk0x300 = 0;
		m_unk0x2d0 = m_unk0x2c4;
		return FUN_004a67b0();
	}
	m_unk0x2f0 = g_unk0x5790d4 + m_unk0x2f0;
	float t = m_unk0x2f0;
	if (1.0f < t) {
		t = 1.0f;
	}
	sVec3 up = FUN_inline_Vec3(0.0f, 1.0f, 0.0f);
	m_unk0x2c4.FUN_004a4ce0(up, m_unk0x2d0, t);
	m_unk0x300 = 0;
	return FUN_004a67b0();
}

// FUNCTION: LEGORACERS2 0x453210
void cSkelMobile::FUN_00453210(int p_index)
{
	if (m_unk0x304 != 0) {
		sSkelTrack* track = m_unk0x1e4->m_tracks[p_index];
		float time = track->m_time;
		float rate;
		if (track->m_info) {
			rate = track->m_info->m_rate;
		}
		else {
			rate = 30.0f;
		}
		float& t = *(float*) &p_index;
		t = (30.0f / rate) * time;
		if (m_unk0x334 != 0 && t < m_unk0x330) {
			m_unk0x334 = 0;
		}
		float* entry = m_unk0x33c[m_unk0x32c];
		FloatToInt(t);
		if (!(t < entry[0]) && m_unk0x334 == 0) {
			Body0x14();
			m_unk0x32c++;
			if (m_unk0x32c >= m_unk0x338) {
				m_unk0x32c = 0;
				m_unk0x334 = 1;
				m_unk0x330 = t;
			}
			if (m_unk0x2fc != 0) {
				int v = ((int*) entry)[2];
				if (v >= 0) {
					m_unk0x30c[v]->VTable0x34();
				}
			}
		}
	}
}
