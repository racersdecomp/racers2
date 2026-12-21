#ifndef BONUSAI_H
#define BONUSAI_H

#include "Game Code/AI/Berg AI.h"

struct sObjectDesc;

// Unit 0x454be0 - 0x455ae0: an AI-controlled object (the factory name is "cBonusAIObject"). It
// drives a car (m_car, a cLegoCar) along the AI track.

// SIZE 0x2b4
// VTABLE: LEGORACERS2 0x531fd4
// PS2 Bonusgame AI.cpp: a cLegoAIObject (Berg AI.h); SwitchingToAIControl, StartSequenceInitiated, BeginCutScene,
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

	int m_BonusNumber;           // 0x2a8 from RefCount; seeds m_tick. UNSURE-NAME
	float m_RecoverTime;         // 0x2ac time spent recovering; over 5 s respawns. UNSURE-NAME
	float m_ChaseCooldown;       // 0x2b0 no new chase until this runs out. UNSURE-NAME

	static int RefCount; // 0x56f7c0
};

class cObjectFactory;
extern cObjectFactory* pBonusAIObj;

#endif // BONUSAI_H
