#include "car.h"

#include "model.h"
#include "wheel.h"
#include "legocar.h"
#include "vec3init.h"
#include "app.h"
#include "maths.h"
#include "soundmanager.h"

// Static initialisers: 0x4c77b0/0x4c77c0 (2 pi, from maths.h); 0x4c77d0/0x4c77e0 build the factory.

// GLOBAL: LEGORACERS2 0x67b648
cCarFactory g_carFactory = cCarFactory("cCar");

// FUNCTION: LEGORACERS2 0x4c7800
cObject* cCarFactory::FUN_004a3e60(int p_unused, sObjectDesc* p_desc)
{
	sCarDesc* desc = (sCarDesc*) p_desc;
	FUN_0049a760()->VTable0x14();
	cCar* car = new cCar(desc);
	if (FUN_0049a760()->VTable0x14()) {
		return car;
	}

	// Wheel offsets in the car's frame, then the description of each wheel object.
	static const float k_offsets[4][3] = {
		{0.7f, -0.28f, 1.07f}, {-0.7f, -0.28f, 1.07f}, {0.7f, -0.28f, -1.07f}, {-0.7f, -0.28f, -1.07f}};
	const float* offset = &k_offsets[0][0];
	unsigned int i = 0;
	do {
		// head (flags, names), placement block (14 floats at 0x34), model name, flags
		float place[14];
		place[0] = offset[0];
		place[1] = offset[1];
		place[2] = offset[2];
		place[3] = 0.0f;
		place[4] = 0.0f;
		place[5] = 0.0f;
		place[6] = 1.0f;
		place[7] = 0.5f;
		place[8] = 0.5f;
		place[9] = 0.0f;
		place[10] = 20.0f;
		place[11] = 1.0f;
		place[12] = 1.0f;
		place[13] = 1.0f;
		sMatrix33 rot;
		rot.FUN_004a4d30((sQuat*) &((char*) desc)[0x40]);
		((sVec3*) place)->FUN_004a4e00(rot);
		place[0] += *(float*) ((char*) desc + 0x34);
		place[1] += *(float*) ((char*) desc + 0x38);
		place[2] += *(float*) ((char*) desc + 0x3c);

		char d[0x134];
		*(unsigned int*) d = 0;
		*(sName24*) (d + 4) = sName24("NoName");
		*(sName24*) (d + 0x1c) = sName24(g_unk0x553888);
		for (int k = 0; k < 14; k++) {
			((float*) (d + 0x34))[k] = place[k];
		}
		*(sFileName*) (d + 0x6c) = sFileName("Game Data\\Objects\\Cars\\Rob's Mini\\Mini Wheel.md2");
		*(unsigned int*) (d + 0xec) = 0;
		float* params = (float*) (d + 0xf0);
		if (i < 2) {
			params[0] = 1.0f;
			params[1] = 0.0f;
			params[2] = 0.0f;
		}
		else {
			params[0] = 0.0f;
			params[1] = 1.0f;
			params[2] = 4.0f;
		}
		params[3] = 0.0f;
		params[4] = 1.0f;
		params[5] = 0.0f;
		params[6] = 1.0f;
		params[7] = 0.0f;
		params[8] = 0.0f;
		params[9] = 0.375f;
		params[10] = 50000.0f;
		params[11] = 7000.0f;
		params[12] = 0.3f;
		params[13] = 0.75f;
		params[14] = 2.5f;
		params[15] = 0.02f;
		*(int*) (d + 0x130) = 1;

		cWheel* wheel = new cWheel((sWheelDesc*) d);
		wheel->FUN_004a3040(car, 0);
		i++;
		offset += 3;
	} while (i < 4);
	return car;
}

// FUNCTION: LEGORACERS2 0x4c7c60
cCar::cCar(sCarDesc* p_desc)
	: cUnk0x5308d0(9, p_desc)
{
}

// FUNCTION: LEGORACERS2 0x4c7c90
int cCar::VTable0x50()
{
	return sizeof(cCar);
}

// FUNCTION: LEGORACERS2 0x4c7ca0
void cCar::VTable0x54(float p_value)
{
	m_unk0x1b0 = p_value;
}

// FUNCTION: LEGORACERS2 0x4c7cb0
void cCar::FUN_004a2f10()
{
	cGeneralMobile::FUN_004a2f10();
	sCarDesc* desc = (sCarDesc*) m_desc;
	m_unk0x198 = desc->FUN_inline_Floats()->m_unk0xf8;
	m_unk0x19c = desc->FUN_inline_Floats()->m_unk0xfc;
	m_unk0x1a0 = desc->FUN_inline_Floats()->m_unk0xf0;
	m_unk0x1a4 = desc->FUN_inline_Floats()->m_unk0xf4;
	m_unk0x1a8 = desc->m_unk0x100;
	m_unk0x18c = 0;
	m_unk0x190 = 0;
	m_unk0x194 = 0;
	m_unk0x1b0 = 0;
	m_unk0x1ac = 0;
	m_unk0x1b4 = 0;
}

