#ifndef STARFX_H
#define STARFX_H

#include "Engine/Render/Particles.h"
#include "Engine/Core/maths.h"

// FloatToInt (hand-written fistp): maths.h.

// Unit 0x47a9c0 - 0x47ad60: a small effect that spawns star particles ("star.tga") from the
// particle pool. It has the same five-slot interface as the skidmark effect. The name is a guess.
// SIZE 0x7dc
// VTABLE: LEGORACERS2 0x532d14
class cEffectSparkles : public cEffectRenderer {
public:
	void FreeAllParticles(); // PS2 name (no PC body; return type not attested)
	cEffectSparkles() : m_Active(0) {} // inline in the effects manager's init

	void Initialise();        // 0x47a9e0 initialise
	int Update();         // VTable0x04: 0x47aa60 update
	void Render();        // VTable0x08: 0x47aba0 draw
	void RenderDirectly(void* p_a); // 0x47abc0 draw (sprites)
	void Shutdown();        // 0x47aa10 shut down

	void StartSparkle(Vector& p_pos); // spawn a star

	cParticle* m_pParticles[500]; // 0x04
	int m_Active;                    // 0x7d4
	int m_Texture;                      // 0x7d8
};

#endif // STARFX_H
