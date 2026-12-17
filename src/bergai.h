#ifndef BERGAI_H
#define BERGAI_H

#include "animmaster.h"
#include "skelmobile.h"
#include "aisupervisor.h"

// cLegoRacer::m_unk0xdc of the berg racer (cLegoBergRacer::ChangeBergMode). UNSURE-NAME (from InitModeStanding /
// ModeStanding / ModeRunning).
enum eBergMode {
	tBergModeStanding = 9,
	tBergModeRunning = 10
};

class cSoundVoice;

// Unit 0x43ddd0 - 0x43e9f0: "The Berg" (theberg.skn / .bsb / .md2, "BIG BERG RACER"), a character that
// is driven by an AI object derived from cLegoRacer (aisupervisor.h, constructor 0x4484b0, vtable 0x5318b0, 0x1f4
// bytes; 0x43e0e0 calls 0x4484b0, and its vtable 0x5313c4 keeps cLegoRacer's slots 15 and 20 - 22 like the mech
// driver cLegoMechRacer's 0x53175c). The AI object (cLegoBergRacer: 0x43e100 names the object "cBergAIObject")
// owns a body object (cBergBody, a cWalkerSkeleton, 0x3a0 bytes) that it creates, plus two animation loops (IDLE_LOOP,
// RUN_LOOP) it blends between. The factory registered under the same string (0x543564) creates the racing driver
// cAIController (aicontroller.h), a different class: which of the two the original called cLegoBergRacer is open.
// All other class names are guesses.


// The animation controller at body+0x1e4 (also AI object +0x1f8; skelmobile.h m_unk0x1e4).
typedef cAnimMaster cUnk0x1e4Anim;

// The state of the AI's controls (GetControlData returns it): aiinput.h sAIInput.

// The position / rotation part of a body (at +0x58 of the body, the secondary vtable 0x531320).
class cUnk0x58Part {
public:
	virtual void IsMobile();
	virtual void GetPhysicsGroup();
	virtual void CanBePutToSleep();
	virtual void GetSurfacePropsAtPos();
	virtual void CollisionEffectCallBack();
	virtual Vector* GetPos(); // position
	virtual void GetMatrix();
	virtual Quaternion* GetRot(); // rotation
	virtual void SetPos(Vector* p_pos);
	virtual void SetRot(Quaternion* p_rot);
};

// Footstep sound state at body+0x304.
struct sBergVoice {
	int m_unk0x00;           // 0x00
	int m_unk0x04;           // 0x04
	cSoundVoice* m_voice;    // 0x08
	char m_unk0x0c[0x34 - 0x0c];
	int m_unk0x34;           // 0x34
	int m_unk0x38;           // 0x38
	float m_unk0x3c;         // 0x3c
	int m_unk0x40;           // 0x40
	float m_unk0x44;         // 0x44
	float m_unk0x48;         // 0x48
	int m_unk0x4c;           // 0x4c
};

class cLegoBergRacer;
// The Berg's body description (bergai.cpp; dynamic initialiser 0x43dee0, see descinit.h).
extern sInitSkeleton BergInitSkel;

// The Berg's body is a cWalkerSkeleton (constructor 0x452460, skelmobile.h); 0x3a0 bytes in total.
// SIZE 0x3a0
// VTABLE: LEGORACERS2 0x531370 cObject
// VTABLE: LEGORACERS2 0x531320 cMobilePhysics
class cBergBody : public cWalkerSkeleton {
public:
	virtual void ProcessMessage(String24& p_event, void* p_data); // out of line empty (PS2)
	cBergBody(sInitSkeleton& p_desc);                         // 0x43e0c0
	// no ~cBergBody(): PS2 cBergSkeleton::~cBergSkeleton is a WEAK (multidef) symbol = implicit member (son117; removed from son106's empty ~cBergBody() {})
	// FUNCTION: LEGORACERS2 0x445ee0 FOLDED
	virtual int GetObjectSize() { return sizeof(*this); }        // VTable0x50: 0x445ee0
	int SpecialCameraControl(cCamera* p_camera, int& p_result);                         // VTable0x44: 0x43e450