// FUNCTION: LEGORACERS2 0x4c7d20
int cCar::VTable0x18(float p_time)
{
	int changed = 0;

	if (m_unk0x1b0 > 0.0f) {
		m_unk0x1b0 = m_unk0x1b0 - p_time;
	}
	else {
		m_unk0x1b0 = 0;
	}

	if (m_unk0x1b0 > 0.0f) {
		float oldAccel = m_unk0x18c;
		float oldSteer = m_unk0x190;
		cMobileBody& body = *(cMobileBody*) ((char*) this + 0x58); // the cMobileBody base, without the null check
		body.VTable0x4c();
		if (oldSteer != 0.0f) {
			changed = 1;
		}
		else if (oldAccel != 0.0f) {
			changed = 1;
		}

		return changed;
	}

	sControllerState state;
	if (!(m_unk0x1ac & 1)) {
		g_unk0x54a330->FUN_004b8250(this, &state, 0, 0);
	}

	unsigned char buttons = state.m_buttonsLo;
	float oldSteer = m_unk0x190;
	float steer = (float) state.m_axis[0] * 0.007874016f;
	float sum = steer * m_unk0x19c + m_unk0x190;
	m_unk0x190 = sum;
	if (steer == 0.0f) {
		m_unk0x190 = sum * 0.5f;
	}

	if (m_unk0x190 > m_unk0x198) {
		m_unk0x190 = m_unk0x198;
	}

	if (-m_unk0x198 > m_unk0x190) {
		m_unk0x190 = -m_unk0x198;
	}

	unsigned int flags = m_unk0x1ac;
	float oldAccel = m_unk0x18c;
	if ((flags & 2) == 2) {
		m_unk0x18c = 0;
	}
	else {
		float accel = (float) ((buttons >> 2) & 1) * 0.1f + (float) (buttons & 1) * -0.1f;
		float sum2 = m_unk0x1a4 * m_unk0x1a0 * accel + m_unk0x18c;
		m_unk0x18c = sum2;
		if (accel == 0.0f) {
			m_unk0x18c = sum2 * 0.75f;
		}

		if (m_unk0x18c > m_unk0x1a0) {
			m_unk0x18c = m_unk0x1a0;
		}

		if (-m_unk0x1a0 > m_unk0x18c) {
			m_unk0x18c = -m_unk0x1a0;
		}
	}

	if ((flags & 4) == 4) {
		m_unk0x194 = m_unk0x1a8;
	}
	else {
		m_unk0x194 = (float) ((buttons >> 1) & 1) * m_unk0x1a8;
	}

	if (m_unk0x194 != 0.0f) {
		m_unk0x18c = 0;
	}

	if (oldAccel != m_unk0x18c) {
		changed = 1;
	}

	if (m_unk0x190 != oldSteer) {
		changed = 1;
	}

	return changed;
}

// FUNCTION: LEGORACERS2 0x4c7fd0
float cCar::FUN_004c7fd0(float p_a, float p_b)
{
	p_b = FUN_inline_Abs(p_b);
	if (p_b < 12.0f) {
		p_b = 12.0f;
	}

	return m_unk0x18c / p_b * p_a;
}

// FUNCTION: LEGORACERS2 0x4c8010
float cCar::FUN_004c8010(float p_a)
{
	return p_a * m_unk0x190;
}

// FUNCTION: LEGORACERS2 0x4c8020
float cCar::FUN_004c8020(float p_a)
{
	return p_a * m_unk0x194;
}

// FUNCTION: LEGORACERS2 0x4c8030
int cCar::FUN_004c8030()
{
	sControllerState state;

	state.Clear();
	g_unk0x54a330->FUN_004b8250(this, &state, 0, 0);
	if (state.m_buttonsLo & 8) {
		FUN_004af2f0(1)->VTable0x44(this, &sName24("Bill"))->VTable0x38();
		FUN_004af2f0(1)->VTable0x44(this, &sName24("Frank"))->VTable0x38();
		return 1;
	}

	return 0;
}

// cCar's slot 19 of the body vtable (0x536680): stops the body (the body is the cMobileBody at +0x58,
// so +0x134 of it is the car's +0x18c). cLegoCarBody (legocar.h) is its view.
// FUNCTION: LEGORACERS2 0x4c80d0
void cLegoCarBody::FUN_004c80d0()
{
	sVec3Init zero(0, 0, 0);
	m_unk0xcc = zero;
	m_unk0xc0 = zero;
	m_unk0xb4 = zero;
	m_unk0xa8 = zero;
	((cCar*) ((char*) this - 0x58))->m_unk0x18c = 0;
}

// FUNCTION: LEGORACERS2 0x4c8150
int cCar::VTable0x40()
{
	return 2;
}

// The original's slot points straight at the body-side function; ours is this forwarder (the body views are
// separate classes). Behaviour identical.
void cCar::VTable0x4c()
{
	((cLegoCarBody*) FUN_inline_MobileBody())->FUN_004c80d0();
}
