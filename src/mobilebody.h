#ifndef MOBILEBODY_H
#define MOBILEBODY_H

#include "objectlist.h"

struct sSurface;

// The physical body of moving objects (cGeneralMobile, cCamera ...): a rigid body with mass,
// momentum, velocity and an inverse inertia tensor. Its own functions are in mobilebody.cpp
// (unit 0x4a5e60 - 0x4a7230); the virtual slots at 0x42f190 - 0x42f350 are in the camera /
// general mobile units.

// Description passed to the constructor of cMobileBody (0x4a6070).
// SIZE 0x38
struct sUnk0x535398Desc {
	sUnk0x535398Desc() {}
	sUnk0x535398Desc(const sPlacementDesc& p_placement, float p_a, const sVec3& p_b)
	{
		m_placement = p_placement;
		m_unk0x28 = p_a;
		m_unk0x2c = p_b;
	}

	sPlacementDesc m_placement; // 0x00
	float m_unk0x28;            // 0x28
	sVec3 m_unk0x2c;            // 0x2c
};

// Physical body derived from cUnk0x54 (constructor 0x4a6070, vtable 0x535398, 0x128 bytes).
// Declared independently of cUnk0x54 because the stubs.h declaration of cUnk0x54 does not have the
// right signatures (slots 5 - 9 return / take pointers, slot 18 is the virtual destructor). The
// inline functions are the copies at 0x42f190 - 0x42f350, which the camera constructor inlines.
// cObject::m_unk0x54 of other objects points at bodies like this one. A body can be attached to
// a parent body (m_unk0xa4, set by cUnk0x54::FUN_004a6bb0): then it has no motion of its own, its
// position / rotation are relative to the parent and GetPos / GetMatrix / GetRot compute the
// world values into function statics.
// SIZE 0x128
class cMobileBody {
public:
	cMobileBody(cObject* p_owner, sUnk0x535398Desc* p_desc); // 0x4a6070

	virtual int VTable0x00(int p_a);                 // 0x00: 0x42f210
	virtual int VTable0x04();                        // 0x04: 0x42f230
	// FUNCTION: LEGORACERS2 0x403920 FOLDED
	virtual int Body0x08() { return 1; }             // 0x08: 0x403920 (named apart from cObject::VTable0x08 so a subclass can override only one)
	// Callers (0x4402b0, 0x445990, 0x44b3d0, 0x451640) pass (out buffer, const sVec3* point, 1.0f);
	// the base version ignores both arguments. Hidden out pointer first, ret 0xc, eax not used.
	virtual sSurface VTable0x0c(int p_a, int p_b);   // 0x0c: 0x4a6460, returns a copy of the surface m_unk0x58
	// FUNCTION: LEGORACERS2 0x403930 FOLDED
	virtual void VTable0x10(int p_a) {}             // 0x10: 0x403930
	// FUNCTION: LEGORACERS2 0x42f2b0
	virtual sVec3* GetPos()                          // 0x14: 0x42f2b0
	{
		if (!m_unk0xa4) {
			return &m_pos;
		}
		return FUN_004a6e00();
	}
	// FUNCTION: LEGORACERS2 0x42f2d0
	virtual sMatrix33* GetMatrix()                   // 0x18: 0x42f2d0
	{
		if (!m_unk0xa4) {
			return &m_matrix;
		}
		return FUN_004a6ff0();
	}
	// FUNCTION: LEGORACERS2 0x42f2f0
	virtual sQuat* GetRot()                          // 0x1c: 0x42f2f0
	{
		if (!m_unk0xa4) {
			return &m_rot;
		}
		return FUN_004a7040();
	}
	// FUNCTION: LEGORACERS2 0x42f310
	virtual void SetPos(const sVec3* p_pos)          // 0x20: 0x42f310
	{
		if (!m_unk0xa4) {
			m_pos = *p_pos;
		}
		else {
			FUN_004a70c0(p_pos);
		}
	}
	// FUNCTION: LEGORACERS2 0x42f350
	virtual void SetRot(const sQuat* p_rot)          // 0x24: 0x42f350
	{
		if (!m_unk0xa4) {
			m_rot = *p_rot;
			m_matrix.FUN_004a4d30(&m_rot);
		}
		else {
			FUN_004a7130(p_rot);
		}
	}
	virtual int VTable0x28();                        // 0x28: 0x496120, returns the body to take the angular velocity from (this)
	// Same name as cObject's slot 8 so that one override (cCamera::VTable0x20) covers both.
	virtual int VTable0x20();                        // 0x2c: 0x403910
	// Same name as cObject's slot 9 (cGeneralMobile overrides both with one function).
	virtual int VTable0x24();                        // 0x30: 0x403910
	// FUNCTION: LEGORACERS2 0x403900 FOLDED
	virtual int VTable0x34(struct sContact* p_contact) { return 0; } // 0x34: 0x403900, collision response (collisiongrid.h)
	// FUNCTION: LEGORACERS2 0x403930 FOLDED
	virtual void VTable0x38(int p_a) {}             // 0x38: 0x403930
	// FUNCTION: LEGORACERS2 0x4038e0 FOLDED
	virtual void Body0x3c(int p_a, int p_b) {}       // 0x3c: 0x4038e0 (named apart from cObject::VTable0x3c so a subclass can override only one)
	// FUNCTION: LEGORACERS2 0x42f190
	virtual void FUN_0042f190()                      // 0x40: 0x42f190, store the current state
	{
		m_unk0x5c = *GetPos();
		m_unk0x68 = *GetRot();
	}
	virtual int VTable0x44(sVec3* p_pos, sQuat* p_rot); // 0x44: 0x42f1d0
	virtual ~cMobileBody() {}                       // 0x48
	virtual void VTable0x4c();                       // 0x4c: 0x42f240

