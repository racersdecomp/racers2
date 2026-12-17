#ifndef SPLINELINKER_H
#define SPLINELINKER_H

#include "generalmobile.h"
#include "splineskeleton.h"
#include "objectfactory.h"

// Description of a cSplineLinker: the object head, the names of the spline and of the object to move, then the
// motion settings.
// SIZE 0x84
struct sInitSplineLinker : public sInitCObject {
	sInitSplineLinker(const sInitCObject& p_head, String24 p_splineName, String24 p_targetName)
		: sInitCObject(p_head), m_splineName(p_splineName), m_targetName(p_targetName), m_distOffset(0.0f), m_orientToSpline(1),
		  m_unk0x6c(0.0f), m_unk0x70(0.0f), m_offsetX(0.0f), m_offsetY(0.0f), m_startPercent(0.0f), m_keepOffset(0)
	{
	}
	~sInitSplineLinker() {}

	String24 m_splineName; // 0x34
	String24 m_targetName; // 0x4c
	float m_distOffset;    // 0x64 UNSURE-NAME: cSplineLinker::m_distOffsetReal
	int m_orientToSpline; // 0x68 UNSURE-NAME: turn the object to face along the spline
	float m_unk0x6c;       // 0x6c
	float m_unk0x70;       // 0x70
	float m_offsetX; // 0x74 UNSURE-NAME: sideways offset from the spline
	float m_offsetY; // 0x78 UNSURE-NAME
	float m_startPercent; // 0x7c UNSURE-NAME: start position, percent of the length
	int m_keepOffset; // 0x80 UNSURE-NAME: keep the object's initial offset from the spline start
};

// Moves an object along a spline, like cSplineSkeleton but for a cGeneralMobile instead of a skeleton.
// SIZE 0xc0
// VTABLE: LEGORACERS2 0x536ac0
class cSplineLinker : public cObject {
public:
	cSplineLinker(sInitSplineLinker* p_desc); // 0x4d6b00, out of line

	void InitialiseObject();           // 0x4d6c00
	// FUNCTION: LEGORACERS2 0x403920 FOLDED
	int ReInitialisable() { return 1; } // VTable0x14
	int UpdateObject(float p_time);  // VTable0x18: 0x4d6e30

	void FollowSpline(cSplineObject* p_spline, cGeneralMobile* p_target, float p_time); // advance along the spline
	void SetDistOffsetReal(float p_a);
	void StartMotion(cSplineObject* p_spline, cGeneralMobile* p_target, int p_flag, float p_a);
	void StopMotion();

	String24 m_name;               // 0x58
	String24 m_targetName;         // 0x70
	cSplineObject* m_spline;      // 0x88
	cGeneralMobile* m_target; // 0x8c
	float m_length;               // 0x90
	float m_distOffsetReal;              // 0x94
	float m_distance; // 0x98 UNSURE-NAME: distance along the spline
	unsigned int m_flags; // 0x9c UNSURE-NAME: 2 m_unk0xa0 set, 4 face along the spline, 8 m_unk0xa4 set, 0x10 keep offset, 0x80 stopped
	float m_unk0xa0;              // 0xa0
	float m_unk0xa4;              // 0xa4
	float m_offsetX; // 0xa8 UNSURE-NAME: sideways offset from the spline
	float m_offsetY; // 0xac UNSURE-NAME
	float m_startPercent; // 0xb0 UNSURE-NAME: start position, percent of the length
	Vector m_initialOffset; // 0xb4 UNSURE-NAME: object position minus the spline start
	void SetVelocity(float); // no body on PC; return type assumed
};

// VTABLE: LEGORACERS2 0x536b10
class cRegisterSplineLinker : public cObjectFactory {
public:
	cRegisterSplineLinker(const char* p_name) : cObjectFactory(p_name) {}

	// FUNCTION: LEGORACERS2 0x4d7360
	cObject* MakeGameObj(int p_unused, void* p_desc) { return new cSplineLinker((sInitSplineLinker*) p_desc); }
	int ConvertInitDataToNewFormat(void* p_aV, unsigned int& p_bV, int p_c, unsigned int p_dV);
};

extern cObjectFactory* pRegisterSplineLinker;

#endif // SPLINELINKER_H
