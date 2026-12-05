#ifndef SMOKEPARTICLES_H
#define SMOKEPARTICLES_H

#include "effectsmanager.h"
#include "engineconsts.h"
#include "particlepool.h"
#include "random.h"

// Unit 0x4700f0 - 0x4706f0: a set of up to 256 particles from the pool g_unk0x67a318 that are
// drawn with "game data\common\effects\common\textures\smoke1.tga" (dust / smoke puffs). The
// object is embedded in the game object whose factory is in the next unit (0x470710 constructs
// the vtable pointer, so no constructor is here). The vtable (0x532d28) is shaped like the
// particle manager's client interface: slot 1 updates, slot 2 draws. The names are guesses.

// Colour as four bytes (the order is that of the packed value).
union sSmokeColor {
	unsigned int m_value;
	unsigned char m_bytes[4];
};

// g_unk0x55449c is the effects manager (cEffectsManager, effectsmanager.h); its m_unk0x5c (cEffectWind)
// is the camera-like object whose 0x47b400 returns a random offset vector scaled by the argument.
// The renderer gpRenderer is used as cUnk0x549dfcEffectView (effectsmanager.h).

// SIZE 0x40c
// VTABLE: LEGORACERS2 0x532d28
class cEffectCarSmoke : public cUnk0x67a318Client {
public:
	cEffectCarSmoke() : m_count(0) {} // inline in the effects manager's init

	void Initialise();        // 0x470110 slot 0: load the texture, no particles
	int Update();         // VTable0x04: 0x470190 slot 1: update
	void Render();        // VTable0x08: 0x470390 slot 2: draw (registers VTable0x0c with the renderer)
	void RenderDirectly(int p_a); // 0x4703b0 slot 3: the renderer's draw callback
	void Shutdown();        // 0x470140 slot 4: free the particles and the texture

	int StartSmokeParticle(Vector* p_pos, float p_life, unsigned int p_color); // add a particle
	void MakeSmokeCloud(Vector* p_center);                                 // ring of 64 particles
	int FUN_004706d0(Vector* p_pos, float p_life, unsigned int p_color);

	cParticle* m_particles[0x100]; // 0x004
	int m_count;                          // 0x404
	int m_texture;                        // 0x408
};

#endif // SMOKEPARTICLES_H
