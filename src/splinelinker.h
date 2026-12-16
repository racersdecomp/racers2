#ifndef SPLINELINKER_H
#define SPLINELINKER_H

#include "generalmobile.h"
#include "splineskeleton.h"
#include "objectfactory.h"

// Object description of a cSplineLinker (PS2 name: cSplineLinker(sInitSplineLinker*)); like cSplineSkeleton's, the
// head is followed by the names of the spline and of the object to move. The cut-scene overlays (cutscene.cpp) build
// one as a static with the constructor below (PS2 builds a static there too).
// SIZE 0x84
struct sInitSplineLinker : public sInitCObject {
	sInitSplineLinker(const sInitCObject& p_head, String24 p_splineName, String24 p_targetName)
		: sInitCObject(p_head), m_splineName(p_splineName), m_targetName(p_targetName), m_distOffset(0.0f), m_unk0x68(1),
		  m_unk0x6c(0.0f), m_unk0x70(0.0f), m_unk0x74(0.0f), m_unk0x78(0.0f), m_unk0x7c(0.0f), m_unk0x80(0)
	{
	}
	~sInitSplineLinker() {}

	String24 m_splineName; // 0x34
	String24 m_targetName; // 0x4c
	float m_distOffset;    // 0x64 UNSURE-NAME: cSplineLinker::m_distOffsetReal
	int m_unk0x68;         // 0x68
	float m_unk0x6c;       // 0x6c
	float m_unk0x70;       // 0x70
	float m_unk0x74;       // 0x74
	float m_unk0x78;       // 0x78
	float m_unk0x7c;       // 0x7c
	int m_unk0x80;         // 0x80
};

// Links an object to a spline, like cSplineSkeleton but the moved object is a static object.
// The name cSplineLinker is from the factory string.
// SIZE 0xc0
// VTABLE: LEGORACERS2 0x536ac0
class cSplineLinker : public cObject {
public:
	cSplineLinker(sInitSplineLinker* p_desc); // 0x4d6b00, out of line

	void InitialiseObject();           // 0x4d6c00
	// FUNCTION: LEGORACERS2 0x403920 FOLDED
	int ReInitialisable() { return 1; } // VTable0x14
	int UpdateObject(float p_time);  // VTable0x18: 0x4d6e30

	void FollowSpline(cSplineObject* p_spline, cGeneralMobile* p_target, float p_time); // follow the spline
	void SetDistOffsetReal(float p_a);
	void StartMotion(cSplineObject* p_spline, cGeneralMobile* p_target, int p_flag, float p_a);
	void StopMotion();

	String24 m_name;               // 0x58
	String24 m_targetName;         // 0x70
	cSplineObject* m_spline;      // 0x88
	cGeneralMobile* m_target;     // 0x8c (PS2 FollowSpline(cSpline*, cGeneralMobile*, float))
	float m_length;               // 0x90
	float m_distOffsetReal;              // 0x94
	float m_unk0x98;              // 0x98
	unsigned int m_unk0x9c;       // 0x9c flags: 4, 2, 8, 0x10 from the description, 0x80 = finished
	float m_unk0xa0;              // 0xa0
	float m_unk0xa4;              // 0xa4
	float m_unk0xa8;              // 0xa8
	float m_unk0xac;              // 0xac
	float m_unk0xb0;              // 0xb0
	Vector m_unk0xb4;              // 0xb4
	void SetVelocity(float); // PS2 (no PC body; return type assumed)
};

// VTABLE: LEGORACERS2 0x536b10
class cRegisterSplineLinker : public cObjectFactory {
public:
	cRegisterSplineLinker(const char* p_name) : cObjectFactory(p_name) {}

	// FUNCTION: LEGORACERS2 0x4d7360
	cObject* MakeGameObj(int p_unused, void* p_desc) { return new cSplineLinker((sInitSplineLinker*) p_desc); }
	int ConvertInitDataToNewFormat(void* p_aV, unsigned int& p_bV, int p_c, unsigned int p_dV);
};

extern cObjectFactory* g_unk0x54acb8;

#endif // SPLINELINKER_H
