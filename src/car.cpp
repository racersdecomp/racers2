#include "speedconv.h"
#include "car.h"
#include "descinit.h"

#include "model.h"
#include "wheel.h"
#include "legocar.h"
#include "app.h"
#include "maths.h"
#include "soundmanager.h"
#include "camera.h"
#include "objectlist.h"
#include "controller.h"

// Static initialisers: 0x4c77b0/0x4c77c0 (2 pi, from maths.h); 0x4c77d0/0x4c77e0 build the factory.

// GLOBAL: LEGORACERS2 0x67b648
cRegisterCar RegisterCar = cRegisterCar("cCar");

// Inline, as in the PS2 build (multidef). It stays in this file: car.h cannot include wheel.h, which includes car.h.
// FUNCTION: LEGORACERS2 0x4c7800
inline cObject* cRegisterCar::MakeGameObj(int p_unused, void* p_desc)
{
	sInitCar* desc = (sInitCar*) p_desc;
	cApplication::GetApp()->IsEditor();
	cCar* car = new cCar(desc);
	if (cApplication::GetApp()->IsEditor()) {
		return car;
	}

	// Wheel offsets in the car's frame.
	Vector offsets[4] = {Vector(0.7f, -0.28f, 1.07f), Vector(-0.7f, -0.28f, 1.07f), Vector(0.7f, -0.28f, -1.07f), Vector(-0.7f, -0.28f, -1.07f)};
	for (unsigned int i = 0; i < 4; i++) {
		sInitMobilePhysics place(
			sPlacementDesc(Vector(2.0f, 1.5f, 11.0f), sDescQuat(Vector(0.0f, 0.0f, 0.0f), 1.0f), 0.5f, 0.5f, 0), 20.0f,
			MatDiag(1.0f, 1.0f, 1.0f)
		);
		place.m_placement.m_pos = offsets[i];
		Matrix rot;
		rot = desc->m_body.m_placement.m_rot;
		place.m_placement.m_pos *= rot;
		place.m_placement.m_pos.m_x += desc->m_body.m_placement.m_pos.m_x;
		place.m_placement.m_pos.m_y += desc->m_body.m_placement.m_pos.m_y;
		place.m_placement.m_pos.m_z += desc->m_body.m_placement.m_pos.m_z;

		sFileName model("Game Data\\Objects\\Cars\\Rob's Mini\\Mini Wheel.md2");
		sInitGeneralMobile head(sInitCObject(cObjectControl(0, 0, 0, 0, 0, 0, 0, 0, 0, 0), &String24("NoName"), &String24(g_emptyName)), place, model, 0, 0, 0);
		sInitWheel d(head, Vector(0.0f, 1.0f, 0.0f), Vector(1.0f, 0.0f, 0.0f));
		if (i < 2) {
			d.m_controlFactors.m_x = 1.0f;
			d.m_controlFactors.m_y = 0.0f;
			d.m_controlFactors.m_z = 0.0f;
		}
		else {
			d.m_controlFactors.m_x = 0.0f;
			d.m_controlFactors.m_y = 1.0f;
			d.m_controlFactors.m_z = 4.0f;
		}

		cWheel* wheel = new cWheel(&d);
		wheel->LinkToParent(car, 0);
	}
	return car;
}

// FUNCTION: LEGORACERS2 0x4c7c60
cCar::cCar(sInitCar* p_desc)
	: cGeneralMobileFadable(9, p_desc)
{
}

// FUNCTION: LEGORACERS2 0x4c7c90
int cCar::GetObjectSize()
{
	return sizeof(cCar);
}

// FUNCTION: LEGORACERS2 0x4c7ca0
void cCar::RequestKillMotion(float p_value)
{
	m_killMotionTime = p_value;
}

// FUNCTION: LEGORACERS2 0x4c7cb0
void cCar::InitialiseObject()
{
	cGeneralMobile::InitialiseObject();
	sInitCar* desc = (sInitCar*) m_desc;
	m_maxSteerAngle = desc->FUN_inline_Floats()->m_maxSteerAngle;
	m_steerRate = desc->FUN_inline_Floats()->m_steerRate;
	m_maxEngineTorque = desc->FUN_inline_Floats()->m_maxEngineTorque;
	m_engineTorqueRate = desc->FUN_inline_Floats()->m_engineTorqueRate;
	m_maxBrakeTorque = desc->m_maxBrakeTorque;
	m_engineTorque = 0;
	m_steerAngle = 0;
	m_brakeTorqueMagnitude = 0;
	m_killMotionTime = 0;
	m_controlFlags = 0;
	m_contactWheelBits = 0;
}

