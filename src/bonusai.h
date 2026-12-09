#ifndef BONUSAI_H
#define BONUSAI_H

#include "objectlist.h"
#include "terrain.h"
#include "camera.h"
#include "gameview.h"
#include "aicontroller.h"

// Unit 0x454be0 - 0x455ae0: an AI-controlled object (the factory name is "cBonusAIObject"). It
// drives a car (m_car, a cLegoCar) along the AI track.

// cMobilePhysics::DeltaTime (frame time): stubs.h; cEventList::m_bAnyScriptActive: gameview.h.

// SIZE 0x2b4
// VTABLE: LEGORACERS2 0x531fd4
// PS2 Bonusgame AI.cpp: a cLegoAIObject (aicontroller.h); SwitchingToAIControl, StartSequenceInitiated, BeginCutScene,
// EndCutScene (0x4534b0) and HasAIReachedTarget (0x455d10) are cLegoAIObject's.
class cBonusAIObject : public cLegoAIObject {
public:
	cBonusAIObject(sObjectDesc* p_desc);
	virtual ~cBonusAIObject() { RefCount--; } // 0x454d40 (scalar deleting destructor, not annotated)

	virtual void InitialiseObject(); // folded into cCarAIObject's 0x455d60
	virtual int UpdateObject(float p_time); // VTable0x18
	virtual void ResetObject();
	// FUNCTION: LEGORACERS2 0x41c3f0 FOLDED
	virtual int GetObjectSize() { return sizeof(*this); } // 0x41c3f0 (the size, shared with cMenuManager's)
	virtual void PinkMe();

	void DecideWhereToGo(float p_time);
	void Recovering();
	void Following(float p_time);
	void ChaseStuff();

	int m_unk0x2a8;                  // 0x2a8
	float m_unk0x2ac;                // 0x2ac
	float m_unk0x2b0;                // 0x2b0

	static int RefCount; // 0x56f7c0
};

#endif // BONUSAI_H
