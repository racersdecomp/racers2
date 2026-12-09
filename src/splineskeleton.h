#ifndef SPLINESKELETON_H
#define SPLINESKELETON_H

#include "animmaster.h"
#include "objectlist.h"
#include "maths.h"
#include "spline.h"
#include "objectfactory.h"

// Spline object referenced by name (spline.h).
typedef cSpline cSplineObject;

inline void FUN_inline_SyncBody(cUnk0x54* p_body)
{
	unsigned int on = 1;
	if (!p_body->VTable0x00(0)) {
		on = 0;
	}

	p_body->m_unk0x0cBits.m_bit0 = on;
}

// The moved object: a game object with an animation state at 0x1e4. Provisional.
struct cSplineTarget : public cObject {
	char m_unk0x58[0x1e4 - 0x58];
	cAnimMaster* m_unk0x1e4; // 0x1e4 animation master (animmaster.h)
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

	void InitialiseObject();
	// FUNCTION: LEGORACERS2 0x403920 FOLDED
	int VTable0x14() { return 1; }
	int UpdateObject(float p_time); // VTable0x18: 0x4d65d0, not decompiled

	void SetSplineAndSkeleton(cSplineObject* p_spline, cObject* p_target);
	void StartMotion();
	void FUN_004d65a0();
	void ResetAnimParams();

	String24 m_name;           // 0x58
	String24 m_targetName;     // 0x70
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
class cRegisterSplineSkeleton : public cObjectFactory {
public:
	cRegisterSplineSkeleton(const char* p_name) : cObjectFactory(p_name) {}

	// FUNCTION: LEGORACERS2 0x4d6a00
	cObject* MakeGameObj(int p_unused, sObjectDesc* p_desc) { return new cSplineSkeleton((sSplineSkeletonDesc*) p_desc); }
	int ConvertInitDataToNewFormat(void* p_aV, int* p_bV, int p_c, unsigned int p_dV);
};

#endif // SPLINESKELETON_H
