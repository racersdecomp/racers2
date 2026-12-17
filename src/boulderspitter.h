#ifndef BOULDERSPITTER_H
#define BOULDERSPITTER_H

#include "objectlist.h"
#include "objectfactory.h"

class cModel;

// Unit 0x46f720 - 0x46fab0: cBoulderSpitter, a game object that periodically spawns rock
// particles ("game data\common\effects\explosions\models\rock2.md2") around a point.

// Parameters of a cBoulderSpitter in its description: where sInitAtomPhysics has the rotation,
// CoF, CoR and surface index. Offsets are relative to the description (0x98 = m_rot.m_x on the object).
struct sBoulderSpitterParams {
	float m_unk0x00;  // 0x98 (unused)
	Vector m_center;   // 0x9c
	float m_radius;   // 0xa8
	float m_unk0x14;    // 0xac
	float m_unk0x18;    // 0xb0
	float m_rate;     // 0xb4 (sObjectDesc::m_unk0x5c)
};

// Description of a cBoulderSpitter; the object also keeps a copy of it (m_desc2). UNSURE-NAME: PS2 names no
// cBoulderSpitter ctor or desc type; sInit<Class> deriving sInitCObject is the PS2 pattern (was the stand-in
// sObjectDescMember, op168). Plain data apart from the constructor:
// the constructor takes plain strings and passes String24 temporaries (evaluated right to left) to
// an inline Set - its `this` is computed before the temporaries and held across their constructors
// (0x46f740: `lea ebp,[ebx+0x58]` before the first String24 call; b103).
// The description's tail is the boulder parameters, not a rotation / scale.
// SIZE 0x60
struct sInitBoulderSpitter : public sInitCObject {
	sInitBoulderSpitter(const cObjectControl& p_state, const char* p_name, const char* p_parentName)
		: sInitCObject(p_state, &String24(p_name), &String24(p_parentName))
	{
	}

	Vector m_pos;                   // 0x34 the placement position (sInitAtomPhysics::m_pos)
	sBoulderSpitterParams m_params; // 0x40
};

// Model cache: cModel, cModelCache, ModelTracker (model.h).

// Particle spawner at gTheGameManager.m_pEffectsManager->m_unk0x64: cExplosionManager::InitiateVolanicBoulder (effectsmanager.h).


// SIZE 0xc4
// VTABLE: LEGORACERS2 0x532bcc
class cBoulderSpitter : public cObject {
public:
	void Render() {}
	cBoulderSpitter(sInitBoulderSpitter* p_desc); // 0x46f740

	void InitialiseObject();
	int UpdateObject(float p_time); // VTable0x18
	void ShutDownObject();

	sInitBoulderSpitter m_desc2; // 0x58 copy of the description (its last field is the spawn rate)
	float m_timer;             // 0xb8
	float m_interval;          // 0xbc
	cModel* m_model;           // 0xc0
public: // PS2-DECL block: PS2 method names; return types unknown (void placeholder), all UNSURE-SIG
};

// VTABLE: LEGORACERS2 0x532c20
class cRegisterBoulderSpitter : public cObjectFactory {
public:
	cRegisterBoulderSpitter(const char* p_name) : cObjectFactory(p_name) {}

	// FUNCTION: LEGORACERS2 0x46fa80
	cObject* MakeGameObj(int p_unused, void* p_desc) { return new cBoulderSpitter((sInitBoulderSpitter*) p_desc); }
};

extern cObjectFactory* pRegisterBoulderSpitter;

extern cRegisterBoulderSpitter g_boulderSpitterFactory;

#endif // BOULDERSPITTER_H
