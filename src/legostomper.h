#ifndef LEGOSTOMPER_H
#define LEGOSTOMPER_H

#include "skeleton.h"
#include "soundmanager.h"
#include "sounddesc.h"

// Unit 0x4919c0 - 0x493450: cLegoStomperMech, a skeleton-animated Mars bonus-level mech (the name
// picks the model kind: BLUE / BEAST / HOPPER / TREX / STEG) that plays footstep sounds and kicks up
// dust at set animation times. Derives cSkeleton and overrides slots 4, 6, 7 and 0x50.

// The static sound descriptions in cLegoStomperMech::FUN_004a2f10 are destroyed at exit through an empty
// destructor (the original registers 14 trivial atexit handlers, 0x493160 - 0x493230).
struct sStomperSound : public sWeaponSoundDesc {
	sStomperSound(const sName24& p_owner, const sName24& p_name, const sFileName& p_file)
		: sWeaponSoundDesc(p_owner, p_name, p_file)
	{
	}
	~sStomperSound() {}
};

// One footstep: dust amount (0 = none), the sound played and the animation time that triggers it.
struct sStomperStep {
	float m_dust;           // 0x00
	cSoundVoice* m_sound;   // 0x04
	float m_time;           // 0x08
};

// SIZE 0x31c
// VTABLE: LEGORACERS2 0x53423c cObject
// VTABLE: LEGORACERS2 0x5341ec cMobileBody
class cLegoStomperMech : public cSkeleton {
public:
	cLegoStomperMech(sSkeletonDesc* p_desc); // 0x491a60, out of line

	void FUN_004a2f10();
	int VTable0x18(float p_time);
	void FUN_004a2fe0();
	int VTable0x50();

	int m_type;               // 0x2a4 1 BLUE, 2 HOPPER, 3 BEAST, 4 TREX, 5 STEG, 0 unknown
	int m_stepCount;          // 0x2a8
	int m_stepIndex;          // 0x2ac
	int m_unk0x2b0;           // 0x2b0
	sStomperStep m_steps[8];  // 0x2b4
	int m_wrapped;            // 0x314
	float m_wrapTime;         // 0x318
};

// VTABLE: LEGORACERS2 0x534290
class cLegoStomperMechFactory : public cObjectFactory {
public:
	cLegoStomperMechFactory(const char* p_name) : cObjectFactory(p_name) {}

	cObject* FUN_004a3e60(int p_unused, sObjectDesc* p_desc);
};

#endif // LEGOSTOMPER_H
