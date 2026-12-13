#ifndef CINESLOT_H
#define CINESLOT_H

#include "objectlist.h"
#include "cinematicmanager.h" // cCinematicDirector, cCinematicCamera, sCineEntry, cCinematicOperator, cCineSlotObject
#include "spotlightlinker.h"  // cUnk0x4d1d90 (the spline)
#include "gmglobals.h"        // g_unk0x554450, g_unk0x5544bc (cReverbAreaManager)
#include "reverb.h"

// One slot of the cinematic camera manager (0x45c490 - 0x45daf0): a camera shot that follows or
// looks at a target, picking its behaviour from tables indexed by the entry's mode. Names are
// guesses from behaviour. cCinematicOperator / sCineEntry / cCineSlotObject are declared in
// cinematicmanager.h, cCinematicSpline (spline follower) in cinematiccamera.h.

// Followed object: slot 5 gives the position, slot 6 the rotation matrix. The name is unknown.
struct sCineTargetWheel {
	char m_unk0x00[0x38];
	float m_unk0x38; // 0x38
};

struct sCineTargetQ {
	char m_unk0x00[0x0c];
	sCineTargetWheel* m_unk0x0c; // 0x0c
	int m_unk0x10;               // 0x10
	int m_unk0x14;               // 0x14
};

struct sCineTargetP {
	int m_unk0x00;        // 0x00
	sCineTargetQ m_unk0x04; // 0x04
};

class cCineTarget {
public:
	virtual int IsMobile(int p_flag); // nonzero when the object moves (velocity at 0xc0)
	virtual void GetPhysicsGroup();
	virtual void CanBePutToSleep();
	virtual void GetSurfacePropsAtPos();
	virtual void CollisionEffectCallBack();
	virtual Vector* GetPos();      // position
	virtual Matrix* GetMatrix();  // rotation

	cObject* m_unk0x04;        // 0x04
	sCineTargetP** m_unk0x08;  // 0x08
};

// The spline a follower runs along.
typedef cUnk0x4d1d90 sCineSpline;

#endif // CINESLOT_H
