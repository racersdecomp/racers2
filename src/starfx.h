#ifndef STARFX_H
#define STARFX_H

#include "particlepool.h"
#include "rendererview.h"
#include "maths.h"

// Texture coordinate pair built from two float parameters.
// The coordinate pair and texture record with inline (empty) constructors, laid out like
// particlepool.h's sVec2 / sUnk0x67a318Tex (whose sVec2 has the out-of-line 0x409190 constructor).
struct sUnk0x67a318Pair {
	sUnk0x67a318Pair() {}

	float m_unk0x00; // 0x00
	float m_unk0x04; // 0x04
};

struct sStarTex {
	sStarTex() : m_unk0x00(0) {}

	int m_unk0x00;                 // 0x00
	sUnk0x67a318Pair m_unk0x04[2]; // 0x04
};

inline sUnk0x67a318Pair FUN_inline_Pair(float p_u, float p_v)
{
	sUnk0x67a318Pair p;
	p.m_unk0x00 = p_u;
	p.m_unk0x04 = p_v;
	return p;
}

inline sStarTex FUN_inline_MakeTex(int p_handle, sUnk0x67a318Pair p_a, sUnk0x67a318Pair p_b)
{
	sStarTex t;
	t.m_unk0x00 = p_handle;
	t.m_unk0x04[0] = p_a;
	t.m_unk0x04[1] = p_b;
	return t;
}

// FUN_inline_FloatToInt (hand-written fistp): maths.h.

// Colour dword (b, g, r, a in memory order).
struct sStarColor {
	unsigned char m_b;
	unsigned char m_g;
	unsigned char m_r;
	unsigned char m_a;
};

// A float argument passed through an inline function's parameter is stored to the stack with fld /
// fstp before the call.
inline void FUN_inline_SetSpriteState(int p_tex, int p_mode, float p_a, float p_b)
{
	((cRendererView*) gpRenderer)->VTable0x144(p_tex, p_mode, p_a, p_b);
}

// Unit 0x47a9c0 - 0x47ad60: a small effect that spawns star particles ("star.tga") from the
// particle pool. It has the same five-slot interface as the skidmark effect. The name is a guess.
// SIZE 0x7dc
// VTABLE: LEGORACERS2 0x532d14
class cEffectSparkles : public cUnk0x67a318Client {
public:
	void FreeAllParticles(); // PS2 name (no PC body; return type not attested)
	cEffectSparkles() : m_count(0) {} // inline in the effects manager's init

	void Initialise();        // 0x47a9e0 initialise
	int Update();         // VTable0x04: 0x47aa60 update
	void Render();        // VTable0x08: 0x47aba0 draw
	void RenderDirectly(int p_a); // 0x47abc0 draw (sprites)
	void Shutdown();        // 0x47aa10 shut down

	void StartSparkle(const Vector* p_pos); // spawn a star

	cParticle* m_nodes[500]; // 0x04
	int m_count;                    // 0x7d4
	int m_tex;                      // 0x7d8
};

#endif // STARFX_H
