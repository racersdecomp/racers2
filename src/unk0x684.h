#ifndef UNK0X684_H
#define UNK0X684_H

#include "secondaryfxmanager.h"

class cLegoRacer;

// sCamShake::m_type. Global shakes act on one racer (or all), local ones at a position within reach; a
// constant shake keeps its strength, a fading one decays with its remaining time. UNSURE-NAME
enum eShakeKind {
	tShakeGlobalFading = 1,
	tShakeGlobalConstant = 2,
	tShakeLocalFading = 3,
	tShakeLocalConstant = 4
};

// One camera shake of cEffectCameraShaker (PS2 sCamShake; member names from the PS2 debug layout).
// SIZE 0x34
struct sCamShake {
	int m_type;            // 0x00 eShakeKind
	Vector m_pos;          // 0x04 centre of a local shake
	float m_ttl;           // 0x10 lifetime
	float m_timeLeft;      // 0x14
	float m_radius;        // 0x18 reach of a local shake
	float m_initialMag;    // 0x1c
	float m_currentMag;    // 0x20 fades from m_initialMag over the lifetime
	Vector m_shaker;       // 0x24 current camera offset (random walk, damped)
	cLegoRacer* m_exclude; // 0x30 the racer passed in (PS2 pExclude; no reader decompiled)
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
	sCamShake* GetNextShake();   // allocate an entry, NULL when full
	void StopAShake(int p_index);  // remove an entry (the last one takes its place)

	// Init and shut down: both 0x479030, the shared bare ret (annotated as
	// cSecondaryEffectsManager::Render), so they call that copy (effectsmanager.cpp).
	void FUN_00479030a() { ((cSecondaryEffectsManager*) this)->cSecondaryEffectsManager::Render(); }
	void FUN_00479030b() { ((cSecondaryEffectsManager*) this)->cSecondaryEffectsManager::Render(); }

	sCamShake m_items[32]; // 0x000
	int m_count;               // 0x680
};

#endif // UNK0X684_H
