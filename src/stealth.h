#ifndef STEALTH_H
#define STEALTH_H

class cSoundVoice;

#include "weapon.h"


// Object at 0x5544a4 (a pointer): bonuspickup.h.

// UNSURE-NAME: cLegoWeapon::m_unk0x188 while the stealth weapon is in use; named after the PS2 constants
// that time each phase (m_FadeDownTime, m_StealthTime, m_FadeUpTimeInv).
enum eStealthState {
	tStealthFadeDown = 0, // flickering out, along the keyframe table
	tStealthActive = 1,   // hidden; can steal another racer's weapon
	tStealthFadeUp = 2    // fading back in, then the weapon deactivates
};

// The stealth weapon ("Stealth Loop" / "Stealth Steal" sounds), 0x1b0 bytes. Created by hand, not
// through an object factory.
// VTABLE: LEGORACERS2 0x533df0 cObject
// VTABLE: LEGORACERS2 0x533da0 cMobilePhysics
class cWeaponStealth : public cWeapon {
public:
	static const float m_FadeDownTime; // PS2 cWeaponStealth::m_FadeDownTime (0x533d58)
	static const float m_StealthTime; // PS2 cWeaponStealth::m_StealthTime (0x533d5c)
	static float m_FadeDownTimeInv; // PS2 cWeaponStealth::m_FadeDownTimeInv (0x576920)
	static float m_FadeUpTimeInv; // PS2 cWeaponStealth::m_FadeUpTimeInv (0x5766d8)
	// FUNCTION: LEGORACERS2 0x403910 FOLDED
	int ReInitialisable() { return 0; } // VTable0x14
	cWeaponStealth(sGeneralMobileDesc* p_desc);
	~cWeaponStealth();

	void InitialiseObject();
	void ShutDownObject();
	int UpdateObject(float p_time); // VTable0x18
	// FUNCTION: LEGORACERS2 0x48db80
	int GetObjectSize() { return sizeof(cWeaponStealth); }
	float GetTotalWeaponEffectTime();
	void ActivateWeapon(cLegoRacer* p_a);
	void UseWeapon();
	void DeactivateWeapon();

	void ProcessMessage(String24& p_event, void* p_data);
	float CalcFadeValue(float p_a, float p_b, float p_t);

	float m_unk0x194;             // timer 0x194
	int m_unk0x198;               // 0x198
	float m_unk0x19c;             // 0x19c
	float m_unk0x1a0;             // 0x1a0
	cLegoWeapon* m_unk0x1a4;      // 0x1a4 the weapon being stolen
	cSoundVoice* m_unk0x1a8;      // 0x1a8 "Stealth Loop"
	cSoundVoice* m_unk0x1ac;      // 0x1ac "Stealth Steal"
};

#endif // STEALTH_H
