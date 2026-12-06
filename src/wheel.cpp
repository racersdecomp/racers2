// This unit's pi (maths.h's g_pi is made an alias of it: one copy in .rdata, rule D3).
// GLOBAL: LEGORACERS2 0x536804
static const float g_wheelPi = 3.1415927f;
#define LR2_UNIT_PI g_wheelPi

#include "speedconv.h"
#include "wheel.h"

#include "maths.h"

#include <math.h>

// Unit 0x4cc800 - 0x4cd7a0. 0x4cc800 (jmp thunk) / 0x4cc810: the maths.h 2 pi initialiser (not
// annotated); 0x4cd720 (jmp thunk) / 0x4cd730 construct g_wheelFactory. 0x4cd780 / 0x4cd790 are
// the cMobilePhysics-slot thunks (sub ecx, 0x58; jmp) of VTable0x20 / VTable0x24.


// GLOBAL: LEGORACERS2 0x5368b8
const float g_wheelMaxForce = 20000.0f;

// FUNCTION: LEGORACERS2 0x4cc820
cWheel::cWheel(sWheelDesc* p_desc)
	: cUnk0x5308d0(9, p_desc), m_unk0x1f8(p_desc->m_unk0xf0.m_unk0xf0), m_unk0x1fc(p_desc->m_unk0xf0.m_unk0xf4),
	  m_unk0x200(p_desc->m_unk0xf0.m_unk0xf8), m_unk0x204(p_desc->m_unk0xf0.m_unk0xfc),
	  m_unk0x210(p_desc->m_unk0xf0.m_unk0x108), m_unk0x21c(p_desc->m_unk0xf0.m_unk0x114),
	  m_unk0x220(-p_desc->m_unk0xf0.m_unk0x118), m_unk0x224(-p_desc->m_unk0xf0.m_unk0x11c),
	  m_unk0x228(p_desc->m_unk0xf0.m_unk0x120), m_unk0x22c(p_desc->m_unk0xf0.m_unk0x128),
	  m_unk0x230(p_desc->m_unk0xf0.m_unk0x12c), m_unk0x234(p_desc->m_unk0xf0.m_unk0x124),
	  m_unk0x238(p_desc->m_unk0xf0.m_unk0x130)
{
}

// FUNCTION: LEGORACERS2 0x4cc930
int cWheel::VTable0x50()
{
	return sizeof(cWheel);
}

// Layer bits of the flags word, updated through its address (as cLegoCarBrick does).
static inline void FUN_inline_Flags(unsigned int* p_flags, unsigned int p_clear, unsigned int p_set)
{
	*p_flags = *p_flags & p_clear | p_set;
}

// FUNCTION: LEGORACERS2 0x4cc940
void cWheel::InitialiseObject()
{
	cGeneralMobile::InitialiseObject();
	FUN_inline_Flags(&m_flags, 0xffe03fff, 0x2000);
	m_unk0x240 = Vector(0, 0, 0);
	m_unk0x23c = 0;
	m_unk0x258 = 0;
	m_unk0x25c = 0;
	m_unk0x260 = 0;
	m_unk0x280 = 0;
	m_unk0x1f4 = 0;
	m_unk0x27c = 0;
	m_unk0x278 = 0;
	m_unk0x274 = 0;
	m_unk0x284 = 0;
	m_unk0x264 = m_unk0x228;
	m_unk0x268 = Vector(-99999.0f, -99999.0f, -99999.0f);
}

// FUNCTION: LEGORACERS2 0x4cca10
void cWheel::VTable0x08()
{
	m_unk0x1f4 = m_parent;
	m_unk0x268 = *(Vector*) &m_unk0x7c;
}

// FUNCTION: LEGORACERS2 0x4cca40
void cWheel::VTable0x0c()
{
	m_unk0x1f4 = 0;
}

// FUNCTION: LEGORACERS2 0x4cca50
cCar* cWheel::FUN_004cca50()
{
	return (cCar*) m_parent;
}

// FUNCTION: LEGORACERS2 0x4cca60
int cWheel::VTable0x34(sContact* p_contact)
{
	if (m_parent) {
		p_contact->m_unk0x48 = 0x20;
	}
	return 0;
}

