#ifndef GEYSER_H
#define GEYSER_H

#include "effectsmanager.h"
#include "gmglobals.h"
#include "particlepool.h"
#include "objectfactory.h"

// Unit 0x4774e0 - 0x4780f0: cGeyserObject, a particle effect (the five-slot client interface of
// particlepool.h) that throws up to 128 particles in a fountain. Eight of them are created up front
// by cEffectGeyser (effectsmanager.h, the effects manager's m_unk0x7c); the object factory "cGeyser"
// (0x532f70) only starts the next free one from the description (0x477520).
// Textures: game data\common\textures\geyser01.tga - geyser04.tga

// A 4-byte colour as the update function handles it (local copies, byte fades, the dust puff colour).
struct sGeyserColor {
	sGeyserColor() {}
	sGeyserColor(unsigned char p_b, unsigned char p_g, unsigned char p_r, unsigned char p_a)
		: m_b(p_b), m_g(p_g), m_r(p_r), m_a(p_a)
	{
	}

	unsigned char m_b; // 0x00
	unsigned char m_g; // 0x01
	unsigned char m_r; // 0x02
	unsigned char m_a; // 0x03
};

// One particle of a geyser: the 0x68-byte node of the particle pool seen with this effect's use
// of its fields.
// SIZE 0x68
struct sGeyserParticle {
	float m_vel[3];            // 0x00 velocity per update
	sGeyserColor m_baseColor;  // 0x0c colour of the geyser
	Vector m_pos;               // 0x10
	sGeyserColor m_color;      // 0x1c current colour; the low byte is random at spawn, then fades
	sUnk0x67a318Tex m_tex;     // 0x20
	float m_unk0x34;           // 0x34
	float m_width;             // 0x38
	float m_height;            // 0x3c
	int m_unk0x40;             // 0x40
	int m_unk0x44;             // 0x44
	int m_unk0x48;             // 0x48
	float m_age;               // 0x4c
	float m_life;              // 0x50 above 0: alive
	float m_sideX;            // 0x54 sideways speed of this particle
	float m_sideZ;            // 0x58
	float m_ramp;              // 0x5c the geyser's ramp when the particle spawned
	cParticle* m_prev;  // 0x60
	cParticle* m_next;  // 0x64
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

	void GetParticles(const Vector* p_pos, sGeyserColor p_color, float p_strength); // start

	float m_ParticleLife;                 // 0x004 particle lifetime
	int m_state;                    // 0x008 0 idle, 1 rising, 2 full, 3 dying
	Vector m_pos;                    // 0x00c
	Vector m_unk0x18;                // 0x018
	sGeyserColor m_color;           // 0x024
	float m_strength;               // 0x028 upward speed at full strength
	float m_ramp;                   // 0x02c 0 - 1
	float m_timer;                  // 0x030 time in the full state
	float WaitingTime;                 // 0x034 time in the idle state
	cParticle* pParticles[0x80]; // 0x038
	sUnk0x67a318Tex m_tex[4];       // 0x238
	int m_texture[4];               // 0x288
};

// VTABLE: LEGORACERS2 0x532f70
class cRegisterGeyser : public cObjectFactory {
public:
	cRegisterGeyser(const char* p_name) : cObjectFactory(p_name) {}

	// FUNCTION: LEGORACERS2 0x477520
	cObject* MakeGameObj(int p_unused, sObjectDesc* p_desc)
	{
		char* desc = (char*) p_desc;
		g_unk0x55449c->m_unk0x7c->FUN_004780b0((const Vector*) (desc + 0x34), (const int*) (desc + 0x44), *(float*) (desc + 0x40));
		return (cObject*) 1;
	}
};

#endif // GEYSER_H
