#include "wheel.h"

#include "maths.h"

#include <math.h>

// Unit 0x4cc800 - 0x4cd7a0. 0x4cc800 (jmp thunk) / 0x4cc810: the maths.h 2 pi initialiser (not
// annotated); 0x4cd720 (jmp thunk) / 0x4cd730 construct g_wheelFactory. 0x4cd780 / 0x4cd790 are
// the cMobileBody-slot thunks (sub ecx, 0x58; jmp) of VTable0x20 / VTable0x24.

// GLOBAL: LEGORACERS2 0x536804
const float g_wheelPi = 3.1415927f;

// GLOBAL: LEGORACERS2 0x5368b8
const float g_wheelMaxForce = 20000.0f;

// GLOBAL: LEGORACERS2 0x67b690
cWheelFactory g_wheelFactory = cWheelFactory("cWheel");

// GLOBAL: LEGORACERS2 0x54aa94
cObjectFactory* g_unk0x54aa94 = &g_wheelFactory;

// FUNCTION: LEGORACERS2 0x4cc820
cWheel::cWheel(sWheelDesc* p_desc)
	: cUnk0x5308d0(9, p_desc)
{
	new (m_link) cUnk0x531adc();
	sWheelParams* params = p_desc->FUN_inline_Params();
	m_unk0x1f8 = params->m_unk0xf0;
	m_unk0x1fc = params->m_unk0xf4;
	m_unk0x200 = params->m_unk0xf8;
	m_unk0x204 = params->m_unk0xfc;
	m_unk0x210 = params->m_unk0x108;
	m_unk0x21c = params->m_unk0x114;
	m_unk0x220 = -params->m_unk0x118;
	m_unk0x224 = -params->m_unk0x11c;
	m_unk0x228 = params->m_unk0x120;
	m_unk0x22c = params->m_unk0x128;
	m_unk0x230 = params->m_unk0x12c;
	m_unk0x234 = params->m_unk0x124;
	m_unk0x238 = params->m_unk0x130;
	new (m_link) cWheelLink();
}

// FUNCTION: LEGORACERS2 0x4cc930
int cWheel::VTable0x50()
{
	return sizeof(cWheel);
}

// FUNCTION: LEGORACERS2 0x4cc940
void cWheel::FUN_004a2f10()
{
	cGeneralMobile::FUN_004a2f10();
	m_flags = (m_flags & 0xffe03fff) | 0x2000;
	m_unk0x240 = sVec3Init(0, 0, 0);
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
	m_unk0x268 = sVec3Init(-99999.0f, -99999.0f, -99999.0f);
}

