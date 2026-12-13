#ifndef CONSTRAINT_H
#define CONSTRAINT_H

#include "objectlist.h"

#include "maths.h"

// A rigid body (the physical part of a mobile object, a cAtomPhysics subclass) as the constraint code
// uses it. Slots and fields are named by offset; the meanings are guesses from the maths.
class cUnk0x54RigidView {
public:
	virtual int IsMobile(int);              // nonzero: the body moves (is simulated)
	virtual void GetPhysicsGroup();
	virtual void CanBePutToSleep();
	virtual void GetSurfacePropsAtPos();
	virtual void CollisionEffectCallBack();
	virtual Vector* GetPos();              // position
	virtual Matrix* GetMatrix();          // orientation
	virtual Quaternion* GetRot();             // rotation
	virtual void SetPos();
	virtual void SetRot();
	virtual cUnk0x54RigidView* GetpParentPhysics(); // body this one is attached to, or 0

	// Bits 1 and 4 of the owner's flags: the body is frozen (not integrated).
	bool FUN_inline_IsFrozen()
	{
		cObjectControl& flags = m_owner->m_flags; // UNSURE-REF: reference local reproduces original order; author intent unverified
		return ((flags.FUN_inline_Bits() >> 3) & 2) | (flags.FUN_inline_Bits() & 2);
	}

	cObject* m_owner;          // 0x04
	char m_unk0x08[0x98];      // 0x08
	unsigned char m_unk0xa0;   // 0xa0 set to 1 to wake the body?
	char m_unk0xa1[0x13];      // 0xa1
	Vector m_unk0xb4;           // 0xb4 angular momentum?
	Vector m_unk0xc0;           // 0xc0 linear velocity
	Vector m_unk0xcc;           // 0xcc angular velocity
	Matrix m_unk0xd8;       // 0xd8 world inverse inertia tensor
	Vector m_unk0xfc;           // 0xfc accumulated force (impulse)
	Vector m_unk0x108;          // 0x108 accumulated torque
	char m_unk0x114[0x10];     // 0x114
	float m_unk0x124;          // 0x124 inverse mass
};

// m = diag(d)
inline void FUN_inline_SetDiagonal(Matrix* p_m, float p_d)
{
	for (unsigned int i = 0; i < 3; i++) {
		for (unsigned int j = 0; j < 3; j++) {
			if (i == j) {
				p_m->m_m[i][j] = p_d;
			}
			else {
				p_m->m_m[i][j] = 0.0f;
			}
		}
	}
}

// A body and a point on it, as passed to cMaterialPoint::InitialiseWR.
struct sUnk0x4cdd70Attach {
	cUnk0x54RigidView* m_body; // 0x00
	Vector m_point;             // 0x04
};

// One end of a two-body constraint, 0x2c bytes (functions 0x4cdd70 - 0x4ce3a0). The name is
// unknown; it is named after its first function.
struct cMaterialPoint {
	cMaterialPoint() : m_body(0), m_local(0, 0, 0), m_static(1) {}

	void InitialiseWR(sUnk0x4cdd70Attach* p_attach, int p_static); // set
	void Initialise(sUnk0x4cdd70Attach* p_attach);               // set, world point if static
	void GetWorldPos(Vector& p_out);                                     // world position of the point
	void CacheWorldRelPos();                                                 // update m_unk0x1c
	void GetWorldVel(Vector& p_out);                                     // velocity of the point
	void CacheAccelVec();                                                 // update m_unk0x10
	void GetWorldAcceleration(Vector& p_out);                                     // acceleration of the point
	void GetEffectiveInvMassMatrix(Matrix& p_out);                                 // inverse effective mass

	cUnk0x54RigidView* m_body; // 0x00
	Vector m_local;         // 0x04 point in body space (world space when m_static)
	Vector m_unk0x10;           // 0x10 velocity-dependent acceleration of the point PS2? WorldAcceleration
	Vector m_unk0x1c;           // 0x1c point relative to the body, in world orientation
	int m_static;              // 0x28 the body does not move
};

// Description handed to cPassiveForceObject::SetupContactPoints: two points and the bodies they are on.
struct sUnk0x4cdb00Desc {
	Vector m_point0;                // 0x00
	char m_unk0x0c[0x1c];          // 0x0c
	cUnk0x54RigidView* m_body[2];  // 0x28
	char m_unk0x30[0x0c];          // 0x30
	Vector m_point1;                // 0x3c
};

// A constraint between two bodies (functions 0x4cd7c0 - 0x4cdbff), 0x68
// bytes; the second base of cWheel (at +0x18c). Its vtable (0x531adc) has only the destructor
// (0x44b3b0, in the game code). Name: PS2 cPassiveForceObject (Base Force Objects.cpp; ctor, ApplyForce, SetupContactPoints).
// SIZE 0x68
// VTABLE: LEGORACERS2 0x531adc
class cPassiveForceObject {
public:
	cPassiveForceObject();
	virtual ~cPassiveForceObject() {}

	int ForceObjectIsSleeping();                   // both ends fixed or frozen
	void GetWorldPositionDiff(Vector& p_out);      // separation of the two points
	void GetWorldVelocityDiff(Vector& p_out);      // relative velocity
	void ApplyForce(int p_reverse);     // apply m_force as an impulse
	void SetupContactPoints(sUnk0x4cdb00Desc* p_desc);

	static const float m_MaxContactDepth;       // 0x5368d8
	static const float m_MaxContactNormalSpeed; // 0x5368dc

	cMaterialPoint m_ends[2]; // 0x04
	Vector m_force;      // 0x5c force applied as an impulse by ApplyForce
};

// The constraint with a cached effective mass (functions 0x4cdc10 - 0x4cdd50; name: PS2
// cReactiveForceObject): the intermediate class whose vtable 0x5368e0 (only the destructor, like
// 0x531adc) the force list's initialiser stores between the base's and cForceContact's. The flag
// at 0xbc is this class's: its zero store comes before this vtable store (init-list members precede
// the vptr store in VC6 constructors).
// VTABLE: LEGORACERS2 0x5368e0
class cReactiveForceObject : public cPassiveForceObject {
public:
	cReactiveForceObject() : m_unk0xbc(0) {}

	void GetWorldAccelDiff(Vector& p_out);      // relative acceleration
	void GetWorldForceToProduceAccelerationInDirection(Vector& p_out, const Vector& p_target, const Vector& p_dir);
	void CacheMassMatrix(int p_invert);      // build the effective mass matrix

	Matrix m_unk0x68;  // 0x68 PS2? WorldForceToProduceAccelerationInDirection
	Matrix m_unk0x8c;  // 0x8c inverse of m_unk0x68
	char m_unk0xb0[0x0c]; // 0xb0
	int m_unk0xbc;        // 0xbc set to 1 by PreparePhysics
	int GetWorldForceToProduceAcceleration(Vector&, Vector&); // PS2 (no PC body; return type assumed)
};

#endif // CONSTRAINT_H
