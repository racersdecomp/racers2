#ifndef MOBILEBODY_H
#define MOBILEBODY_H

#include "objectlist.h"
#include "maths.h"

struct sSurface;

// The physical body of moving objects (cGeneralMobile, cCamera ...): a rigid body with mass,
// momentum, velocity and an inverse inertia tensor. Its own functions are in mobilebody.cpp
// (unit 0x4a5e60 - 0x4a7230); the virtual slots at 0x42f190 - 0x42f350 are in the camera /
// general mobile units.

// Description passed to the constructor of cMobilePhysics (0x4a6070): PS2 sInitMobilePhysics, the physics
// part of a mobile description (description + 0x34, the argument of cMobilePhysics's constructor
// 0x4a6070); constructor sInitMobilePhysics(const sInitAtomPhysics&, float, const MatDiag&) (PS2 Weapon
// Slizer.cpp). The copy constructor is PS2 Lego Car.cpp. Inline.
// SIZE 0x38
struct sInitMobilePhysics {
	sInitMobilePhysics(const sInitAtomPhysics& p_initAtomPhys, float p_mass, const MatDiag& p_unitInvIBody)
		: m_placement(p_initAtomPhys), m_mass(p_mass), m_unitInvIBody(p_unitInvIBody)
	{
	}

	sInitAtomPhysics m_placement; // 0x00 InitAtomPhys
	float m_mass;                 // 0x28 Mass
	MatDiag m_unitInvIBody;       // 0x2c UnitInvIBody (the scale)
};

// Physical body derived from cUnk0x54 (constructor 0x4a6070, vtable 0x535398, 0x128 bytes): the
// constructor inlines cUnk0x54's (stores 0x531c3c, then 0x535398), and the derived vtables keep
// cUnk0x54's slot 0x0c (0x4a6460). The inline functions are the copies at 0x42f190 - 0x42f350,
// which the camera constructor inlines. cObject::m_unk0x54 of other objects points at bodies like
// this one. A body can be attached to a parent body (m_unk0xa4, set by cUnk0x54::LinkToParentPhysics):
// then it has no motion of its own, its position / rotation are relative to the parent and
// GetPos / GetMatrix / GetRot compute the world values into function statics.
// SIZE 0x128
// VTABLE: LEGORACERS2 0x535398
class cMobilePhysics : public cUnk0x54 {
public:
	cMobilePhysics(cObject* p_owner, sInitMobilePhysics* p_desc); // 0x4a6070

	// Tuning constants and the group counter (PS2 cMobilePhysics statics, Rigid Physics.cpp; mobilebody.cpp).
	static const float MaxPhysicsSpeed;
	static const float DefaultAccelDueToGravity;
	static const float m_SleepingMinVelSq;
	static const float m_DampingMinwSq;
	static const float m_SleepingMinwSq;
	static const int MobilePhysicsGroupValueMin;
	static const int MobilePhysicsGroupValueMax;
	static int MobilePhysicsGroupValue;
	static float MaxPhysicsAngSpeed;
	static float MaxPhysicsAngSpeedSq;
	static float MaxPhysicsSpeedSq;
	// The gravity (ChangeGravity sets both), the damping derived from it, the integration step and the next body's
	// physics group (PS2 statics, LR2.MAP).
	static float AccelDueToGravity;
	static float PhysicsDampingConst;
	static float DeltaTime;
	static int NextMobileGroup;
	static void ChangeGravity(float p_gravity);  // 0x4a6020 (cWorldProperties, bonus arctic, game flow)
	static void ResetPhysicsValues();            // 0x4a6190
	static void BumpMobilePhysicsValue();        // 0x4a61b0 (PS2 inline; PC out of line, called by InitMobilePhysics)

	// 0x14 - 0x24: inline, defined after the class (0x42f2b0 - 0x42f350)
	virtual Vector* GetPos();
	virtual Matrix* GetMatrix();
	virtual Quaternion* GetRot();
	virtual void SetPos(const Vector* p_pos);
	virtual void SetRot(const Quaternion* p_rot);
	// Inline: the original's slot is 0x496120, the folded copy of `return m_unk0xa4` shared with
	// cGameManager::FUN_00496120 (bonuspickup.cpp).
	// FUNCTION: LEGORACERS2 0x496120 FOLDED
	virtual int GetpParentPhysics() { return (int) m_unk0xa4; } // 0x28: 0x496120, the parent body
	// FUNCTION: LEGORACERS2 0x42f190
	virtual void StoreOldPQ()                      // 0x40: 0x42f190, store the current state
	{
		m_unk0x5c = *GetPos();
		m_unk0x68 = *GetRot();
	}
	// FUNCTION: LEGORACERS2 0x42f1d0
	virtual int GetOldPQ(Vector* p_pos, Quaternion* p_rot)
	{
		*p_pos = m_unk0x5c;
		*p_rot = m_unk0x68;
		return 1;
	}
	// FUNCTION: LEGORACERS2 0x42f210
	virtual int IsMobile(int p_a)
	{
		if (!p_a) {
			return 1;
		}
		return ~m_unk0x0c & 1;
	}
	// FUNCTION: LEGORACERS2 0x42f230
	virtual int GetPhysicsGroup()
	{
		return m_unk0x9c;
	}
	// FUNCTION: LEGORACERS2 0x42f240
	virtual void ZeroKineticEnergy()
	{
		Vector zero;
		zero.m_x = 0.0f;
		zero.m_y = 0.0f;
		zero.m_z = 0.0f;
		m_unk0xa8 = m_unk0xb4 = m_unk0xc0 = m_unk0xcc = zero;
	}
	virtual ~cMobilePhysics() {}                       // 0x48

