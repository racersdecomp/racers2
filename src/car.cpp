#include "car.h"
#include "descinit.h"

#include "model.h"
#include "wheel.h"
#include "legocar.h"
#include "vec3init.h"
#include "app.h"
#include "maths.h"
#include "soundmanager.h"
#include "camera.h"
#include "objectlist.h"

// Static initialisers: 0x4c77b0/0x4c77c0 (2 pi, from maths.h); 0x4c77d0/0x4c77e0 build the factory.

// GLOBAL: LEGORACERS2 0x67b648
cRegisterCar g_carFactory = cRegisterCar("cCar");

// Placement block of a mobile object description (description + 0x34): the placement, a float
// and the scale, 0x38 bytes.
struct sCarWheelPlacement {
	sCarWheelPlacement(const sPlacementDesc& p_placement, float p_unk0x28, const Vector& p_scale)
		: m_placement(p_placement), m_unk0x28(p_unk0x28), m_scale(p_scale)
	{
	}

	sPlacementDesc m_placement; // 0x00
	float m_unk0x28;            // 0x28
	Vector m_scale;              // 0x2c
};

// The placement temporary of the wheel description. Its last field is stored as an INTEGER zero in the
// original (the cached zero register, not an immediate), so the constructor takes an int and writes it
// through a cast (sPlacementDesc::m_unk0x24 is declared float). match-only (notes/match_only_inventory.md)
struct sCarPlacementDesc : public sPlacementDesc {
	sCarPlacementDesc(const Vector& p_pos, const sQuat& p_rot, float p_a, float p_b, int p_c)
	{
		m_pos = p_pos;
		m_rot = p_rot;
		m_unk0x1c = p_a;
		m_unk0x20 = p_b;
		*(int*) &m_unk0x24 = p_c;
	}
};

// Flags of a mobile object description (description + 0xec).
struct sCarWheelFlags {
	sCarWheelFlags()
	{
		m_bit0 = 0;
		m_bit1 = 0;
		m_rest = 0;
	}

	unsigned int m_bit0 : 1;
	unsigned int m_bit1 : 1;
	unsigned int m_rest : 30;
};

// The cGeneralMobile part of the wheel description, built in a temporary, 0xf0 bytes.
struct sCarWheelBase {
	sCarWheelBase(const sObjectDescHeader& p_head, const sCarWheelPlacement& p_placement, sFileName p_model)
		: m_head(p_head), m_placement(p_placement), m_model(p_model)
	{
	}

	sObjectDescHeader m_head;       // 0x00
	sCarWheelPlacement m_placement; // 0x34
	sFileName m_model;              // 0x6c
	sCarWheelFlags m_flags;         // 0xec
};

// The description a cWheel is built from (see sWheelParams), 0x134 bytes.
struct sCarWheelDesc {
	sCarWheelDesc(const sCarWheelBase& p_base) : m_base(p_base) {}
	void FUN_inline_SetAxes(const Vector& p_a, const Vector& p_b)
	{
		m_unk0xfc = p_a;
		m_unk0x108 = p_b;
	}

	sCarWheelBase m_base;    // 0x00
	Vector m_unk0xf0;         // 0xf0
	Vector m_unk0xfc;         // 0xfc
	Vector m_unk0x108;        // 0x108
	float m_unk0x114;        // 0x114
	float m_unk0x118;        // 0x118
	float m_unk0x11c;        // 0x11c
	float m_unk0x120;        // 0x120
	float m_unk0x124;        // 0x124
	float m_unk0x128;        // 0x128
	float m_unk0x12c;        // 0x12c
	unsigned int m_unk0x130; // 0x130
	int m_unk0x134;          // 0x134 never written here; the original's temporary is 0x138 bytes (frame 0x3f0)
};