	void FUN_004a61d0(cObject* p_owner);   // reset the dynamic state, take position / rotation from the description
	void FUN_004a6480();                   // m_unk0xd8 = world inverse inertia from m_matrix and m_unk0x114
	void FUN_004a64c0();                   // derive velocities from the momenta, clamp the speeds
	int FUN_004a6620();                    // collect gravity (and clear forces when fixed); returns 0
	void FUN_004a6710();                   // sleep test
	int FUN_004a67b0();                    // integrate one step; returns 1 if the body moved
	void FUN_004a6f00(const sVec3* p_rel, sVec3* p_out); // velocity of the point p_rel (in this body's frame) of the parent
	sVec3* FUN_004a6e00();                 // world position of an attached body (static result)
	sMatrix33* FUN_004a6ff0();             // world matrix of an attached body (static result)
	sQuat* FUN_004a7040();                 // world rotation of an attached body (static result)
	void FUN_004a70c0(const sVec3* p_pos); // set the position of an attached body
	void FUN_004a7130(const sQuat* p_rot); // set the rotation of an attached body

	// The body itself. Called on an object that derives from cMobileBody, it adjusts `this` without the null
	// check a pointer conversion gets.
	cMobileBody* FUN_inline_MobileBody() { return this; }
	sVec3* FUN_inline_GetPos() { return !m_unk0xa4 ? &m_pos : FUN_004a6e00(); }
	sQuat* FUN_inline_GetRot() { return !m_unk0xa4 ? &m_rot : FUN_004a7040(); }

	cObject* m_owner;                   // 0x04
	int m_unk0x08;                      // 0x08
	union {
		unsigned int m_unk0x0c;         // 0x0c bit 0: fixed (infinite mass), bit 1: may fall asleep
		sUnk0x54Flags m_unk0x0cBits;    // 0x0c the same bits as bit fields
	};
	sQuat m_rot;                        // 0x10
	sVec3 m_pos;                        // 0x20
	sMatrix33 m_matrix;                 // 0x2c
	float m_unk0x50;                    // 0x50
	float m_unk0x54;                    // 0x54
	float m_unk0x58;                    // 0x58 surface index (read as an int)
	sVec3 m_unk0x5c;                    // 0x5c position stored by VTable0x40
	sQuat m_unk0x68;                    // 0x68 rotation stored by VTable0x40
	sUnk0x535398Desc* m_unk0x78;        // 0x78 the description
	sVec3 m_unk0x7c;                    // 0x7c position relative to the parent
	sQuat m_unk0x88;                    // 0x88 rotation relative to the parent
	int m_unk0x98;                      // 0x98 previous parent id
	int m_unk0x9c;                      // 0x9c id (object counter / parent's id)
	unsigned char m_unk0xa0;            // 0xa0
	unsigned char m_unk0xa1;            // 0xa1
	cMobileBody* m_unk0xa4;             // 0xa4 parent body
	sVec3 m_unk0xa8;                    // 0xa8 linear momentum
	sVec3 m_unk0xb4;                    // 0xb4 angular momentum
	sVec3 m_unk0xc0;                    // 0xc0 velocity
	sVec3 m_unk0xcc;                    // 0xcc angular velocity
	sMatrix33 m_unk0xd8;                // 0xd8 world inverse inertia tensor
	sVec3 m_unk0xfc;                    // 0xfc force
	sVec3 m_unk0x108;                   // 0x108 torque
	sVec3 m_unk0x114;                   // 0x114 inverse inertia (body frame diagonal)
	float m_unk0x120;                   // 0x120 mass
	float m_unk0x124;                   // 0x124 1 / mass
};

// cMobileBody slot 0x0c as the contact code calls it: (hidden result pointer, p_a, p_b), i.e.
// VTable0x0c's sSurface return written to p_out.
class cMobileBodySurfaceView {
public:
	virtual void VTable0x00();
	virtual void VTable0x04();
	virtual void VTable0x08();
	virtual void VTable0x0c(int p_out, int p_a, int p_b);
};

#endif // MOBILEBODY_H
