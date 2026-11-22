#ifndef CAR_H
#define CAR_H

#include "controller.h"
#include "generalmobile.h"
#include "objectfactory.h"

// Unit 0x4c77b0 - 0x4c8160: cCar (factory name "cCar"; the create function loads
// "Game Data\Objects\Cars\Rob's Mini\Mini Wheel.md2"), its factory (g_carFactory, 0x67b648) and a few
// helpers. The class is a cUnk0x5308d0 (cGeneralMobile subclass); the +0x58 body vtable is 0x536680,
// whose slot 19 (0x4c80d0, zeroes four vectors of the body) is not reproduced here.

// Description of a cCar: sGeneralMobileDesc plus five floats at 0xf0.
// sGeneralMobileDesc 0xf0-0xfc read as floats by cCar.
struct sCarDescFloats {
	float m_unk0xf0; // 0xf0
	float m_unk0xf4; // 0xf4
	float m_unk0xf8; // 0xf8
	float m_unk0xfc; // 0xfc
};

struct sCarDesc : public sGeneralMobileDesc {
	sCarDescFloats m_unk0xf0; // 0xf0
	float m_unk0x100; // 0x100
	sCarDescFloats* FUN_inline_Floats() { return &m_unk0xf0; }
};

// Engine constant 0x530928 (12.0f), defined in another unit.
extern float g_unk0x530928;

// SIZE 0x1b8
// VTABLE: LEGORACERS2 0x5366d0 cObject
// VTABLE: LEGORACERS2 0x536680 cMobileBody
class cCar : public cUnk0x5308d0 {
public:
	// FUNCTION: LEGORACERS2 0x403910 FOLDED
	int Body0x08() { return 0; }
	virtual void VTable0x4c(); // cMobileBody slot 0x4c: zero the body (0x4c80d0, cLegoCarBody::FUN_004c80d0)
	cCar(sCarDesc* p_desc); // 0x4c7c60, out of line

	void InitialiseObject();
	// FUNCTION: LEGORACERS2 0x403920 FOLDED
	int VTable0x14() { return 1; } // 0x403920
	int VTable0x18(float p_time);
	int VTable0x40();
	virtual int VTable0x50();
	virtual void VTable0x54(float p_value);

	float GetEngineTorque(float p_a, float p_b);
	float FUN_004c8010(float p_a);
	float GetBrakeTorqueMagnitude(float p_a);
	int DetachWheels();

	float m_unk0x18c;       // 0x18c
	float m_unk0x190;       // 0x190
	float m_unk0x194;       // 0x194
	float m_unk0x198;       // 0x198
	float m_unk0x19c;       // 0x19c
	float m_unk0x1a0;       // 0x1a0
	float m_unk0x1a4;       // 0x1a4
	float m_unk0x1a8;       // 0x1a8
	unsigned int m_unk0x1ac; // 0x1ac
	float m_unk0x1b0;       // 0x1b0
	int m_unk0x1b4;         // 0x1b4
};

// VTABLE: LEGORACERS2 0x536670
class cRegisterCar : public cObjectFactory {
public:
	cRegisterCar(const char* p_name) : cObjectFactory(p_name) {}

	cObject* MakeGameObj(int p_unused, sObjectDesc* p_desc);
};

#endif // CAR_H
