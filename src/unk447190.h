#ifndef UNK447190_H
#define UNK447190_H

#include "light.h"
#include "aisupervisor.h"

class cObject;
struct sObjectDesc;
class cLegoCar;
class cLegoMiniFig;

// Unit 0x447190 - 0x4483b0: an AI-controlled object (the string "cBonusAIObject" / "cCarAIObject"
// are the names it gives its car). All class names here are guesses.

#ifndef FUN_INLINE_QUAT4
#define FUN_INLINE_QUAT4 // also in sharedchars.h / unk447190.h
#endif

// Object whose +0x180 holds a pointer to the car.
struct sUnk0xa8 {
	char m_unk0x00[0x180];
	cObject* m_unk0x180; // 0x180
};

// The base class is cLegoRacer (aisupervisor.h, constructor 0x4484b0, 0x1f4 bytes).

// Game object holder behind 0x5544a4: cUnk0x5544a4 (bonuspickup.h).

// SIZE 0x208
// VTABLE: LEGORACERS2 0x53180c
class cLegoNormalRacer : public cLegoRacer {
public:
	static const float m_MaxWheelieAngle; // PS2 cLegoNormalRacer::m_MaxWheelieAngle (0x531800)
	static const float m_MaxWheelieTime; // PS2 cLegoNormalRacer::m_MaxWheelieTime (0x531804)
	static const float m_WheelieUpTime; // PS2 cLegoNormalRacer::m_WheelieUpTime (0x531808)
	static float m_WheelieInvUpTime; // PS2 cLegoNormalRacer::m_WheelieInvUpTime (0x56eb50)
	cLegoNormalRacer(sObjectDesc* p_desc);

	virtual void InitialiseObject();
	virtual int GetObjectSize();
	virtual void ShutDownObject();
	virtual int UpdateObject(float p_time); // VTable0x18
	virtual void SetPosition(const Vector& p_a, int p_b);  // 0x447a40
	virtual void SetOrientation(const Quaternion& p_a, int p_b);  // 0x447ac0
	virtual void RepairRacer();                     // 0x447b90
	virtual void HitThePits(float p_a);            // 0x447c10
	virtual void TurboBoost(float p_a);            // 0x447bb0
	virtual void SetDefaultMode();                     // 0x447920
	virtual void StopPlayerMoving(int p_a);              // 0x447b20
	virtual void KillPlayerMotion();                     // 0x447b70
	virtual void SetIgnorePlayerInputs(int p_flag) { SetIgnoreControllerInputs(p_flag); } // VTable0x7c: 0x446630 (same code as cLegoMechRacer's)
	virtual void HitRacerWithWeapon(int p_a, float p_b, void* p_c); // 0x447e50

	void SetModeOnFoot();
	void SetModeDriving();
	void SetModeStanding();
	void FUN_00447c50(float p_a); // PS2? cLegoNormalRacer::DoWheelie
	void DoWheelie(float p_a);
	void UpdateWheelie(float p_a);
	void SetWeaponFiredTimer();

	cLegoMiniFig* m_unk0x1f4; // 0x1f4 the driver's figure PS2? ModeStanding
	cLegoCar* m_unk0x1f8;      // 0x1f8 the car (PS2 CreateALegoCar) PS2? Orientation
	float m_unk0x1fc; // 0x1fc
	float m_unk0x200; // 0x200
	cSpotLight* m_unk0x204; // 0x204 headlight
	void DumpCarPhysics(); // PS2 (no PC body; return type assumed)
public: // PS2-DECL block: PS2 method names; return types unknown (void placeholder), all UNSURE-SIG
	void StartWheelie(float); // PS2-DECL: cLegoNormalRacer::StartWheelie(float)
};

#endif // UNK447190_H
