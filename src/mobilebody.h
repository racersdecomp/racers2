#ifndef MOBILEBODY_H
#define MOBILEBODY_H

#include "objectlist.h"

struct sSurface;

// The physical body of moving objects (cGeneralMobile, cCamera ...): a rigid body with mass,
// momentum, velocity and an inverse inertia tensor. Its own functions are in mobilebody.cpp
// (unit 0x4a5e60 - 0x4a7230); the virtual slots at 0x42f190 - 0x42f350 are in the camera /
// general mobile units.

// Description passed to the constructor of cMobilePhysics (0x4a6070).
// SIZE 0x38
struct sUnk0x535398Desc {
	sUnk0x535398Desc() {}
	sUnk0x535398Desc(const sPlacementDesc& p_placement, float p_a, const Vector& p_b)
	{
		m_placement = p_placement;
		m_unk0x28 = p_a;
		m_unk0x2c = p_b;
	}

	sPlacementDesc m_placement; // 0x00
	float m_unk0x28;            // 0x28
	Vector m_unk0x2c;            // 0x2c
};

// Physical body derived from cUnk0x54 (constructor 0x4a6070, vtable 0x535398, 0x128 bytes): the
// constructor inlines cUnk0x54's (stores 0x531c3c, then 0x535398), and the derived vtables keep
// cUnk0x54's slot 0x0c (0x4a6460). The inline functions are the copies at 0x42f190 - 0x42f350,
// which the camera constructor inlines. cObject::m_unk0x54 of other objects points at bodies like
// this one. A body can be attached to a parent body (m_unk0xa4, set by cUnk0x54::FUN_004a6bb0):
// then it has no motion of its own, its position / rotation are relative to the parent and
// GetPos / GetMatrix / GetRot compute the world values into function statics.
// SIZE 0x128
// VTABLE: LEGORACERS2 0x535398
class cMobilePhysics : public cUnk0x54 {
public:
	cMobilePhysics(cObject* p_owner, sUnk0x535398Desc* p_desc); // 0x4a6070

	virtual int VTable0x00(int p_a);                 // 0x00: 0x42f210
	virtual int VTable0x04();                        // 0x04: 0x42f230
	// FUNCTION: LEGORACERS2 0x42f2b0
	virtual Vector* GetPos()                          // 0x14: 0x42f2b0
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
		return GetAttachedMat();
	}
	// FUNCTION: LEGORACERS2 0x42f2f0
	virtual Quaternion* GetRot()                          // 0x1c: 0x42f2f0
	{
		if (!m_unk0xa4) {
			return &m_rot;
		}
		return GetAttachedQ();
	}
	// FUNCTION: LEGORACERS2 0x42f310
	virtual void SetPos(const Vector* p_pos)          // 0x20: 0x42f310
	{
		if (!m_unk0xa4) {
			m_pos = *p_pos;
		}
		else {
			SetAttachedPos(p_pos);
		}
	}
	// FUNCTION: LEGORACERS2 0x42f350
	virtual void SetRot(const Quaternion* p_rot)          // 0x24: 0x42f350
	{
		if (!m_unk0xa4) {
			m_rot = *p_rot;
			m_matrix.FUN_004a4d30(&m_rot);
		}
		else {
			FUN_004a7130(p_rot);
		}
	}
	// Inline: the original's slot is 0x496120, the folded copy of `return m_unk0xa4` shared with
	// cGameManager::FUN_00496120 (bonuspickup.cpp).
	// FUNCTION: LEGORACERS2 0x496120 FOLDED
	virtual int VTable0x28() { return (int) m_unk0xa4; } // 0x28: 0x496120, the parent body
	// FUNCTION: LEGORACERS2 0x42f190
	virtual void FUN_0042f190()                      // 0x40: 0x42f190, store the current state
	{
		m_unk0x5c = *GetPos();
		m_unk0x68 = *GetRot();
	}
	virtual int VTable0x44(Vector* p_pos, Quaternion* p_rot); // 0x44: 0x42f1d0
	virtual ~cMobilePhysics() {}                       // 0x48
	virtual void VTable0x4c();                       // 0x4c: 0x42f240

	void InitMobilePhysics(cObject* p_owner);   // reset the dynamic state, take position / rotation from the description
	void StoreCurrentInvI();                   // m_unk0xd8 = world inverse inertia from m_matrix and m_unk0x114
	void UpdateVelAndw();                   // derive velocities from the momenta, clamp the speeds
	int StandardPreparePhysics();                    // collect gravity (and clear forces when fixed); returns 0
	void FUN_004a6710();                   // sleep test
	int StandardUpdatePhysics();                    // integrate one step; returns 1 if the body moved
	void GetOffsetFromParentVelWS(const Vector* p_rel, Vector* p_out); // velocity of the point p_rel (in this body's frame) of the parent
	Vector* FUN_004a6e00();                 // world position of an attached body (static result)
	sMatrix33* GetAttachedMat();             // world matrix of an attached body (static result)
	Quaternion* GetAttachedQ();                 // world rotation of an attached body (static result)
	void SetAttachedPos(const Vector* p_pos); // set the position of an attached body
	void FUN_004a7130(const Quaternion* p_rot); // set the rotation of an attached body

	// The body itself. Called on an object that derives from cMobilePhysics, it adjusts `this` without the null
	// check a pointer conversion gets.
	cMobilePhysics* FUN_inline_MobileBody() { return this; }
	Vector& FUN_inline_GetVel() { return m_unk0xfc; } // cMobilePhysics::GetVel (PS2 inline)
	Vector* FUN_inline_GetPos() { return !m_unk0xa4 ? &m_pos : FUN_004a6e00(); }
	Quaternion* FUN_inline_GetRot() { return !m_unk0xa4 ? &m_rot : GetAttachedQ(); }

	Vector m_unk0x5c;                    // 0x5c position stored by VTable0x40
	Quaternion m_unk0x68;                    // 0x68 rotation stored by VTable0x40
	sUnk0x535398Desc* m_unk0x78;        // 0x78 the description
	Vector m_unk0x7c;                    // 0x7c position relative to the parent
	Quaternion m_unk0x88;                    // 0x88 rotation relative to the parent
	int m_unk0x98;                      // 0x98 previous parent id
	int m_unk0x9c;                      // 0x9c id (object counter / parent's id)
	unsigned char m_unk0xa0;            // 0xa0
	unsigned char m_unk0xa1;            // 0xa1
	cMobilePhysics* m_unk0xa4;             // 0xa4 parent body
	Vector m_unk0xa8;                    // 0xa8 linear momentum
	Vector m_unk0xb4;                    // 0xb4 angular momentum
	Vector m_unk0xc0;                    // 0xc0 velocity
	Vector m_unk0xcc;                    // 0xcc angular velocity
	sMatrix33 m_unk0xd8;                // 0xd8 world inverse inertia tensor
	Vector m_unk0xfc;                    // 0xfc force
	Vector m_unk0x108;                   // 0x108 torque
	Vector m_unk0x114;                   // 0x114 inverse inertia (body frame diagonal)
	float m_unk0x120;                   // 0x120 mass
	float m_unk0x124;                   // 0x124 1 / mass
};

// cMobilePhysics slot 0x0c as the contact code calls it: (hidden result pointer, p_a, p_b), i.e.
// VTable0x0c's sSurface return written to p_out.
class cMobileBodySurfaceView {
public:
	virtual void VTable0x00();
	virtual void VTable0x04();
	virtual void VTable0x08();
	virtual void VTable0x0c(int p_out, int p_a, int p_b);
};

#endif // MOBILEBODY_H
