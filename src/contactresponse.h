#ifndef CONTACTRESPONSE_H
#define CONTACTRESPONSE_H

#include "maths.h"

// Collision response helpers (unit 0x4fc030 - 0x4fc750). All class and field names are guesses.

// A physical body as the contact code uses it: vtable slot 5 returns its position and slot 8
// applies a displacement; the float at 0x120 is its mass (?).
class cUnk0x4fc580Body {
public:
	virtual void IsMobile();
	virtual void GetPhysicsGroup();
	virtual void CanBePutToSleep();
	virtual void GetSurfacePropsAtPos();
	virtual void CollisionEffectCallBack();
	virtual Vector* GetPos();
	virtual void GetMatrix();
	virtual void GetRot();
	virtual void SetPos(Vector* p_move);

	float GetUnk0x120() { return m_unk0x120; }

	char m_unk0x04[0x11c]; // 0x04
	float m_unk0x120;      // 0x120
};

struct sUnk0x4fc580Contact {
	char m_unk0x00[0x0c];
	Vector m_unk0x0c;      // 0x0c
	Vector m_normal;       // 0x18
	float m_unk0x24;      // 0x24
	char m_unk0x28[8];
	Vector m_unk0x30;      // 0x30
	char m_unk0x3c[0xc];
	unsigned char m_flags; // 0x48
};

// PS2 cPhysicsCollInfo (the CollisionCallBack argument). A body in the impulse code: inverse mass (?) at 0x08, a matrix at 0x0c, restitution (?) at 0x10
// and two result vectors.
class cPhysicsCollInfo {
public:
	int m_unk0x00;           // 0x00
	int m_unk0x04;           // 0x04
	float m_unk0x08;         // 0x08
	Matrix* m_unk0x0c;    // 0x0c
	float m_unk0x10;         // 0x10
	Vector m_unk0x14;         // 0x14
	Vector m_unk0x20;         // 0x20
};

struct sUnk0x4fc050Contact {
	Vector m_unk0x00;      // 0x00
	Vector m_unk0x0c;      // 0x0c
	char m_unk0x18[0x18]; // 0x18
	Vector m_unk0x30;      // 0x30
	Vector m_unk0x3c;      // 0x3c
};

void FUN_004fc050(cPhysicsCollInfo* p_body, sUnk0x4fc050Contact* p_contact);
void FUN_004fc1f0(cPhysicsCollInfo* p_a, cPhysicsCollInfo* p_b, sUnk0x4fc050Contact* p_contact);
float FUN_004fc4e0(float p_x);
void FUN_004fc530(float p_a, float p_b, float* p_outA, float* p_outB);
void FUN_004fc580(cUnk0x4fc580Body* p_a, cUnk0x4fc580Body* p_b, sUnk0x4fc580Contact* p_contact);
void FUN_004fc680(cUnk0x4fc580Body* p_a, sUnk0x4fc580Contact* p_contact);

#endif // CONTACTRESPONSE_H