// FUNCTION: LEGORACERS2 0x4cca80
void cWheel::StoreSpecialContact(int p_contact)
{
	sContact* contact = (sContact*) p_contact;

	if (m_parent) {
		cUnk0x54RigidView* shapeA = (cUnk0x54RigidView*) contact->m_shapeA;
		cUnk0x54RigidView* shapeB = (cUnk0x54RigidView*) contact->m_shapeB;
		if (shapeA->VTable0x00(0) && shapeB->VTable0x00(0)) {
			return;
		}

		if (m_unk0x23c != g_unk0x549bb8) {
			FUN_inline_Link()->SetupContactPoints((const sUnk0x4cdb00Desc*) contact);
			m_unk0x240 = contact->m_unk0x0c;
			m_unk0x258 = contact->m_unk0x24;
			float y = m_unk0x240.m_y;
			if (0.25f <= y) {
				m_unk0x23c = g_unk0x549bb8;
			}
		}
	}
}

// FUNCTION: LEGORACERS2 0x4ccb10
int cWheel::VTable0x24()
{
	if (m_parent != m_unk0x1f4) {
		Vector saved = m_unk0x268;
		if (m_parent) {
			UnlinkFromParent(1);
		}
		LinkToParent(m_unk0x1f4, 1);
		m_unk0x268 = saved;
	}

	cCar* car = FUN_004cca50();
	if (!m_parent) {
		return FUN_inline_Body().StandardPreparePhysics();
	}

	if (m_unk0x23c != g_unk0x549bb8) {
		if (!m_unk0x274) {
			m_unk0x278++;
			return 0;
		}
		m_unk0x274 = 0;
		m_unk0x278 = 0;
		if (car) {
			car->m_unk0x1b4 &= ~m_unk0x238;
		}
	}
	else {
		if (m_unk0x274) {
			m_unk0x278++;
		}
		else {
			m_unk0x274 = 1;
			m_unk0x278 = 0;
			if (car) {
				car->m_unk0x1b4 |= m_unk0x238;
			}
		}
		FUN_inline_Link()->m_ends[0].CacheWorldRelPos();
		FUN_inline_Link()->m_ends[1].CacheWorldRelPos();
	}
	return 0;
}

