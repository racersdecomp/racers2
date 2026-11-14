#ifndef STEALTH_H
#define STEALTH_H

#include "weapon.h"

// The victim of a steal (returned by the global object at 0x5544a4). Provisional.
class cStealthVictim {
public:
	int FUN_00481540();
	void FUN_00481570(cWeaponOwner* p_owner);
};

// Object at 0x5544a4 (a pointer): looks a racer up. Provisional.
class cUnk0x5544a4 {
public:
	cStealthVictim* FUN_00490130(int p_a);
};

// The stealth weapon ("Stealth Loop" / "Stealth Steal" sounds), 0x1b0 bytes. Created by hand, not
// through an object factory.
// VTABLE: LEGORACERS2 0x533df0 cObject
// VTABLE: LEGORACERS2 0x533da0 cMobileBody
class cStealth : public cWeapon {
public:
	cStealth(sGeneralMobileDesc* p_desc);
	~cStealth();

	void FUN_004a2f10();
	void FUN_004a2fe0();
	int VTable0x18(float p_time);
	int VTable0x50();
	float VTable0x54();
	void VTable0x58(int p_a);
	void VTable0x5c();
	void VTable0x60();

	void VTable0x3c(int p_name, int p_a);
	float FUN_0048e360(float p_a, float p_b, float p_t);

	int m_unk0x188;               // 0x188
	int m_unk0x18c;               // 0x18c
	cWeaponOwner* m_unk0x190;    // 0x190
	float m_unk0x194;             // timer 0x194
	int m_unk0x198;               // 0x198
	float m_unk0x19c;             // 0x19c
	float m_unk0x1a0;             // 0x1a0
	cStealthVictim* m_unk0x1a4;   // 0x1a4
	cSoundVoice* m_unk0x1a8;      // 0x1a8 "Stealth Loop"
	cSoundVoice* m_unk0x1ac;      // 0x1ac "Stealth Steal"
};

#endif // STEALTH_H
