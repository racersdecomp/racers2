#ifndef BOULDERSPITTER_H
#define BOULDERSPITTER_H

#include "objectlist.h"
#include "random.h"
#include "smokeparticles.h"
#include "model.h"

// Unit 0x46f720 - 0x46fab0: cBoulderSpitter, a game object that periodically spawns rock
// particles ("game data\common\effects\explosions\models\rock2.md2") around a point.

extern char g_unk0x553888[]; // 4 bytes, empty name

// A copy of the object description held by the object. Plain data apart from the constructor:
// the constructor takes plain strings and passes String24 temporaries (evaluated right to left) to
// an inline Set - its `this` is computed before the temporaries and held across their constructors
// (0x46f740: `lea ebp,[ebx+0x58]` before the first String24 call; b103).
// SIZE 0x60
struct sObjectDescMember {
	void Set(unsigned int p_flags, const String24& p_name, const String24& p_parentName)
	{
		m_flags = p_flags;
		*(String24*) m_name = p_name;
		*(String24*) m_parentName = p_parentName;
	}
	sObjectDescMember(unsigned int p_flags, const char* p_name, const char* p_parentName)
	{
		Set(p_flags, String24(p_name), String24(p_parentName));
	}

	unsigned int m_flags;       // 0x00
	char m_name[0x18];          // 0x04
	char m_parentName[0x18];    // 0x1c
	sPlacementDesc m_placement; // 0x34
	char m_unk0x5c[4];          // 0x5c
};

// Random helpers shared by the units around 0x470000: inline copies of the generators' step
// (the generator is a singleton returned by GetRandomWrapper).
inline float FUN_inline_RandomFloat(cRandomFloat* p_r)
{
	p_r->m_seed = p_r->m_mul * p_r->m_seed + p_r->m_add;
	unsigned int bits = (p_r->m_mask & p_r->m_seed) | *(unsigned int*) &p_r->m_scale;
	return *(float*) &bits - 1.0f;
}

// Model cache: cModel, cModelCache, ModelTracker (model.h).

inline unsigned int FUN_inline_RandomInt(cRandomInt* p_r)
{
	unsigned int seed = p_r->m_seed * p_r->m_mul + p_r->m_add;
	p_r->m_seed = seed;
	return seed;
}

// The same with the multiplication operands the other way round.
inline float FUN_inline_RandomFloat2(cRandomFloat* p_r)
{
	p_r->m_seed = p_r->m_mul * p_r->m_seed + p_r->m_add;
	unsigned int bits = (p_r->m_mask & p_r->m_seed) | *(unsigned int*) &p_r->m_scale;
	return *(float*) &bits - 1.0f;
}

// The renderer gpRenderer as this unit uses it.
class cUnk0x549dfcSpitterView {
public:
	char m_unk0x00[0x4d0];
	int m_unk0x4d0; // 0x4d0 detail level
};

// Particle spawner at g_unk0x55449c->m_unk0x64: cExplosionManager::InitiateVolanicBoulder (effectsmanager.h).


extern float g_unk0x579114;


// SIZE 0xc4
// VTABLE: LEGORACERS2 0x532bcc
class cBoulderSpitter : public cObject {
public:
	void Render() {}
	cBoulderSpitter(sObjectDesc* p_desc); // 0x46f740

	void InitialiseObject();
	int UpdateObject(float p_time); // VTable0x18
	void ShutDownObject();

	sObjectDescMember m_desc2; // 0x58 copy of the description (its last field is the spawn rate)
	float m_timer;             // 0xb8
	float m_interval;          // 0xbc
	cModel* m_model;           // 0xc0
};

// VTABLE: LEGORACERS2 0x532c20
class cRegisterBoulderSpitter : public cObjectFactory {
public:
	cRegisterBoulderSpitter(const char* p_name) : cObjectFactory(p_name) {}

	// FUNCTION: LEGORACERS2 0x46fa80
	cObject* MakeGameObj(int p_unused, sObjectDesc* p_desc) { return new cBoulderSpitter(p_desc); }
};

#endif // BOULDERSPITTER_H