// FUNCTION: LEGORACERS2 0x4ccc40
int cWheel::VTable0x20()
{
	int fxpad0 = 0; int fxpad1 = 0; int fxpad2 = 0;
	if (!m_parent) {
		return FUN_inline_Body().StandardUpdatePhysics();
	}

	cCar* car = FUN_004cca50();
	if (car->m_unk0x1b0 > 0.0f) {
		FUN_inline_Body().VTable0x4c();
	}

	if (!(car->m_unk0x1b4 & m_unk0x238)) {
		MoveTheWheel(m_unk0x228, 0);
		m_unk0x280 = 0;
		m_unk0x284 = 0;
		if (car->DetachWheels()) {
			UnlinkFromParent(0);
		}
		return 1;
	}

	cUnk0x54RigidView* body = (cUnk0x54RigidView*) m_parent->m_unk0x54;
	Vector axis = m_unk0x204;
	axis.FUN_004a4e00(*body->VTable0x18());
	int other = 0;
	if (FUN_inline_Link()->m_ends[0].m_body == body) {
		other = 1;
	}
	m_unk0x280 = FUN_inline_Link()->m_ends[other].m_body->m_owner;

	Vector groundPoint;
	FUN_inline_Link()->m_ends[other].GetWorldPos(&groundPoint);

	Vector p = m_unk0x268;
	p.FUN_004a4e00(*body->VTable0x18());
	p += *body->VTable0x14();
	p -= groundPoint;

	float compression = axis.FUN_inline_Dot(p);
	float limit = m_unk0x228 + m_unk0x228;
	if (compression > limit) {
		compression = limit;
	}
	if (compression < 0.0f) {
		compression = 0.0f;
	}

	Vector groundVel;
	FUN_inline_Link()->m_ends[other].GetWorldVel(&groundVel);
	Vector bodyVel;
	FUN_inline_Body().GetOffsetFromParentVelWS(&m_unk0x268, &bodyVel);

	Vector n = bodyVel;
	n -= groundVel;
	float force = (compression - m_unk0x228) * m_unk0x220 + n.FUN_inline_Dot(axis) * m_unk0x224;
	if (force < 0.0f) {
		force = 0.0f;
	}
	else if (force > g_wheelMaxForce) {
		force = 20000.0f;
	}

	n.m_x = axis.m_x * force;
	n.m_y = axis.m_y * force;
	n.m_z = axis.m_z * force;
	if (n.FUN_inline_Dot(m_unk0x240) <= 0.0f) {
		n = Vector(0, 0, 0);
		force = 0.0f;
		compression = m_unk0x228;
	}

	float friction = m_unk0x22c;
	Quaternion q;
	GetWheelDirection(&q, 0);
	q.FUN_004a5500(*body->VTable0x1c());
	Matrix m;
	m.FUN_004a4d30(&q);

	Vector rel;
	FUN_inline_Link()->GetWorldVelocityDiff(&rel);
	rel *= -1.0f;

	// match-only X87-DOT-AFTER-CROSS piece numbering (x16a): clearing spinAxis in member order first (dead
	// stores, no code) numbers its pieces early, so sideForce's pieces lead the products of the torque dot
	// below (`fld [sideForce.z]; fmul [spinAxis.z]`) as in the original. 97.04 -> 98.80.
	Vector spinAxis;
	spinAxis.m_x = 0.0f;
	spinAxis.m_y = 0.0f;
	spinAxis.m_z = 0.0f;
	spinAxis.FUN_inline_Cross(m_unk0x210, m_unk0x204);
	spinAxis.FUN_004a4e00(m);
	m_unk0x288 = spinAxis;
	m_unk0x288 *= m_unk0x260 * m_unk0x21c;
	rel += m_unk0x288;
	Vector sideForce;
	sideForce.FUN_inline_Set(0.0f, 0.0f, 0.0f);
	float torque = 0.0f;

	float normalPart = -rel.FUN_inline_Dot(m_unk0x240);
	rel.m_x = normalPart * m_unk0x240.m_x + rel.m_x;
	rel.m_y = normalPart * m_unk0x240.m_y + rel.m_y;
	rel.m_z = normalPart * m_unk0x240.m_z + rel.m_z;

	float slip = rel.FUN_inline_LengthSq();
	slip = (float) sqrt(slip);
	m_unk0x284 = slip;
	if (slip > 0.0001f) {
		limit = friction * force;		// reuses limit (one variable in the original; res5, ilsolve E1)
		if (slip < 0.25f) {
			limit = (slip * 4.0f) * limit;
		}
		sideForce.m_x = (limit = limit / slip) * rel.m_x;
		sideForce.m_y = rel.m_y * limit;
		sideForce.m_z = rel.m_z * limit;
		torque = -(spinAxis.FUN_inline_Dot(sideForce) * m_unk0x21c);
	}

	Vector local = FUN_inline_Link()->m_ends[1 - other].m_local;
	local.m_y = local.m_y * m_unk0x234;
	FUN_inline_Link()->m_ends[1 - other].m_local = local;
	cMaterialPoint* own = &FUN_inline_Link()->m_ends[1 - other];
	own->CacheWorldRelPos();

	other = m_unk0x278;		// reuses other (one variable in the original; res5, ilsolve E1)
	if (m_unk0x27c && m_unk0x27c->m_unk0x274) {
		other = (m_unk0x27c->m_unk0x278 + other) >> 1;
	}
	limit = (float) other * 0.1f;		// reuses limit again (res5, ilsolve E1)
	if (limit > 1.0f) {
		limit = 1.0f;
	}
	sideForce.m_x = sideForce.m_x * limit;
	sideForce.m_y = sideForce.m_y * limit;
	sideForce.m_z = limit * sideForce.m_z;

	if (m_unk0x274) {
		FUN_inline_Link()->m_unk0x5c = n;
		FUN_inline_Link()->m_unk0x5c += sideForce;
		FUN_inline_Link()->ApplyForce(0);
	}

	MoveTheWheel(compression, torque);
	if (car && car->DetachWheels()) {
		UnlinkFromParent(0);
	}
	return 1;
}

