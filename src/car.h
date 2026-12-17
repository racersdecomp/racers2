#ifndef CAR_H
#define CAR_H

#include "generalmobile.h"
#include "objectfactory.h"

// Unit 0x4c77b0 - 0x4c8160: cCar (factory name "cCar"; the create function loads
// "Game Data\Objects\Cars\Rob's Mini\Mini Wheel.md2"), its factory (g_carFactory, 0x67b648) and a few
// helpers. The class is a cGeneralMobileFadable (cGeneralMobile subclass); the +0x58 body vtable is 0x536680,
// whose slot 19 is cCar::VTable0x4c (0x4c80d0, zeroes four vectors of the body).

// Description of a cCar (PS2 sInitCar: cCar::cCar(sInitCar*); no PS2 layout): sInitGeneralMobile plus five floats at 0xf0.
// Base, not member: the PS2 cCar ctor passes the pointer unchanged to cGeneralMobile(eObjType, sInitGeneralMobile*).
// sInitGeneralMobile 0xf0-0xfc read as floats by cCar.
struct sCarDescFloats {
	float m_unk0xf0; // 0xf0
	float m_unk0xf4; // 0xf4
	float m_unk0xf8; // 0xf8
	float m_unk0xfc; // 0xfc
};

// The constructor / empty destructor are legocar.cpp's function-local static's (CreateALegoCar 0x443360; op165: was
// legocar.cpp's sLcLegoCarDesc twin with the head as a member).
// SIZE 0x104
struct sInitCar : public sInitGeneralMobile {
	sInitCar(const sInitGeneralMobile& p_head) : sInitGeneralMobile(p_head)
	{
		m_unk0xf0.m_unk0xf0 = 10000.0f;
		m_unk0xf0.m_unk0xf4 = 1.0f;
		m_unk0xf0.m_unk0xf8 = 0.8f;
		m_unk0xf0.m_unk0xfc = 1.0f;
		m_unk0x100 = 2000.0f;
	}
	~sInitCar() {}

	sCarDescFloats m_unk0xf0; // 0xf0
	float m_unk0x100; // 0x100
	sCarDescFloats* FUN_inline_Floats() { return &m_unk0xf0; }
};


// SIZE 0x1b8
// VTABLE: LEGORACERS2 0x5366d0 cObject
// VTABLE: LEGORACERS2 0x536680 cMobilePhysics
class cCar : public cGeneralMobileFadable {
public:
	// FUNCTION: LEGORACERS2 0x403910 FOLDED
	int CanBePutToSleep() { return 0; }
	virtual void ZeroKineticEnergy(); // cMobilePhysics slot 0x4c: zero the body (0x4c80d0)
	cCar(sInitCar* p_desc); // 0x4c7c60, out of line

	void InitialiseObject();
	// FUNCTION: LEGORACERS2 0x403920 FOLDED
	int ReInitialisable() { return 1; } // VTable0x14: 0x403920
	int UpdateObject(float p_time); // VTable0x18
	int GetCameraMode(); // VTable0x40
	virtual int GetObjectSize();
	virtual void RequestKillMotion(float p_value);

	float GetEngineTorque(float p_a, float p_b);
	float GetSteerAngle(float p_a);
	float GetBrakeTorqueMagnitude(float p_a);
	int DetachWheels();

	float m_engineTorque;       // 0x18c
	float m_steerAngle;       // 0x190
	float m_brakeTorqueMagnitude;       // 0x194
	float m_unk0x198;       // 0x198
	float m_unk0x19c;       // 0x19c
	float m_unk0x1a0;       // 0x1a0
	float m_unk0x1a4;       // 0x1a4
	float m_unk0x1a8;       // 0x1a8
	unsigned int m_unk0x1ac; // 0x1ac
	float m_unk0x1b0;       // 0x1b0
	int m_unk0x1b4;         // 0x1b4
public: // PS2-DECL block: PS2 method names; return types unknown (void placeholder), all UNSURE-SIG
	void OtherWheelOnAxleIsTouching(int); // PS2-DECL: cCar::OtherWheelOnAxleIsTouching(int)
};

// VTABLE: LEGORACERS2 0x536670
class cRegisterCar : public cObjectFactory {
public:
	cRegisterCar(const char* p_name) : cObjectFactory(p_name) {}

	cObject* MakeGameObj(int p_unused, void* p_desc);
};

#endif // CAR_H