	// The footstep sound state overlays cWalkerSkeleton's 0x304 - 0x354.
	sBergVoice* FUN_inline_Voice() { return (sBergVoice*) &m_footsteps; }

	cLegoBergRacer* m_ai; // 0x39c
};

// SIZE 0x228
// VTABLE: LEGORACERS2 0x5313c4
class cLegoBergRacer : public cLegoRacer {
public:
	static const float m_MinRunScale; // PS2 cLegoBergRacer::m_MinRunScale (0x531310)
	static const float m_MaxRunScale; // PS2 cLegoBergRacer::m_MaxRunScale (0x531314)
	static const float m_RunScaleAddition; // PS2 cLegoBergRacer::m_RunScaleAddition (0x531318)
	static const float m_IdleToRunFade; // PS2 cLegoBergRacer::m_IdleToRunFade (0x53131c)
	cLegoBergRacer(sInitLegoRacer* p_desc);            // 0x43e0e0
	void InitialiseObject();                           // slot 4 (0x43e100): create the body
	int UpdateObject(float p_time);                  // VTable0x18: slot 6 (0x43e370)
	void ShutDownObject();                           // slot 7 (0x43e330)
	int GetObjectSize() { return sizeof(*this); }     // 0x445f30 (shared)
	// PS2 cLegoBergRacer::GetPosition / GetOrientation (Lego Berg Racer.cpp): the Berg overrides them
	// with cLegoRacer's bodies; the copies fold into cLegoRacer's.
	// FUNCTION: LEGORACERS2 0x445f10 FOLDED
	Vector* GetPosition() { return &m_position; }
	// FUNCTION: LEGORACERS2 0x445f20 FOLDED
	Quaternion* GetOrientation() { return &m_orientation; }
	void SetOrientation(const Quaternion& p_rot, int p_update);   // slot 24 (0x43e710)
	void SetDefaultMode();                             // slot 28 (0x43e4a0)

	void ChangeBergMode(int p_state);
	void InitModeStanding();
	void ModeStanding(float p_time);
	void FUN_0043e5b0(); // PS2? cLegoBergRacer::InitModeRunning
	void ModeRunning(float p_time);
	void SetupFootsteps();
	void ShutdownFootsteps();
	Vector* GetLastGroundContact();
	Vector* GetSurfaceNormal();
	// cLegoRacer's other slots (not decompiled for this class; empty here).
	void SetPosition(const Vector& p_pos, int p_flag); // 0x446640 (the original shares cLegoMechRacer's function)
	// FUNCTION: LEGORACERS2 0x4038d0 FOLDED
	void RepairRacer() {}
	// FUNCTION: LEGORACERS2 0x403930 FOLDED
	void HitThePits(float p_a) {}
	virtual void TurboBoost(float p_a); // out of line empty (PS2)
	virtual void StopPlayerMoving(int p_flag); // out of line empty (PS2)
	virtual void KillPlayerMotion(); // out of line empty (PS2)
	void SetIgnorePlayerInputs(int p_flag) { SetIgnoreControllerInputs(p_flag); } // VTable0x7c: 0x446630 (shared with cLegoMechRacer)
	// FUNCTION: LEGORACERS2 0x4aefe0 FOLDED
	void HitRacerWithWeapon(int p_a, float p_b, void* p_c) {}

	cBergBody* m_body;    // 0x1f4
	cUnk0x1e4Anim* m_anim; // 0x1f8
	int m_unk0x1fc;      // 0x1fc IDLE_LOOP handle
	int m_unk0x200;      // 0x200
	int m_unk0x204;      // 0x204 RUN_LOOP handle
	char m_unk0x208[0x214 - 0x208];
	Vector m_unk0x214;    // 0x214
	float m_unk0x220;    // 0x220
	float m_unk0x224;    // 0x224
};

#endif // BERGAI_H
