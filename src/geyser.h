#ifndef GEYSER_H
#define GEYSER_H

#include "effectsmanager.h"

#include "gamemanager.h"
#include "particlepool.h"
#include "objectfactory.h"

// Unit 0x4774e0 - 0x4780f0: cGeyserObject, a particle effect (the five-slot client interface of
// particlepool.h) that throws up to 128 particles in a fountain. Eight of them are created up front
// by cEffectGeyser (effectsmanager.h, the effects manager's m_unk0x7c); the object factory "cGeyser"
// (0x532f70) only starts the next free one from the description (0x477520).
// Textures: game data\common\textures\geyser01.tga - geyser04.tga

// UNSURE-NAME: states of cGeyserObject::m_state, named after what the code does in each.
enum eGeyserState {
	tGeyserStateIdle = 0,
	tGeyserStateRising = 1,
	tGeyserStateFull = 2,
	tGeyserStateDying = 3
};

// SIZE 0x298
// VTABLE: LEGORACERS2 0x532f80
class cGeyserObject : public cEffectRenderer {
public:
	cGeyserObject(); // 0x477550, out of line (the effects manager creates the eight with an array new)

	void Initialise();        // 0x4775a0 init
	int Update();         // VTable0x04: 0x477830 update
	void Render();        // VTable0x08: 0x477f20 queue for drawing
	void RenderDirectly(void* p_a); // 0x477f50 draw
	void Shutdown();        // 0x4777a0 shut down

	void GetParticles(const Vector& p_pos, cBGRA p_color, float p_strength); // start

	float m_ParticleLife;                 // 0x004 particle lifetime
	eGeyserState m_state;                    // 0x008 0 idle, 1 rising, 2 full, 3 dying
	Vector m_pos;                    // 0x00c
	Vector m_spanVector;                // 0x018
	cBGRA m_color;           // 0x024
	float m_strength;               // 0x028 upward speed at full strength
	float m_ramp;                   // 0x02c 0 - 1
	float m_timer;                  // 0x030 time in the full state
	float WaitingTime;                 // 0x034 time in the idle state
	cParticle* pParticles[0x80]; // 0x038
	cTextureRect m_tex[4];       // 0x238
	int m_texture[4];               // 0x288
};

// VTABLE: LEGORACERS2 0x532f70
class cRegisterGeyser : public cObjectFactory {
public:
	cRegisterGeyser(const char* p_name) : cObjectFactory(p_name) {}

	// PS2 object description for the geyser factory: the common head followed by the effect fields
	// MakeGameObj reads. UNSURE-NAME (no PS2 type name found).
	struct sInitGeyser : sInitCObject {
		Vector m_pos;     // 0x34
		float m_strength; // 0x40
		cBGRA m_color;    // 0x44
	};

	// FUNCTION: LEGORACERS2 0x477520
	cObject* MakeGameObj(int p_unused, void* p_desc)
	{
		sInitGeyser* desc = (sInitGeyser*) p_desc;
		gTheGameManager.m_pEffectsManager->m_pGeysers->FUN_004780b0(&desc->m_pos, &desc->m_color, desc->m_strength); // PS2? cRegisterGeyser::MakeGameObj
		return (cObject*) 1;
	}
};

extern cObjectFactory* g_unk0x5477e0;

#endif // GEYSER_H
