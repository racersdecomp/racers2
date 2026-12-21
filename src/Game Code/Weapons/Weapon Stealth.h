#ifndef STEALTH_H
#define STEALTH_H

class cSoundVoice;

#include "Game Code/Weapons/Weapon.h"


// Object at 0x5544a4 (a pointer): Bonus Game Pickups.h.

// UNSURE-NAME: cLegoWeapon::m_subState while the stealth weapon is in use; named after the PS2 constants
// that time each phase (m_FadeDownTime, m_StealthTime, m_FadeUpTimeInv).
enum eStealthState {
	tStealthFadeDown = 0, // flickering out, along the keyframe table
	tStealthActive = 1,   // hidden; can steal another racer's weapon
	tStealthFadeUp = 2    // fading back in, then the weapon deactivates
};

// The fade keyframes: a value and the time (in thirds of the 3 s ramp) it is reached.
struct sStealthKey {
	float m_value;
	float m_time;
};

// The stealth weapon ("Stealth Loop" / "Stealth Steal" sounds), 0x1b0 bytes. Created by hand, not
// through an object factory.
// VTABLE: LEGORACERS2 0x533df0 cObject
// VTABLE: LEGORACERS2 0x533da0 cMobilePhysics
class cWeaponStealth : public cWeapon {
public:
	static const float m_FadeDownTime; // PS2 cWeaponStealth::m_FadeDownTime (0x533d58)
	static const float m_StealthTime; // PS2 cWeaponStealth::m_StealthTime (0x533d5c)
	static const float m_FadeUpTime; // PS2 cWeaponStealth::m_FadeUpTime (0x533d60)
	static const float m_FadeDownTimeInv; // PS2 cWeaponStealth::m_FadeDownTimeInv (0x576920)
	static const float m_FadeUpTimeInv; // PS2 cWeaponStealth::m_FadeUpTimeInv (0x5766d8)
	// FUNCTION: LEGORACERS2 0x403910 FOLDED
	int ReInitialisable() { return 0; } // VTable0x14
	cWeaponStealth(sInitLegoWeapon* p_desc);
	~cWeaponStealth();

	void InitialiseObject();
	void ShutDownObject();
	int UpdateObject(float p_time); // VTable0x18
	// FUNCTION: LEGORACERS2 0x48db80
	int GetObjectSize() { return sizeof(cWeaponStealth); }
	// In-class (PS2 multidef): the original has it in front of the scalar deleting destructor.
	// FUNCTION: LEGORACERS2 0x48db90
	float GetTotalWeaponEffectTime()
	{
		float total = m_FadeUpTime;
		total += m_StealthTime;
		total += m_FadeDownTime;
		return total;
	}
	void ActivateWeapon(cLegoRacer* p_a);
	void UseWeapon();
	void DeactivateWeapon();

	void ProcessMessage(String24& p_event, void* p_data);
	float CalcFadeValue(float p_a, float p_b, float p_t);

	float m_PhaseTime;              // 0x194 time in the current phase. UNSURE-NAME
	int m_FadeKey;                  // 0x198 entry of the fade-down keyframe table. UNSURE-NAME
	float m_FadeFrom;               // 0x19c fade value at the start of the step. UNSURE-NAME
	float m_FadeTo;                 // 0x1a0 fade value at the end of the step. UNSURE-NAME
	cLegoWeapon* m_pStolenWeapon;    // 0x1a4 the weapon being stolen. UNSURE-NAME
	cSoundVoice* m_pLoopSound;      // 0x1a8 "Stealth Loop". UNSURE-NAME
	cSoundVoice* m_pStealSound;     // 0x1ac "Stealth Steal". UNSURE-NAME
};

#endif // STEALTH_H