// FUNCTION: LEGORACERS2 0x4cd2d0
void cWheel::GetWheelDirection(Quaternion* p_out, int p_relative)
{
	float angle = 0.0f;
	cCar* car = FUN_004cca50();
	if (car) {
		angle = car->GetSteerAngle(m_unk0x1f8);
	}

	if (p_relative) {
		if (m_unk0x238 & 0x50) {
			angle = angle + g_wheelPi;
		}
		angle = angle * 0.5f;
		Vector axis;
		axis.m_x = 0.0f;
		axis.m_y = (float) sin(angle);
		axis.m_z = 0.0f;
		Quaternion q;
		*(Vector*) &q = axis;
		q.m_w = (float) cos(angle);
		*p_out = q;
		return;
	}

	angle = angle * 0.5f;
	float s = (float) sin(angle);
	Matrix* m = car->GetMatrix();
	Vector axis;
	axis.FUN_inline_Set(m->m_m[0][1], m->m_m[1][1], m->m_m[2][1]);
	axis *= s;
	Quaternion q;
	*(Vector*) &q = axis;
	q.m_w = (float) cos(angle);
	*p_out = q;
}

extern const float g_unk0x531ae8;

// |f| through the float's bits (file-local inline; the cousin of legowheel.cpp's).
static inline float FUN_inline_WheelAbs2(float p_f)
{
	unsigned int bits = *(unsigned int*) &p_f & 0x7fffffff;
	return *(float*) &bits;
}

// FUNCTION: LEGORACERS2 0x4cd3e0
void cWheel::MoveTheWheel(float p_compression, float p_torque)
{
	float base = 0.0f;
	float drive = 0.0f;
	cCar* car = FUN_004cca50();
	if (car) {
		base = car->GetBrakeTorqueMagnitude(m_unk0x1fc);
	}

	float target = base + FUN_inline_WheelAbs2(m_unk0x260) + 100.0f;
	float speed = m_unk0x260;
	if (speed < 0.0f) {
		target = -target;
	}
	float error = p_torque - target;

	if (car) {
		drive = -car->GetEngineTorque(m_unk0x200, speed);
	}

	float slip = g_unk0x5790d4 * m_unk0x230 * drive + m_unk0x260;
	m_unk0x260 = slip;
	float next = g_unk0x5790d4 * m_unk0x230 * error + slip;
	if (slip >= 0.001f && next < 0.001f) {
		next = g_unk0x531ae8;
	}
	if (slip <= g_unk0x531ae8 && next > g_unk0x531ae8) {
		next = 0.001f;
	}
	m_unk0x260 = next;

	m_unk0x25c = next * g_unk0x5790d4 + m_unk0x25c;
	if (m_unk0x25c > g_wheelPi + g_wheelPi) {
		m_unk0x25c = m_unk0x25c - (g_wheelPi + g_wheelPi);
	}
	if (m_unk0x25c < 0.0f) {
		m_unk0x25c = g_wheelPi + g_wheelPi + m_unk0x25c;
	}

	float angle = m_unk0x25c;
	if (m_unk0x238 & 0x50) {
		angle = (g_wheelPi + g_wheelPi) - m_unk0x25c;
	}

	m_unk0x264 = (p_compression - m_unk0x264) * 0.125f + m_unk0x264;
	float offset = -(m_unk0x264 - m_unk0x21c);
	Vector v = m_unk0x204;
	v *= offset;
	v += m_unk0x268;
	m_unk0x7c = v;

	// Rolling rotation about the wheel's local x axis (the axle): (sin, 0, 0, cos).
	v.FUN_inline_Set((float) sin(angle * 0.5f), 0.0f, 0.0f);
	Quaternion spinQuat;
	*(Vector*) &spinQuat = v;
	spinQuat.m_w = (float) cos(angle * 0.5f);

	Quaternion q;
	GetWheelDirection(&q, 1);
	q.FUN_004a5500(spinQuat);
	m_unk0x88 = q;
}

// FUNCTION: LEGORACERS2 0x4cd6a0
void cWheel::VTable0x4c()
{
	Vector zero;
	zero.m_x = 0;
	zero.m_y = 0;
	zero.m_z = 0;
	m_unk0xcc = zero;
	m_unk0xc0 = zero;
	m_unk0xb4 = zero;
	m_unk0xa8 = zero;
	m_unk0x260 = 0;
}

// GLOBAL: LEGORACERS2 0x67b690
cRegisterWheel g_wheelFactory = cRegisterWheel("cWheel");

// GLOBAL: LEGORACERS2 0x54aa94
cObjectFactory* g_unk0x54aa94 = &g_wheelFactory;

// GLOBAL: LEGORACERS2 0x5368d8
extern const float g_unk0x5368d8 = 0.03f;

// GLOBAL: LEGORACERS2 0x5368dc
extern const float g_unk0x5368dc = 0.3f;
