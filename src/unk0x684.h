#ifndef UNK0X684_H
#define UNK0X684_H

#include "stubs.h"
#include "secondaryfxmanager.h"

// One entry of cUnk0x684 (0x34 bytes). Layout from the three writers (0x46ff90, 0x470000) and the
// update function 0x46fb50 (not decompiled): [0] kind (1..5), [1] position, [4] age, [5] lifetime,
// [6] ?, [7] / [8] size, [9] velocity, [12] ?.
// SIZE 0x34
struct sUnk0x684Item {
	int m_kind;        // 0x00
	sVec3 m_pos;       // 0x04
	float m_unk0x10;     // 0x10
	float m_unk0x14;     // 0x14
	float m_unk0x18;     // 0x18
	float m_unk0x1c;     // 0x1c
	float m_unk0x20;     // 0x20
	sVec3 m_vel;       // 0x24
	float m_unk0x30;     // 0x30
};

// Unit 0x46fab0 - 0x4700f0: a pool of up to 32 short-lived entries (no vtable). Its init and shut
// down are the folded empty function 0x479030. The class name is neutral on purpose.
// SIZE 0x684
class cUnk0x684 {
public:
	cUnk0x684() : m_count(0) {}

	void FUN_0046fb50(float p_time); // update (not decompiled)
	void FUN_0046ff90(float p_a, float p_b, float p_c);
	void FUN_00470000(int p_kind, const sVec3* p_pos, float p_a, float p_b, float p_c, float p_d);
	sUnk0x684Item* FUN_00470090();   // allocate an entry, NULL when full
	void FUN_004700b0(int p_index);  // remove an entry (the last one takes its place)

	// Init and shut down: both 0x479030, the shared bare ret (annotated as
	// cSecondaryFXManager::FUN_004aa790), so they call that copy (effectsmanager.cpp).
	void FUN_00479030a() { ((cSecondaryFXManager*) this)->cSecondaryFXManager::FUN_004aa790(); }
	void FUN_00479030b() { ((cSecondaryFXManager*) this)->cSecondaryFXManager::FUN_004aa790(); }

	sUnk0x684Item m_items[32]; // 0x000
	int m_count;               // 0x680
};

#endif // UNK0X684_H