// FUNCTION: LEGORACERS2 0x4c7d20
int cCar::UpdateObject(float p_time)
{
	int changed = 0;

	if (m_killMotionTime > 0.0f) {
		m_killMotionTime = m_killMotionTime - p_time;
	}
	else {
		m_killMotionTime = 0;
	}

	if (m_killMotionTime > 0.0f) {
		float oldSteer = m_steerAngle;
		float oldAccel = m_engineTorque;
		ZeroKineticEnergy();
		if (oldSteer != 0.0f) {
			changed = 1;
		}
		else if (oldAccel != 0.0f) {
			changed = 1;
		}

		return changed;
	}

	cControlData state;
	if (!(m_controlFlags & 1)) {
		gpControlInterface->ReadController(this, state, 0, 0);
	}

	unsigned char buttons = state.m_buttons[1];
	float steer = state.GetAxis(0);
	float oldSteer = m_steerAngle;
	float sum = steer * m_steerRate + m_steerAngle;
	m_steerAngle = sum;
	if (steer == 0.0f) {
		m_steerAngle = sum * 0.5f;
	}

	if (m_steerAngle > m_maxSteerAngle) {
		m_steerAngle = m_maxSteerAngle;
	}

	if (-m_maxSteerAngle > m_steerAngle) {
		m_steerAngle = -m_maxSteerAngle;
	}

	unsigned int flags = m_controlFlags;
	float oldAccel = m_engineTorque;
	if ((flags & 2) == 2) {
		m_engineTorque = 0;
	}
	else {
		float accel = (float) ((buttons >> 2) & 1) * 0.1f + ((float) (buttons & 1) * -0.1f);
		float sum2 = m_engineTorqueRate * m_maxEngineTorque * accel + m_engineTorque;
		m_engineTorque = sum2;
		if (accel == 0.0f) {
			m_engineTorque = sum2 * 0.75f;
		}

		if (m_engineTorque > m_maxEngineTorque) {
			m_engineTorque = m_maxEngineTorque;
		}

		if (-m_maxEngineTorque > m_engineTorque) {
			m_engineTorque = -m_maxEngineTorque;
		}
	}

	if ((flags & 4) == 4) {
		m_brakeTorqueMagnitude = m_maxBrakeTorque;
	}
	else {
		m_brakeTorqueMagnitude = (float) ((buttons >> 1) & 1) * m_maxBrakeTorque;
	}

	if (m_brakeTorqueMagnitude != 0.0f) {
		m_engineTorque = 0;
	}

	if (oldAccel != m_engineTorque) {
		changed = 1;
	}

	if (m_steerAngle != oldSteer) {
		changed = 1;
	}

	return changed;
}

// FUNCTION: LEGORACERS2 0x4c7fd0
float cCar::GetEngineTorque(float p_a, float p_b)
{
	p_b = AbsBits(p_b);
	if (p_b < 12.0f) {
		p_b = 12.0f;
	}

	return m_engineTorque / p_b * p_a;
}

// FUNCTION: LEGORACERS2 0x4c8010
float cCar::GetSteerAngle(float p_a)
{
	return p_a * m_steerAngle;
}

// FUNCTION: LEGORACERS2 0x4c8020
float cCar::GetBrakeTorqueMagnitude(float p_a)
{
	return p_a * m_brakeTorqueMagnitude;
}

// FUNCTION: LEGORACERS2 0x4c8030
int cCar::DetachWheels()
{
	cControlData state;

	gpControlInterface->ReadController(this, state, 0, 0);
	if (state.GetLowButton(3)) {
		cSoundInterface::GetSoundSystem(1)->SfxGetSound(this, &String24("Bill"))->StopSound();
		cSoundInterface::GetSoundSystem(1)->SfxGetSound(this, &String24("Frank"))->StopSound();
		return 1;
	}

	return 0;
}

// cCar's slot 19 of the body vtable (0x536680): stops the body. An override of a cMobilePhysics-only virtual:
// VC6 passes the cMobilePhysics at +0x58 as `this` and adjusts inside (the car's +0x18c is +0x134 of it).
// FUNCTION: LEGORACERS2 0x4c80d0
void cCar::ZeroKineticEnergy()
{
	Vector zero(0, 0, 0);
	m_w = zero;
	m_vel = zero;
	m_l = zero;
	m_p = zero;
	m_engineTorque = 0;
}

// FUNCTION: LEGORACERS2 0x4c8150 FOLDED
int cCar::GetCameraMode()
{
	return tCameraModeBackAbove;
}
