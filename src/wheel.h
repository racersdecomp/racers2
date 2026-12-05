#ifndef WHEEL_H
#define WHEEL_H

#include "car.h"
#include "collisiongrid.h"
#include "constraint.h"
#include "objectfactory.h"
#include "vec3init.h"

// Unit 0x4cc800 - 0x4cd7a0: cWheel (factory name "cWheel", g_wheelFactory at 0x67b690). A wheel of a
// cCar: a cUnk0x5308d0 whose parent object (m_parent, +0x40) is the car. It is held to the ground
// by a two-body constraint (the 0x68-byte cPassiveForceObject second base at +0x18c, vtable
// 0x536810) and applies the suspension / friction impulses itself.

// Placement new (the runtime has no <new>); no longer used by the wheel (the constraint is a base).
#if !defined(_NEW_) && !defined(_INC_NEW)
inline void* operator new(size_t, void* p_where)
{
	return p_where;
}
inline void operator delete(void*, void*) {}
#endif

extern unsigned int g_unk0x549bb8; // frame counter

// Parameters of a cWheel description at 0xf0 (read as raw dwords by the constructor).
struct sWheelParams {
	float m_unk0xf0;           // 0xf0 -> 0x1f8
	float m_unk0xf4;           // 0xf4 -> 0x1fc
	float m_unk0xf8;           // 0xf8 -> 0x200
	Vector m_unk0xfc;           // 0xfc -> 0x204 axis in the car's frame
	Vector m_unk0x108;          // 0x108 -> 0x210
	float m_unk0x114;          // 0x114 -> 0x21c
	float m_unk0x118;          // 0x118 -> 0x220 (negated)
	float m_unk0x11c;          // 0x11c -> 0x224 (negated)
	float m_unk0x120;          // 0x120 -> 0x228
	float m_unk0x124;          // 0x124 -> 0x234
	float m_unk0x128;          // 0x128 -> 0x22c
	float m_unk0x12c;          // 0x12c -> 0x230
	unsigned int m_unk0x130;   // 0x130 -> 0x238 flags
};

struct sWheelDesc : public sGeneralMobileDesc {
	sWheelParams m_unk0xf0; // 0xf0 (PS2 sInitWheel)
	sWheelParams* FUN_inline_Params() { return &m_unk0xf0; }
};

// SIZE 0x294
// VTABLE: LEGORACERS2 0x536864 cObject
// VTABLE: LEGORACERS2 0x536814 cMobilePhysics
// VTABLE: LEGORACERS2 0x536810
class cWheel : public cUnk0x5308d0, public cPassiveForceObject {
public:
	cWheel(sWheelDesc* p_desc); // 0x4cc820, out of line

	// FUNCTION: LEGORACERS2 0x403920 FOLDED
	virtual int VTable0x14() { return 1; } // 0x403920
	// FUNCTION: LEGORACERS2 0x403910 FOLDED
	virtual int Body0x08() { return 0; }   // cMobilePhysics slot 0x08 (0x403910)
	virtual void VTable0x08();             // 0x4cca10: remember the parent and its offset
	virtual void VTable0x0c();             // 0x4cca40: forget the parent
	virtual void InitialiseObject();           // 0x4cc940
	virtual int VTable0x20();              // 0x4ccc40 (+ thunk 0x4cd780 for cMobilePhysics slot 0x2c)
	virtual int VTable0x24();              // 0x4ccb10 (+ thunk 0x4cd790 for cMobilePhysics slot 0x30)
	virtual int VTable0x34(sContact* p_contact); // 0x4cca60, cMobilePhysics slot 0x34
	virtual void StoreSpecialContact(int p_contact);      // VTable0x38: 0x4cca80, cMobilePhysics slot 0x38
	virtual void VTable0x4c();                   // 0x4cd6a0, cMobilePhysics slot 0x4c
	virtual int VTable0x50();                    // 0x4cc930 size getter

	cMobilePhysics& FUN_inline_Body() { return *(cMobilePhysics*) ((char*) this + 0x58); } // no null check, as in the original
	cCar* FUN_004cca50(); // the car (m_parent)
	void GetWheelDirection(Quaternion* p_out, int p_relative);
	void MoveTheWheel(float p_compression, float p_torque);

	// The constraint part at 0x18c (the second base, 0x68 bytes: vtable, two ends, the impulse m_unk0x5c).
	cPassiveForceObject* FUN_inline_Link() { return (cPassiveForceObject*) ((char*) this + 0x18c); } // no null check, as in the original

	cObject* m_unk0x1f4;        // 0x1f4 the object the wheel is attached to
	float m_unk0x1f8;           // 0x1f8
	float m_unk0x1fc;           // 0x1fc
	float m_unk0x200;           // 0x200
	Vector m_unk0x204;           // 0x204 axis (car frame)
	Vector m_unk0x210;           // 0x210
	float m_unk0x21c;           // 0x21c
	float m_unk0x220;           // 0x220 spring (negated desc value)
	float m_unk0x224;           // 0x224 damper (negated desc value)
	float m_unk0x228;           // 0x228
	float m_unk0x22c;           // 0x22c friction
	float m_unk0x230;           // 0x230
	float m_unk0x234;           // 0x234
	unsigned int m_unk0x238;    // 0x238 flags (a car bit set in cCar::m_unk0x1b4 while touching)
	unsigned int m_unk0x23c;    // 0x23c frame of the last contact
	Vector m_unk0x240;           // 0x240 contact normal
	char m_unk0x24c[0x258 - 0x24c]; // 0x24c
	float m_unk0x258;           // 0x258 (contact + 0x24)
	float m_unk0x25c;           // 0x25c rotation angle
	float m_unk0x260;           // 0x260 rotation speed
	float m_unk0x264;           // 0x264 smoothed compression
	Vector m_unk0x268;           // 0x268 attachment point
	int m_unk0x274;             // 0x274 in contact
	int m_unk0x278;             // 0x278 frames in this state
	cWheel* m_unk0x27c;         // 0x27c
	cObject* m_unk0x280;        // 0x280 object touched
	float m_unk0x284;           // 0x284 slip speed
	Vector m_unk0x288;           // 0x288
};

// VTABLE: LEGORACERS2 0x5368bc
class cRegisterWheel : public cObjectFactory {
public:
	cRegisterWheel(const char* p_name) : cObjectFactory(p_name) {}

	// FUNCTION: LEGORACERS2 0x4cd750
	cObject* MakeGameObj(int p_unused, sObjectDesc* p_desc) { return new cWheel((sWheelDesc*) p_desc); }
};

#endif // WHEEL_H