// FUNCTION: LEGORACERS2 0x4cca10
void cWheel::VTable0x08()
{
	m_unk0x1f4 = m_parent;
	m_unk0x268 = *(sVec3*) &m_unk0x7c;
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
void cWheel::VTable0x38(int p_contact)
{
	sContact* contact = (sContact*) p_contact;

	if (m_parent) {
		cUnk0x54RigidView* shapeA = (cUnk0x54RigidView*) contact->m_shapeA;
		cUnk0x54RigidView* shapeB = (cUnk0x54RigidView*) contact->m_shapeB;
		if (shapeA->VTable0x00(0) && shapeB->VTable0x00(0)) {
			return;
		}

		if (m_unk0x23c != g_unk0x549bb8) {
			FUN_inline_Link()->FUN_004cdb00((const sUnk0x4cdb00Desc*) contact);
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
		sVec3 saved = m_unk0x268;
		if (m_parent) {
			FUN_004a3090(1);
		}
		FUN_004a3040(m_unk0x1f4, 1);
		m_unk0x268 = saved;
	}

	cCar* car = FUN_004cca50();
	if (!m_parent) {
		return FUN_inline_Body().FUN_004a6620();
	}

	if (m_unk0x23c == g_unk0x549bb8) {
		if (!m_unk0x274) {
			m_unk0x274 = 1;
			m_unk0x278 = 0;
			if (car) {
				car->m_unk0x1b4 |= m_unk0x238;
			}
		}
		else {
			m_unk0x278++;
		}
		FUN_inline_Link()->m_ends[0].FUN_004cdec0();
		FUN_inline_Link()->m_ends[1].FUN_004cdec0();
	}
	else {
		if (!m_unk0x274) {
			m_unk0x278++;
			return 0;
		}
		m_unk0x274 = 0;
		m_unk0x278 = 0;
		if (car) {
			car->m_unk0x1b4 &= ~m_unk0x238;
			return 0;
		}
	}
	return 0;
}

// FUNCTION: LEGORACERS2 0x4ccc40
int cWheel::VTable0x20()
{
	if (!m_parent) {
		return FUN_inline_Body().FUN_004a67b0();
	}

	cCar* car = FUN_004cca50();
	if (car->m_unk0x1b0 > 0.0f) {
		FUN_inline_Body().VTable0x4c();
	}

	if (!(car->m_unk0x1b4 & m_unk0x238)) {
		FUN_004cd3e0(m_unk0x228, 0);
		m_unk0x280 = 0;
		m_unk0x284 = 0;
		if (car->FUN_004c8030()) {
			FUN_004a3090(0);
		}
		return 1;
	}

	cUnk0x54RigidView* body = (cUnk0x54RigidView*) m_parent->m_unk0x54;
	sVec3 axis = m_unk0x204;
	axis.FUN_004a4e00(*body->VTable0x18());
	cUnk0x531adc* link = FUN_inline_Link();
	unsigned int other = link->m_ends[0].m_body == body;
	m_unk0x280 = link->m_ends[other].m_body->m_owner;

	sVec3 groundPoint;
	link->m_ends[other].FUN_004cde60(&groundPoint);

	sVec3 p = m_unk0x268;
	p.FUN_004a4e00(*body->VTable0x18());
	sVec3* bodyPos = body->VTable0x14();
	p.m_x = p.m_x + bodyPos->m_x;
	p.m_y = p.m_y + bodyPos->m_y;
	p.m_z = p.m_z + bodyPos->m_z;
	p.m_x = p.m_x - groundPoint.m_x;
	p.m_y = p.m_y - groundPoint.m_y;
	p.m_z = p.m_z - groundPoint.m_z;

	float compression = axis.m_x * p.m_x + axis.m_y * p.m_y + axis.m_z * p.m_z;
	float limit = m_unk0x228 + m_unk0x228;
	if (compression > limit) {
		compression = limit;
	}
	if (compression < 0.0f) {
		compression = 0.0f;
	}

	sVec3 groundVel;
	link->m_ends[other].FUN_004cdf10(&groundVel);
	sVec3 bodyVel;
	FUN_inline_Body().FUN_004a6f00(&m_unk0x268, &bodyVel);

	float force = (compression - m_unk0x228) * m_unk0x220
		+ ((bodyVel.m_x - groundVel.m_x) * axis.m_x + (bodyVel.m_y - groundVel.m_y) * axis.m_y
			+ (bodyVel.m_z - groundVel.m_z) * axis.m_z) * m_unk0x224;
	if (force < 0.0f) {
		force = 0.0f;
	}
	else if (force > g_wheelMaxForce) {
		force = 20000.0f;
	}

	sVec3 normalForce;
	normalForce.m_x = axis.m_x * force;
	normalForce.m_y = axis.m_y * force;
	normalForce.m_z = axis.m_z * force;
	if (normalForce.m_x * m_unk0x240.m_x + normalForce.m_y * m_unk0x240.m_y + normalForce.m_z * m_unk0x240.m_z <= 0.0f) {
		normalForce = sVec3Init(0, 0, 0);
		compression = m_unk0x228;
		force = 0.0f;
	}

	float friction = m_unk0x22c;
	sQuat q;
	FUN_004cd2d0(&q, 0);
	q.FUN_004a5500(*body->VTable0x1c());
	sMatrix33 m;
	m.FUN_004a4d30(&q);

	sVec3 rel;
	link->FUN_004cd8c0(&rel);
	rel.m_x = rel.m_x * -1.0f;
	rel.m_y = rel.m_y * -1.0f;
	rel.m_z = rel.m_z * -1.0f;

	sVec3 spinAxis;
	spinAxis.FUN_inline_Cross(m_unk0x210, m_unk0x204);
	spinAxis.FUN_004a4e00(m);
	float spin = m_unk0x260 * m_unk0x21c;
	m_unk0x288 = spinAxis;
	m_unk0x288.m_x = spin * m_unk0x288.m_x;
	m_unk0x288.m_y = spin * m_unk0x288.m_y;
	m_unk0x288.m_z = spin * m_unk0x288.m_z;

	rel.m_x = rel.m_x + m_unk0x288.m_x;
	rel.m_y = rel.m_y + m_unk0x288.m_y;
	sVec3 sideForce = sVec3Init(0, 0, 0);
	float torque = 0.0f;
	rel.m_z = rel.m_z + m_unk0x288.m_z;

	float normalPart = -(rel.m_x * m_unk0x240.m_x + rel.m_y * m_unk0x240.m_y + rel.m_z * m_unk0x240.m_z);
	rel.m_x = normalPart * m_unk0x240.m_x + rel.m_x;
	rel.m_y = normalPart * m_unk0x240.m_y + rel.m_y;
	rel.m_z = normalPart * m_unk0x240.m_z + rel.m_z;

	float slip = (float) sqrt(rel.m_x * rel.m_x + rel.m_z * rel.m_z + rel.m_y * rel.m_y);
	m_unk0x284 = slip;
	if (slip > 0.0001f) {
		float t = friction * force;
		if (slip < 0.25f) {
			t = slip * 4.0f * t;
		}
		t = t / slip;
		sideForce.m_x = t * rel.m_x;
		sideForce.m_y = rel.m_y * t;
		sideForce.m_z = rel.m_z * t;
		torque = -((sideForce.m_x * spinAxis.m_x + sideForce.m_y * spinAxis.m_y + sideForce.m_z * spinAxis.m_z) * m_unk0x21c);
	}

	sUnk0x4cdd70* own = &link->m_ends[1 - other];
	own->m_local.m_y = own->m_local.m_y * m_unk0x234;
	own->FUN_004cdec0();

	int count = m_unk0x278;
	if (m_unk0x27c && m_unk0x27c->m_unk0x274) {
		count = (m_unk0x27c->m_unk0x278 + count) >> 1;
	}
	float scale = (float) count * 0.1f;
	if (scale > 1.0f) {
		scale = 1.0f;
	}
	sideForce.m_x = sideForce.m_x * scale;
	sideForce.m_y = sideForce.m_y * scale;

	if (m_unk0x274) {
		link->m_unk0x5c.m_x = normalForce.m_x;
		link->m_unk0x5c.m_y = normalForce.m_y;
		link->m_unk0x5c.m_z = normalForce.m_z;
		link->m_unk0x5c.m_x = sideForce.m_x + link->m_unk0x5c.m_x;
		link->m_unk0x5c.m_y = sideForce.m_y + link->m_unk0x5c.m_y;
		link->m_unk0x5c.m_z = scale * sideForce.m_z + link->m_unk0x5c.m_z;
		link->FUN_004cd910(0);
	}

	FUN_004cd3e0(compression, torque);
	if (car && car->FUN_004c8030()) {
		FUN_004a3090(0);
	}
	return 1;
}

// FUNCTION: LEGORACERS2 0x4cd2d0
void cWheel::FUN_004cd2d0(sQuat* p_out, int p_relative)
{
	cCar* car = FUN_004cca50();
	float angle;
	if (car) {
		angle = car->FUN_004c8010(m_unk0x1f8);
	}
	else {
		angle = 0.0f;
	}

	if (p_relative) {
		if (m_unk0x238 & 0x50) {
			angle = angle + g_wheelPi;
		}
		angle = angle * 0.5f;
		p_out->m_x = 0.0f;
		p_out->m_y = (float) sin(angle);
		p_out->m_z = 0.0f;
		p_out->m_w = (float) cos(angle);
		return;
	}

	angle = angle * 0.5f;
	float s = (float) sin(angle);
	sMatrix33* m = car->GetMatrix();
	p_out->m_x = m->m_m[0][1] * s;
	p_out->m_y = m->m_m[1][1] * s;
	p_out->m_z = m->m_m[2][1] * s;
	p_out->m_w = (float) cos(angle);
}

// FUNCTION: LEGORACERS2 0x4cd3e0
void cWheel::FUN_004cd3e0(float p_compression, float p_torque)
{
	cCar* car = FUN_004cca50();
	float base;
	if (car) {
		base = car->FUN_004c8020(m_unk0x1fc);
	}
	else {
		base = 0.0f;
	}

	unsigned int absBits = *(unsigned int*) &m_unk0x260 & 0x7fffffff;
	float target = base + *(float*) &absBits + 100.0f;
	if (m_unk0x260 < 0.0f) {
		target = -target;
	}
	float error = p_torque - target;

	float drive;
	if (car) {
		drive = -car->FUN_004c7fd0(m_unk0x200, m_unk0x260);
	}
	else {
		drive = 0.0f;
	}

	float slip = g_unk0x5790d4 * m_unk0x230 * drive + m_unk0x260;
	m_unk0x260 = slip;
	float next = g_unk0x5790d4 * m_unk0x230 * error + slip;
	if (slip >= 0.001f && next < 0.001f) {
		next = -0.001f;
	}
	if (slip <= -0.001f && next > -0.001f) {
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
	m_unk0x7c.m_x = m_unk0x204.m_x * offset + m_unk0x268.m_x;
	m_unk0x7c.m_y = m_unk0x204.m_y * offset + m_unk0x268.m_y;
	m_unk0x7c.m_z = offset * m_unk0x204.m_z + m_unk0x268.m_z;

	// Rolling rotation about the wheel's local x axis (the axle): (sin, 0, 0, cos).
	sQuat spinQuat;
	spinQuat.m_x = (float) sin(angle * 0.5f);
	spinQuat.m_y = 0.0f;
	spinQuat.m_z = 0.0f;
	spinQuat.m_w = (float) cos(angle * 0.5f);

	sQuat q;
	FUN_004cd2d0(&q, 1);
	q.FUN_004a5500(spinQuat);
	m_unk0x88 = q;
}

// FUNCTION: LEGORACERS2 0x4cd6a0
void cWheel::VTable0x4c()
{
	m_unk0xcc.m_x = 0;
	m_unk0xcc.m_y = 0;
	m_unk0xcc.m_z = 0;
	m_unk0xc0.m_x = 0;
	m_unk0xc0.m_y = 0;
	m_unk0xc0.m_z = 0;
	m_unk0xb4.m_x = 0;
	m_unk0xb4.m_y = 0;
	m_unk0xb4.m_z = 0;
	m_unk0xa8.m_x = 0;
	m_unk0xa8.m_y = 0;
	m_unk0xa8.m_z = 0;
	m_unk0x260 = 0;
}

// FUNCTION: LEGORACERS2 0x4cd750
cObject* cWheelFactory::FUN_004a3e60(int p_unused, sObjectDesc* p_desc)
{
	return new cWheel((sWheelDesc*) p_desc);
}

// GLOBAL: LEGORACERS2 0x5368dc
extern const float g_unk0x5368dc = 0.3f;