// FUNCTION: LEGORACERS2 0x4c7800
cObject* cRegisterCar::MakeGameObj(int p_unused, sObjectDesc* p_desc)
{
	sCarDesc* desc = (sCarDesc*) p_desc;
	GetApp()->VTable0x14();
	cCar* car = new cCar(desc);
	if (GetApp()->VTable0x14()) {
		return car;
	}

	// Wheel offsets in the car's frame.
	Vector offsets[4] = {{0.7f, -0.28f, 1.07f}, {-0.7f, -0.28f, 1.07f}, {0.7f, -0.28f, -1.07f}, {-0.7f, -0.28f, -1.07f}};
	for (unsigned int i = 0; i < 4; i++) {
		sCarWheelPlacement place(
			sCarPlacementDesc(sVec3C(2.0f, 1.5f, 11.0f), sDescQuat(sVec3C(0.0f, 0.0f, 0.0f), 1.0f), 0.5f, 0.5f, 0), 20.0f,
			sVec3C(1.0f, 1.0f, 1.0f)
		);
		place.m_placement.m_pos = offsets[i];
		sMatrix33 rot;
		rot.FUN_004a4d30((sQuat*) &((char*) desc)[0x40]);
		place.m_placement.m_pos.FUN_004a4e00(rot);
		place.m_placement.m_pos.m_x += *(float*) ((char*) desc + 0x34);
		place.m_placement.m_pos.m_y += *(float*) ((char*) desc + 0x38);
		place.m_placement.m_pos.m_z += *(float*) ((char*) desc + 0x3c);

		sFileName model("Game Data\\Objects\\Cars\\Rob's Mini\\Mini Wheel.md2");
		sCarWheelDesc d(sCarWheelBase(sObjectDescHeader(0, String24("NoName"), String24(g_unk0x553888)), place, model));
		d.m_unk0x114 = 0.375f;
		d.m_unk0x118 = 50000.0f;
		d.m_unk0x11c = 7000.0f;
		d.m_unk0x120 = 0.3f;
		d.m_unk0x124 = 0.75f;
		d.m_unk0x128 = 2.5f;
		d.m_unk0x12c = 0.02f;
		d.m_unk0x130 = 1;
		d.FUN_inline_SetAxes(sVec3C(0.0f, 1.0f, 0.0f), sVec3C(1.0f, 0.0f, 0.0f));
		if (i < 2) {
			d.m_unk0xf0.m_x = 1.0f;
			d.m_unk0xf0.m_y = 0.0f;
			d.m_unk0xf0.m_z = 0.0f;
		}
		else {
			d.m_unk0xf0.m_x = 0.0f;
			d.m_unk0xf0.m_y = 1.0f;
			d.m_unk0xf0.m_z = 4.0f;
		}

		cWheel* wheel = new cWheel((sWheelDesc*) &d);
		wheel->LinkToParent(car, 0);
	}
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
void cCar::InitialiseObject()
{
	cGeneralMobile::InitialiseObject();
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
		float oldSteer = m_unk0x190;
		float oldAccel = m_unk0x18c;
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
		gpControlInterface->ReadController(this, &state, 0, 0);
	}

	unsigned char buttons = state.m_buttonsLo;
	float steer = (float) state.m_axis[0] * 0.007874016f;
	float oldSteer = m_unk0x190;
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
		float accel = (float) ((buttons >> 2) & 1) * 0.1f + ((float) (buttons & 1) * -0.1f);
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

// Absolute value through an integer copy of the bits (model.h FUN_inline_Abs masks in place instead): the
// argument is stored to its slot, then masked in a second register.
static inline float FUN_inline_AbsBits(float p_value)
{
	int bits = *(int*) &p_value & 0x7fffffff;
	return *(float*) &bits;
}

// FUNCTION: LEGORACERS2 0x4c7fd0
float cCar::GetEngineTorque(float p_a, float p_b)
{
	p_b = FUN_inline_AbsBits(p_b);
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
float cCar::GetBrakeTorqueMagnitude(float p_a)
{
	return p_a * m_unk0x194;
}

// FUNCTION: LEGORACERS2 0x4c8030
int cCar::DetachWheels()
{
	sControllerState state;

	state.Clear();
	gpControlInterface->ReadController(this, &state, 0, 0);
	if (state.m_buttonsLo & 8) {
		FUN_004af2f0(1)->VTable0x44(this, &String24("Bill"))->VTable0x38();
		FUN_004af2f0(1)->VTable0x44(this, &String24("Frank"))->VTable0x38();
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
