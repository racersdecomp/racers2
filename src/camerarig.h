#ifndef CAMERARIG_H
#define CAMERARIG_H

#include "minifigfactory.h" // cBodypartManager (gTheGameManager.m_pBodypartManager)
#include "terrain.h"
#include "animmaster.h"
#include "splineskeleton.h"

// Unit 0x47bf90 - 0x47ca60: cScriptActor, an actor of a cutscene script (PS2 Script Actor.cpp).

// The thing the camera follows (LinkToMobile, PS2 const cMobilePhysics*): mobilebody.h.
class cMobilePhysics;

// The values of the script's "$expression" keyword table (eventkeywords.cpp 0x547ef8), passed to
// cLegoMiniFig::PickExpression. 8 and 9 animate the face while the actor talks.
// UNSURE-NAME (names from the keyword strings)
enum eActorExpression {
	tExpressionHappy1 = 0,
	tExpressionHappy2 = 1,
	tExpressionSad1 = 2,
	tExpressionSad2 = 3,
	tExpressionAngry1 = 4,
	tExpressionAngry2 = 5,
	tExpressionSurprised1 = 6,
	tExpressionSurprised2 = 7,
	tExpressionTalk = 8,
	tExpressionTalkSad = 9,
	tExpressionNone = 10 // no timed expression running
};

class cLegoMiniFig; // minifig.h (the skeleton's figure, 0x39c)

// The players (sRaceData::m_pRacer) are unk447190.h cLegoNormalRacer.

// The character cache 0x47b590 / 0x47b670: cActorFactory (sharedchars.h).

// The actor's skeleton is a skeleton.h cSkeleton (a minifig.h cLegoSkeleton; PS2 cScriptActor::SetSkeleton(cSkeleton*)).
class cSkeleton;

// The camera object (cScriptActor::m_camera) is a cSplineSkeleton (splineskeleton.h).

// SIZE 0x94 or more
class cScriptActor {
public:
	static float m_Speed; // PS2 cScriptActor::m_Speed (0x572b58)
	cScriptActor();
	~cScriptActor() {} // (the cutscene deletes an array of them)
	void Initialise();
	void Shutdown();
	void StartScript();
	void EndScript();
	void Update(float p_dt);
	void SetNextAnim(String24& p_name, float p_a, float p_b);
	void SetNextExpression(int p_state, float p_length);
	void StartMotion(cSpline* p_a);
	void StopMotion();
	void SetPosition(const Vector& p_pos);
	void SetOrientation(const Quaternion& p_rot);
	void LinkToMobile(const cMobilePhysics* p_target, const Vector& p_offset);
	void SetupPodiumActor();

	void SetSkeleton(cSkeleton* p_owner); // out of line (called by the cutscene)
	void SetFaceTexturesRequired(); // out of line (called by the event list, eventlist.cpp)

	cSkeleton* m_owner;      // 0x00
	int m_mode;              // 0x04 eActorType (sharedchars.h); 2nd / 3rd place take a racer's figure
	cLegoMiniFig* m_nextExpression; // 0x08
	String24 m_nameA;         // 0x0c
	int m_faceTexturesRequired;           // 0x24
	String24 m_nameB;         // 0x28
	float m_nextSpeed;       // 0x40 UNSURE-NAME: pending SetNextAnim speed
	float m_nextDuration;    // 0x44 UNSURE-NAME: pending SetNextAnim duration
	int m_animPending;       // 0x48 UNSURE-NAME: a switch is pending
	float m_elapsed;         // 0x4c
	float m_duration;        // 0x50
	int m_slot;              // 0x54
	float m_scale[2];        // 0x58
	float m_rate[2];         // 0x60
	int m_state;             // 0x68 eActorExpression
	float m_stateTime;       // 0x6c
	float m_stateLength;     // 0x70
	int m_toggle;            // 0x74
	float m_nextTime;        // 0x78
	cSplineSkeleton* m_camera; // 0x7c
	int m_following;         // 0x80
	const cMobilePhysics* m_target; // 0x84
	Vector m_offset;          // 0x88
};


#endif // CAMERARIG_H