	void InitMobilePhysics(cObject* p_owner);   // reset the dynamic state, take position / rotation from the description
	void StoreCurrentInvI();                   // m_unk0xd8 = world inverse inertia from m_matrix and m_unk0x114
	void UpdateVelAndw();                   // derive velocities from the momenta, clamp the speeds
	// Momentum from a velocity (momentum = velocity * mass), then the derived velocities. Inline: callers reach it
	// through the owner (`car->SetVelocity(v)`: this = owner + 0x58, no null check) [car2: 0x447e50, fxclients, tbweapon].
	void SetVelocity(const Vector& p_vel)
	{
		m_unk0xa8 = p_vel;
		m_unk0xa8 *= m_unk0x120;
		UpdateVelAndw();
	}
	int AttachedPreparePhysics();                    // attached body: nothing to do, returns 0 (PS2 name; folded `return 0` 0x473140)
	int StandardPreparePhysics();                    // collect gravity (and clear forces when fixed); returns 0
	void FUN_004a6710();                   // sleep test
	int AttachedUpdatePhysics();                    // attached body: nothing to do, returns 0 (PS2 name; folded `return 0` 0x473140)
	int StandardUpdatePhysics();                    // integrate one step; returns 1 if the body moved
	void GetOffsetFromParentVelWS(const Vector* p_rel, Vector* p_out); // velocity of the point p_rel (in this body's frame) of the parent
	Vector* GetAttachedPos();                 // world position of an attached body (static result)
	Matrix* GetAttachedMat();             // world matrix of an attached body (static result)
	Quaternion* GetAttachedQ();                 // world rotation of an attached body (static result)
	void SetAttachedPos(const Vector* p_pos); // set the position of an attached body
	void SetAttachedQ(const Quaternion* p_rot); // set the rotation of an attached body

	// The body itself. Called on an object that derives from cMobilePhysics, it adjusts `this` without the null
	// check a pointer conversion gets.
	cMobilePhysics* FUN_inline_MobileBody() { return this; }
	Vector& FUN_inline_GetForce() { return m_unk0xfc; } // the force accumulator (no PS2 name; was mislabelled GetVel)
	// cMobilePhysics::GetVel (PS2 inline, out-of-line copy kept only in Minifigs.cpp: `return this + 0xc0`) [car3: 0x444a00]
	Vector& GetVel() { return m_unk0xc0; }
	Vector* FUN_inline_GetPos() { return !m_unk0xa4 ? &m_pos : GetAttachedPos(); }
	Quaternion* FUN_inline_GetRot() { return !m_unk0xa4 ? &m_rot : GetAttachedQ(); }

	Vector m_unk0x5c;                    // 0x5c position stored by VTable0x40
	Quaternion m_unk0x68;                    // 0x68 rotation stored by VTable0x40
	sInitMobilePhysics* m_unk0x78;        // 0x78 the description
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
	Matrix m_unk0xd8;                // 0xd8 world inverse inertia tensor
	Vector m_unk0xfc;                    // 0xfc force
	Vector m_unk0x108;                   // 0x108 torque
	Vector m_unk0x114;                   // 0x114 inverse inertia (body frame diagonal)
	float m_unk0x120;                   // 0x120 mass
	float m_unk0x124;                   // 0x124 1 / mass
};

// The slots 0x14 - 0x24 are inline but defined after the class: the original emits them after the in-class
// bodies (0x42f190, 0x42f1d0, 0x42f210, 0x42f230, 0x42f240) in hud's flush, and the camera constructor
// expands them.
// FUNCTION: LEGORACERS2 0x42f2b0
inline Vector* cMobilePhysics::GetPos()
{
	if (!m_unk0xa4) {
		return &m_pos;
	}
	return GetAttachedPos();
}

// FUNCTION: LEGORACERS2 0x42f2d0
inline Matrix* cMobilePhysics::GetMatrix()
{
	if (!m_unk0xa4) {
		return &m_matrix;
	}
	return GetAttachedMat();
}

// FUNCTION: LEGORACERS2 0x42f2f0
inline Quaternion* cMobilePhysics::GetRot()
{
	if (!m_unk0xa4) {
		return &m_rot;
	}
	return GetAttachedQ();
}

// FUNCTION: LEGORACERS2 0x42f310
inline void cMobilePhysics::SetPos(const Vector* p_pos)
{
	if (!m_unk0xa4) {
		m_pos = *p_pos;
	}
	else {
		SetAttachedPos(p_pos);
	}
}

// FUNCTION: LEGORACERS2 0x42f350
inline void cMobilePhysics::SetRot(const Quaternion* p_rot)
{
	if (!m_unk0xa4) {
		m_rot = *p_rot;
		m_matrix.FUN_004a4d30(&m_rot);
	}
	else {
		SetAttachedQ(p_rot);
	}
}

// The body of a mobile object: its second base, 0x58 into the object (cGeneralMobile, cCamera). Takes a void*
// because several callers only know the object through a placeholder type.
inline cMobilePhysics* FUN_inline_BodyOf(void* p_object)
{
	return (cMobilePhysics*) ((char*) p_object + 0x58);
}

#endif // MOBILEBODY_H
