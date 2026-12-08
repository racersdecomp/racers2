#ifndef UNK0X684_H
#define UNK0X684_H

#include "stubs.h"
#include "secondaryfxmanager.h"

// One entry of cEffectCameraShaker (0x34 bytes). Layout from the three writers (0x46ff90, 0x470000) and the
// update function 0x46fb50 (not decompiled): [0] kind (1..5), [1] position, [4] age, [5] lifetime,
// [6] ?, [7] / [8] size, [9] velocity, [12] ?.
// SIZE 0x34
struct sUnk0x684Item {
	int m_kind;        // 0x00
	Vector m_pos;       // 0x04
	float m_unk0x10;     // 0x10
	float m_unk0x14;     // 0x14
	float m_unk0x18;     // 0x18
	float m_unk0x1c;     // 0x1c
	float m_unk0x20;     // 0x20
	Vector m_vel;       // 0x24
	float m_unk0x30;     // 0x30
};

// The car object at cLegoRacer::m_unk0xa8 as this unit uses it: the object at +0x58 gives the position
// (virtual 0x14), +0x330 receives the summed push.
class cUnk0x684PosSource {
public:
	virtual void VTable0x00();
	virtual void VTable0x04();
	virtual void VTable0x08();
	virtual void VTable0x0c();
	virtual void VTable0x10();
	virtual Vector* VTable0x14(); // position
};

struct sUnk0x684Car {
	char m_unk0x00[0x58];
	cUnk0x684PosSource m_unk0x58; // 0x58
	char m_unk0x5c[0x330 - 0x5c];
	Vector m_unk0x330;             // 0x330 push from the entries
};

// The rumble device at cLegoRacer::m_unk0x1f0 (the controller device when it has force feedback).
class cUnk0x684Rumble {
public:
	virtual void VTable0x00();
	virtual void VTable0x04();
	virtual void VTable0x08();
	virtual void VTable0x0c();
	virtual void VTable0x10();
	virtual void VTable0x14();
	virtual void VTable0x18();
	virtual void VTable0x1c();
	virtual void VTable0x20();
	virtual void VTable0x24();
	virtual void VTable0x28();
	virtual void VTable0x2c();
	virtual void VTable0x30();
	virtual void VTable0x34();
	virtual void VTable0x38();
	virtual void VTable0x3c();
	virtual void VTable0x40(float p_a, float p_b, float p_c); // rumble
};

// The racer objects in sGameState::m_players (cLegoRacer) as this unit uses them.
struct sUnk0x684Kart {
	char m_unk0x00[0x68];
	int m_unk0x68;                 // 0x68 1: human player
	char m_unk0x6c[0xa8 - 0x6c];
	sUnk0x684Car* m_unk0xa8;       // 0xa8
	char m_unk0xac[0x1f0 - 0xac];
	cUnk0x684Rumble* m_unk0x1f0;   // 0x1f0
};

// Unit 0x46fab0 - 0x4700f0: a pool of up to 32 short-lived entries (no vtable). Its init and shut
// down are the folded empty function 0x479030. The class name is neutral on purpose.
// SIZE 0x684
class cEffectCameraShaker {
public:
	void Initialise(); // PS2 name (no PC body; return type not attested)
	void Shutdown(); // PS2 name (no PC body; return type not attested)
	cEffectCameraShaker() : m_count(0) {}

	void Update(float p_time); // update (not decompiled)
	void StartGlobalShake(float p_a, float p_b, float p_c);
	void MakeAShake(int p_kind, const Vector* p_pos, float p_a, float p_b, float p_c, float p_d);
	sUnk0x684Item* GetNextShake();   // allocate an entry, NULL when full
	void FUN_004700b0(int p_index);  // remove an entry (the last one takes its place)

	// Init and shut down: both 0x479030, the shared bare ret (annotated as
	// cSecondaryEffectsManager::Render), so they call that copy (effectsmanager.cpp).
	void FUN_00479030a() { ((cSecondaryEffectsManager*) this)->cSecondaryEffectsManager::Render(); }
	void FUN_00479030b() { ((cSecondaryEffectsManager*) this)->cSecondaryEffectsManager::Render(); }

	sUnk0x684Item m_items[32]; // 0x000
	int m_count;               // 0x680
};

#endif // UNK0X684_H
