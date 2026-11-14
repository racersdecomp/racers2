#ifndef BOULDERSPITTER_H
#define BOULDERSPITTER_H

#include "objectlist.h"
#include "random.h"

// Unit 0x46f720 - 0x46fab0: cBoulderSpitter, a game object that periodically spawns rock
// particles ("game data\common\effects\explosions\models\rock2.md2") around a point.

// A copy of the object description held by the object. Plain data apart from the constructor:
// the names are copied from temporaries (the arguments are evaluated right to left).
// SIZE 0x60
struct sObjectDescMember {
	sObjectDescMember(unsigned int p_flags, const sName24& p_name, const sName24& p_parentName)
	{
		m_flags = p_flags;
		*(sName24*) m_name = p_name;
		*(sName24*) m_parentName = p_parentName;
	}

	unsigned int m_flags;       // 0x00
	char m_name[0x18];          // 0x04
	char m_parentName[0x18];    // 0x1c
	sPlacementDesc m_placement; // 0x34
	char m_unk0x5c[4];          // 0x5c
};

// Random helpers shared by the units around 0x470000: inline copies of the generators' step
// (the generator is a singleton returned by FUN_004b99b0).
inline float FUN_inline_RandomFloat(cRandomFloat* p_r)
{
	p_r->m_seed = p_r->m_mul * p_r->m_seed + p_r->m_add;
	unsigned int bits = (p_r->m_mask & p_r->m_seed) | *(unsigned int*) &p_r->m_scale;
	return *(float*) &bits - 1.0f;
}

// Model cache (model.h in the main checkout has the full declarations; provisional here).
struct cModel {
	static cModel* FUN_004a7d40(const char* p_name, int p_collision, int p_unique, int p_unk);
};

class cModelCache {
public:
	int FUN_004a7a70(cModel* p_model);
};

extern cModelCache g_modelCache; // 0x579168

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

// The renderer g_unk0x549dfc as this unit uses it.
class cUnk0x549dfcSpitterView {
public:
	char m_unk0x00[0x4d0];
	int m_unk0x4d0; // 0x4d0 detail level
};

// Particle spawner at g_unk0x55449c->m_unk0x64 (not decompiled).
class cUnk0x474170 {
public:
	void FUN_00474170(sVec3* p_pos, int p_a, int p_b, cModel* p_model);
};

struct sUnk0x55449cSpitterView {
	char m_unk0x00[0x64];
	cUnk0x474170* m_unk0x64; // 0x64
};

extern sUnk0x55449cSpitterView* g_unk0x55449c;
extern float g_unk0x579114;


// SIZE 0xc4
// VTABLE: LEGORACERS2 0x532bcc
class cBoulderSpitter : public cObject {
public:
	cBoulderSpitter(sObjectDesc* p_desc); // 0x46f740

	void FUN_004a2f10();
	int VTable0x18(float p_time);
	void FUN_004a2fe0();

	sObjectDescMember m_desc2; // 0x58 copy of the description (its last field is the spawn rate)
	float m_timer;             // 0xb8
	float m_interval;          // 0xbc
	cModel* m_model;           // 0xc0
};

// VTABLE: LEGORACERS2 0x532c20
class cBoulderSpitterFactory : public cObjectFactory {
public:
	cBoulderSpitterFactory(const char* p_name) : cObjectFactory(p_name) {}

	cObject* FUN_004a3e60(int p_unused, sObjectDesc* p_desc);
};

#endif // BOULDERSPITTER_H
