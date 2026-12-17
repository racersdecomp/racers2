#ifndef UNK0X684_H
#define UNK0X684_H

#include "secondaryfxmanager.h"

// One entry of cEffectCameraShaker (0x34 bytes). Layout from the three writers (0x46ff90, 0x470000) and the
// update function 0x46fb50 (not decompiled): [0] kind (1..5), [1] position, [4] age, [5] lifetime,
// [6] ?, [7] / [8] size, [9] velocity, [12] ?.
// SIZE 0x34
class cLegoRacer;

// sUnk0x684Item::m_kind. Global shakes act on one racer (or all), local ones at a position within reach; a
// constant shake keeps its strength, a fading one decays with its remaining time. UNSURE-NAME
enum eShakeKind {
	tShakeGlobalFading = 1,
	tShakeGlobalConstant = 2,
	tShakeLocalFading = 3,
	tShakeLocalConstant = 4
};

struct sUnk0x684Item {
	int m_kind;        // 0x00
	Vector m_pos;       // 0x04
	float m_unk0x10;     // 0x10
	float m_unk0x14;     // 0x14
	float m_unk0x18;     // 0x18
	float m_unk0x1c;     // 0x1c
	float m_unk0x20;     // 0x20
	Vector m_vel;       // 0x24
	cLegoRacer* m_unk0x30; // 0x30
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
	void StartGlobalShake(float p_a, float p_b, cLegoRacer* p_c);
	void MakeAShake(int p_kind, Vector& p_pos, float p_a, float p_b, float p_c, cLegoRacer* p_d);
	sUnk0x684Item* GetNextShake();   // allocate an entry, NULL when full
	void StopAShake(int p_index);  // remove an entry (the last one takes its place)

	// Init and shut down: both 0x479030, the shared bare ret (annotated as
	// cSecondaryEffectsManager::Render), so they call that copy (effectsmanager.cpp).
	void FUN_00479030a() { ((cSecondaryEffectsManager*) this)->cSecondaryEffectsManager::Render(); }
	void FUN_00479030b() { ((cSecondaryEffectsManager*) this)->cSecondaryEffectsManager::Render(); }

	sUnk0x684Item m_items[32]; // 0x000
	int m_count;               // 0x680
};

#endif // UNK0X684_H
