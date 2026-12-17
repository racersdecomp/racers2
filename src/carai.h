#ifndef CARAI_H
#define CARAI_H

class cLegoRacer;
class cLegoWeapon;

#include "aicontroller.h"

struct sObjectDesc;

// Unit 0x455ae0 - 0x4597b0: an AI-controlled car (the factory name is "cCarAIObject"). PS2 Car AI.cpp: a
// cLegoAIObject (aicontroller.h) like cBonusAIObject; the car it drives is a cLegoCar.

// Record passed to the event hub: an object and a code.
struct sCarAIEventRecord {
	cLegoRacer* m_unk0x00; // 0x00 the racer
	int m_unk0x04;        // 0x04
};

// cCarAIObject::m_unk0x2c8, what the car is doing (named from the handlers UpdateObject runs and the input bits
// it sets: 0 accelerate, 1 brake, 2 reverse). No PS2 enum. UNSURE-NAME
enum eCarAIState {
	tCarAIStateWaiting = 0,         // before the start
	tCarAIStateDriving = 1,         // following the track
	tCarAIStateAvoiding = 2,        // timed obstacle avoidance
	tCarAIStateFollowing = 3,       // Following()
	tCarAIStateStopping = 5,        // braking before backing out
	tCarAIStateReversing = 6,       // backing out of a stuck position
	tCarAIStateRecovering = 7,      // steering back to the quad
	tCarAIStateMovingToPoint = 9,   // DoMoveToPoint()
	tCarAIStateAvoidingToPoint = 10 // timed avoidance, then back to the point
};

// SIZE 0x32c
// VTABLE: LEGORACERS2 0x532180
class cCarAIObject : public cLegoAIObject {
public:
	cCarAIObject(sObjectDesc* p_desc);
	virtual ~cCarAIObject() { RefCount--; } // 0x455d20 (scalar deleting destructor)

	virtual void InitialiseObject();                 // 0x455d60
	virtual int UpdateObject(float p_time);        // VTable0x18: 0x4560f0
	virtual void ResetObject();                   // 0x455d80
	// FUNCTION: LEGORACERS2 0x455ce0
	virtual int GetObjectSize() { return sizeof(*this); }
	virtual void SwitchingToAIControl();                   // 0x458cf0
	virtual void StartSequenceInitiated();                   // 0x456010
	virtual void PinkMe();                   // 0x4586b0 (puts the car back on the track)
	virtual void BeginCutScene(Vector& p_a, Vector& p_b); // 0x4594f0
	// FUNCTION: LEGORACERS2 0x455cf0
	virtual void EndCutScene()
	{
		m_unk0x2c8 = tCarAIStateDriving;
		m_unk0x26c = 0;
	}
	// FUNCTION: LEGORACERS2 0x455d10 FOLDED
	virtual int HasAIReachedTarget() { return m_aiReachedTarget; } // VTable0x6c

	void UpdateLockedState();
	void DoWeaponUsage(cLegoWeapon* p_weapon);
	void UseThunderball(int p_flag);
	void UseSlizer(int p_flag);
	void UseBloodhound(int p_flag);
	void UseCorkscrew(int p_flag);
	void UseStealth(int p_flag);
	void UseNemesis(int p_flag);
	void UseShockwave(int p_flag);
	void StandardProjectileUsage();
	int IsTrackAIIsCrapAt();   // ignores this
	void IAmStuckHelpMe();
	void DoRageUsage();
	void DoMoveToPoint(float p_time);
	int DoObstacleAvoid();
	void DecideWhereToGo(float p_time);
	void UpdateDesiredPathOffset();
	void Recovering();
	void ExaminePerception();
	int DoCarInteraction();
	int DoCheckpointInteraction();
	int DoPowerupCollect();
	void CheckpointTest(float p_time);

	// cAIObject's members 0x4b6fa0 / 0x4b7250 / 0x4b73d0 (aitrack.cpp). This class shares cAIAgent's layout up to 0x2a8
	// but not beyond (0x2a8 is an id here), and its members 0x58 - 0x2a4 have their own names / view types: rebasing
	// it onto a common 0x2a8 base (split out of cAIObject) means renaming them in carai.cpp. Until then: forwarders.
	void Following(float p_time);
	void MrHatesHatesYouAll();

	int m_unk0x2a8;                  // 0x2a8
	int m_unk0x2ac;                  // 0x2ac 1: the car is slow (FindNextPoint / GetAverageCurve argument)
	int m_unk0x2b0;                  // 0x2b0
	int m_unk0x2b4;                  // 0x2b4
	int m_unk0x2b8;                  // 0x2b8
	int m_unk0x2bc;                  // 0x2bc
	float m_unk0x2c0;                // 0x2c0
	float m_unk0x2c4;                // 0x2c4
	int m_unk0x2c8;                  // 0x2c8
	float m_unk0x2cc;                // 0x2cc
	float m_unk0x2d0; float m_unk0x2d4;
	float m_unk0x2d8;                // 0x2d8 timer
	int m_unk0x2dc;                  // 0x2dc
	float m_unk0x2e0;                // 0x2e0
	float m_unk0x2e4;                // 0x2e4
	float m_unk0x2e8;                // 0x2e8 timer
	Vector m_unk0x2ec;                // 0x2ec
	Vector m_unk0x2f8;                // 0x2f8
	int m_unk0x304;                  // 0x304
	int m_unk0x308;                  // 0x308
	float m_unk0x30c;                // 0x30c
	float m_unk0x310;                // 0x310
	float m_unk0x314;                // 0x314
	int m_unk0x318;                  // 0x318
	float m_unk0x31c;                // 0x31c timer, compared against m_unk0x320
	float m_unk0x320;                // 0x320
	int m_unk0x324;                  // 0x324 1 when the racer's type (cLegoRacer +0x64) is 5
	cGeneralMobile* m_unk0x328;      // 0x328 the car being targeted (FindNextPoint's last argument)

	static int RefCount; // 0x56f818
	void DumpAIStateToDebug(); // PS2 (no PC body; return type assumed)
};

class cObjectFactory;
extern cObjectFactory* g_unk0x543590;

#endif // CARAI_H
