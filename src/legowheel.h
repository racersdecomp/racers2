#ifndef LEGOWHEEL_H
#define LEGOWHEEL_H

#include "wheel.h"

// Unit 0x44b260 - 0x44ca50: cLegoWheel, the wheel object of a cLegoCar (the car creates four of them,
// 0x2c8 bytes each). It is a cWheel (wheel.h; constructor 0x4cc820) that overrides the update and the
// contact handling: the update (0x44b3d0) is the cWheel one plus the road-surface lookup and the
// skid / dust effects. The parent object (m_parent) is the cLegoCar. Vtables 0x531a88 (cObject),
// 0x531a38 (cMobileBody) and 0x531a34 (the 0x18c constraint part, slot 0 = the shared destructor
// thunk 0x44ca40). Its static data: 2 pi (0x56ec98, maths.h), a name (0x56eca0) and the two
// reciprocal floats 0x56ec90 / 0x56ec94.

class cLegoCar;

// A four-byte colour (0x44bda0), built in place by the surface lookup.
struct sWheelColour {
	sWheelColour(char p_a, char p_b, char p_c, char p_d); // 0x44bda0

	unsigned char m_bytes[4];
};

// What the surface slot of a body fills in (and the 0x14-byte record at the car parameters + 0xe4).
// SIZE 0x14
struct sWheelSurface {
	float m_unk0x00;           // 0x00
	int m_unk0x04;             // 0x04
	float m_unk0x08;           // 0x08 amount (the dust effect needs >= 0.1)
	unsigned char m_colour[4]; // 0x0c
	short m_type;              // 0x10 priority; 100 = the surface that sets the wheel's m_unk0x2ac to 5
	struct {
		unsigned short m_bit0 : 1;
		unsigned short m_bit1 : 1;
	} m_flags;                 // 0x12 bit 0: skid mark, bit 1: dust
};

// The same record built on the stack, with the colour initialised by its constructor.
struct sWheelImpulse {
	sWheelImpulse() : m_unk0x00(1.0f), m_unk0x04(0), m_unk0x08(0), m_colour(0, 0, 0, 0), m_type(0)
	{
		m_flags.m_bit0 = 0;
		m_flags.m_bit1 = 1;
	}

	float m_unk0x00;
	int m_unk0x04;
	int m_unk0x08;
	sWheelColour m_colour;
	short m_type;
	struct {
		unsigned short m_bit0 : 1;
		unsigned short m_bit1 : 1;
	} m_flags;
};

// The skid-mark / dust trail state of one wheel (0x18 bytes, at +0x2b0): two handles into the effects
// manager's trail lists (-1 = none) and the tuning values.
// SIZE 0x18
struct sWheelEffect {
	sWheelEffect(float p_a, float p_b, float p_c, float p_d); // 0x44c2d0
	float FUN_0044c300(float p_speed);                        // speed -> 0..1 fade
	void FUN_0044c340(sVec3* p_pos, sVec3* p_dir, unsigned char* p_colour, float p_speed); // skid mark
	void FUN_0044c4b0();                                       // end the skid mark
	void FUN_0044c4d0();                                       // end the dust trail
	void FUN_0044c4f0(sVec3* p_pos, sVec3* p_dir);             // dust trail

	int m_unk0x00;     // 0x00 skid mark handle
	int m_unk0x04;     // 0x04 dust trail handle
	float m_unk0x08;   // 0x08
	float m_unk0x0c;   // 0x0c
	float m_unk0x10;   // 0x10 lower speed
	float m_unk0x14;   // 0x14 upper speed
};

// The spark spawner at 0x5430f8 (minifig.h calls it as cUnk0x5430f8): here the arguments are the
// point, the strength and an 8-byte colour (the four colour bytes and the surface's amount).
struct sWheelSparkColour {
	sWheelSparkColour(const unsigned char* p_bytes, float p_amount)
	{
		m_bytes[2] = p_bytes[0];
		m_bytes[1] = p_bytes[1];
		m_bytes[0] = p_bytes[2];
		m_bytes[3] = p_bytes[3];
		m_amount = p_amount;
	}

	unsigned char m_bytes[4];
	float m_amount;
};

class cWheelSparkView {
public:
	void FUN_004403f0(const sVec3* p_pos, float p_strength, sWheelSparkColour p_colour);
};

// The 0x18c constraint part's vtable in a cLegoWheel (slot 0 = the thunk 0x44ca40 to the wheel's destructor).
// VTABLE: LEGORACERS2 0x531a34
class cLegoWheelLink {
public:
	virtual ~cLegoWheelLink() {}
};

// SIZE 0x2c8
// VTABLE: LEGORACERS2 0x531a88 cObject
// VTABLE: LEGORACERS2 0x531a38 cMobileBody
class cLegoWheel : public cWheel {
public:
	cLegoWheel(sObjectDesc* p_desc); // 0x44b2f0, out of line

	virtual void FUN_004a3010(int p_pos, int p_rot);  // slot 1: 0x44bde0
	virtual void FUN_004a2f10();                      // slot 4: 0x44bdc0
	virtual int VTable0x20();                         // slot 8: 0x44b3d0 (+ thunk 0x44ca10 for cMobileBody slot 0x2c)
	virtual int VTable0x24();                         // slot 9: 0x44c050 (+ thunk 0x44ca20 for slot 0x30)
	virtual void VTable0x3c(const sName24* p_name, void* p_data); // slot 15: 0x44c100
	virtual int VTable0x50();                         // slot 20: 0x44b350
	virtual void VTable0x10(int p_contact_arg);       // cMobileBody slot 0x10: 0x44c630 (dust when a wheel hits)
	virtual int VTable0x34(sContact* p_contact);      // cMobileBody slot 0x34: 0x44c040
	virtual void VTable0x38(int p_contact);           // cMobileBody slot 0x38: 0x44bf50

	void FUN_0044c750(float p_compression, float p_torque); // rolling / suspension position

	float FUN_inline_Slip() { return m_unk0x260; }
	sVec3& FUN_inline_Vec0xd4() { return *(sVec3*) ((char*) this + 0xd4); }

	sVec3 m_unk0x294;      // 0x294
	sVec3 m_unk0x2a0;      // 0x2a0
	int m_unk0x2ac;        // 0x2ac frames left of the "special surface" state
	sWheelEffect m_unk0x2b0; // 0x2b0
};

#endif // LEGOWHEEL_H
