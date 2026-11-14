#ifndef SPLINESKELETON_H
#define SPLINESKELETON_H

#include "objectlist.h"
#include "maths.h"

// Spline object referenced by name; only the length at 0x68 is used here. Provisional.
struct cSplineObject : public cObject {
	char m_unk0x58[0x10]; // 0x58
	float m_length;       // 0x68

	void FUN_004d0f60(sVec3* p_out, int p_a, int p_b); // not decompiled yet
};

inline void FUN_inline_SyncBody(cUnk0x54* p_body)
{
	unsigned int on = 1;
	if (!p_body->VTable0x00(0)) {
		on = 0;
	}

	p_body->m_unk0x0c.m_bit0 = on;
}

// Animation state of the moved object (at 0x1e4 of it). Provisional.
struct cSplineAnim {
	void FUN_004c5790();
	char m_unk0x00[0x8c];
	float m_unk0x8c; // 0x8c
};

// The moved object: a game object with an animation state at 0x1e4. Provisional.
struct cSplineTarget : public cObject {
	char m_unk0x58[0x1e4 - 0x58];
	cSplineAnim* m_unk0x1e4; // 0x1e4
};

// Object description of a cSplineSkeleton: two names (a spline and a target object) overlay the
// placement, then parameters.
struct sSplineSkeletonDesc : public sObjectDesc {
	int m_unk0x60;     // 0x60
	int m_unk0x64;     // 0x64
	int m_unk0x68;     // 0x68
	int m_unk0x6c;     // 0x6c
	int m_unk0x70;     // 0x70
};

// Moves an object along a spline. The names of the spline and of the object to move are in
// the description at 0x34 and 0x4c. The name cSplineSkeleton is from the factory string.
// SIZE 0xc0
// VTABLE: LEGORACERS2 0x536a54
class cSplineSkeleton : public cObject {
public:
	cSplineSkeleton(sSplineSkeletonDesc* p_desc); // 0x4d62b0, out of line

	void FUN_004a2f10();
	int VTable0x14() { return 1; }
	int VTable0x18(float p_time); // 0x4d65d0, not decompiled

	void FUN_004d64d0(cSplineObject* p_spline, cObject* p_target);
	void FUN_004d6530();
	void FUN_004d65a0();
	void FUN_004d6aa0();

	sName24 m_name;           // 0x58
	sName24 m_targetName;     // 0x70
	cSplineObject* m_spline;  // 0x88
	cObject* m_target;        // 0x8c
	float m_length;           // 0x90
	int m_unk0x94;            // 0x94
	float m_unk0x98;          // 0x98
	unsigned int m_unk0x9c;   // 0x9c flags
	int m_unk0xa0;            // 0xa0
	int m_unk0xa4;            // 0xa4
	int m_unk0xa8;            // 0xa8
	int m_unk0xac;            // 0xac
	int m_unk0xb0;          // 0xb0
	int m_unk0xb4;          // 0xb4
	int m_unk0xb8;          // 0xb8
	int m_unk0xbc;            // 0xbc
};

// VTABLE: LEGORACERS2 0x536aa4
class cSplineSkeletonFactory : public cObjectFactory {
public:
	cSplineSkeletonFactory(const char* p_name) : cObjectFactory(p_name) {}

	cObject* FUN_004a3e60(int p_unused, sObjectDesc* p_desc);
	int VTable0x0c(int p_a, int p_b, int p_c, int p_d);
};

#endif // SPLINESKELETON_H
