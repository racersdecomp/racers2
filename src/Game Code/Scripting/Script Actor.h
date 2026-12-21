#ifndef CAMERARIG_H
#define CAMERARIG_H

#include "Game Code/Game Objects/CDF MiniFigs.h" // cBodypartManager (gTheGameManager.m_pBodypartManager)
#include "Engine/Terrain/Terrain.h"
#include "Engine/Animation/Anim Master.h"
#include "Engine/Animation/SplineSkeleton.h"

// Unit 0x47bf90 - 0x47ca60: cScriptActor, an actor of a cutscene script (PS2 Script Actor.cpp).

// The thing the camera follows (LinkToMobile, PS2 const cMobilePhysics*): Rigid Physics.h.
class cMobilePhysics;

// The values of the script's "$expression" keyword table (Script Key Value Pairs.cpp 0x547ef8), passed to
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

class cLegoMiniFig; // Minifigs.h (the skeleton's figure, 0x39c)

// The players (sRaceData::m_pRacer) are Lego Normal Racer.h cLegoNormalRacer.

// The character cache 0x47b590 / 0x47b670: cActorFactory (Actor Factory.h).

// The actor's skeleton is a skeleton.h cSkeleton (a Minifigs.h cLegoSkeleton; PS2 cScriptActor::SetSkeleton(cSkeleton*)).
class cSkeleton;

// The camera object (cScriptActor::m_camera) is a cSplineSkeleton (SplineSkeleton.h).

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
	void SetFaceTexturesRequired(); // out of line (called by the event list, Script Parsing.cpp)

	cSkeleton* m_pOwner;      // 0x00
	int m_Mode;              // 0x04 eActorType (Actor Factory.h); 2nd / 3rd place take a racer's figure
	cLegoMiniFig* m_pNextExpression; // 0x08
	String24 m_NameA;         // 0x0c
	int m_FaceTexturesRequired;           // 0x24
	String24 m_NameB;         // 0x28
	float m_NextSpeed;       // 0x40 UNSURE-NAME: pending SetNextAnim speed
	float m_NextDuration;    // 0x44 UNSURE-NAME: pending SetNextAnim duration
	int m_AnimPending;       // 0x48 UNSURE-NAME: a switch is pending
	float m_Elapsed;         // 0x4c
	float m_Duration;        // 0x50
	int m_Slot;              // 0x54
	float m_Scale[2];        // 0x58
	float m_Rate[2];         // 0x60
	int m_State;             // 0x68 eActorExpression
	float m_StateTime;       // 0x6c
	float m_StateLength;     // 0x70
	int m_Toggle;            // 0x74
	float m_NextTime;        // 0x78
	cSplineSkeleton* m_pCamera; // 0x7c
	int m_Following;         // 0x80
	const cMobilePhysics* m_pTarget; // 0x84
	Vector m_Offset;          // 0x88
};


#endif // CAMERARIG_H
