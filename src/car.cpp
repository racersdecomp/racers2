#include "car.h"

#include "model.h"
#include "soundmanager.h"

// Static initialisers: 0x4c77b0/0x4c77c0 (2 pi, from maths.h); 0x4c77d0/0x4c77e0 build the factory.

// GLOBAL: LEGORACERS2 0x67b648
cCarFactory g_carFactory("cCar");

// STUB: LEGORACERS2 0x4c7800
cObject* cCarFactory::FUN_004a3e60(int p_unused, sObjectDesc* p_desc)
{
	return 0; // 1112 bytes: loads the wheel model and builds the car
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

// STUB: LEGORACERS2 0x4c7d20
int cCar::VTable0x18(float p_time)
{
	return 0; // 686 bytes: steering / throttle update from the controller
}

// FUNCTION: LEGORACERS2 0x4c7fd0
float cCar::FUN_004c7fd0(float p_a, float p_b)
{
	p_b = FUN_inline_Abs(p_b);
	if (p_b < g_unk0x530928) {
		p_b = g_unk0x530928;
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

// FUNCTION: LEGORACERS2 0x4c8150
int cCar::VTable0x40()
{
	return 2;
}
