#ifndef PARTICLEPOOL_H
#define PARTICLEPOOL_H

#include "objectlist.h"
#include "overlay.h" // sVec2 (its constructor 0x409190 is a shared COMDAT)

// Unit 0x4bd250 - 0x4bd5cc: a cObject (type category 7) at 0x67a318 that owns a pool of 4000
// 0x68-byte nodes and up to 16 registered clients that it updates (VTable0x18) and draws
// (VTable0x30). Callers (e.g. the smoke code that loads "game data/common/textures/Smoke...")
// take nodes from the pool and fill in position, velocity and colour, so these are most likely
// particles; the names here stay neutral.

// Callers fill it with a texture handle and the coordinates (0, 1), (1, 0).
// SIZE 0x14
struct sUnk0x67a318Tex {
	sUnk0x67a318Tex() : m_unk0x00(0) {}
	sUnk0x67a318Tex(int p_tex, const sVec2& p_a, const sVec2& p_b) : m_unk0x00(p_tex)
	{
		m_unk0x04[0] = p_a;
		m_unk0x04[1] = p_b;
	}

	int m_unk0x00;                 // 0x00
	sVec2 m_unk0x04[2];            // 0x04 texture coordinates
};

struct sColorBGRA;

// PS2 name cParticle (Particles.cpp; the pool is cParticleManager)
// SIZE 0x68
class cParticle {
public:
	cParticle() : m_prev(0), m_next(0) {}

	void FUN_0048b0c0(sColorBGRA p_color); // sets the colour at 0x1c

	void FUN_inline_SetSize(float p_w, float p_h)
	{
		m_unk0x38 = p_w;
		m_unk0x3c = p_h;
	}
	// Sizes read by value: the renderer's particle setup receives them through the FPU.
	float FUN_inline_GetXSize() const { return m_unk0x38; }
	float FUN_inline_GetMaxSize() const { return m_unk0x34; }

	Vector m_unk0x00;           // 0x00
	unsigned int m_unk0x0c;    // 0x0c base colour (the effects fade it into m_unk0x1c)
	Vector m_unk0x10;           // 0x10
	unsigned int m_unk0x1c;    // 0x1c colour
	sUnk0x67a318Tex m_unk0x20; // 0x20
	float m_unk0x34;           // 0x34
	float m_unk0x38;           // 0x38
	float m_unk0x3c;           // 0x3c
	int m_unk0x40;             // 0x40
	float m_unk0x44;           // 0x44 PS2 ZBias (depth bias)
	int m_unk0x48;             // 0x48
	union {
		int m_unk0x4c;         // 0x4c age (dust puffs)
		float m_unk0x4cf;      // 0x4c (flares)
	};
	float m_unk0x50;           // 0x50
	int m_unk0x54;             // 0x54
	char m_unk0x58[0x08];      // 0x58
	cParticle* m_prev;  // 0x60
	cParticle* m_next;  // 0x64
};

// PS2 cEffectRenderer (size 4, vptr only): the common base of the effect renderers the particle manager
// registers (RegisterRenderer). The effects manager calls all five slots, the pool calls Update and Render.
// Its empty inline ctor is a nested inline site of the derived ctors (cFxClient, fxclients.h).
// VTABLE: LEGORACERS2 0x532a3c
class cEffectRenderer {
public:
	cEffectRenderer() {}
	virtual void Initialise() = 0;        // init
	virtual int Update() = 0;         // VTable0x04: update
	virtual void Render() = 0;        // VTable0x08: queue for drawing
	// FUNCTION: LEGORACERS2 0x403930 FOLDED
	virtual void RenderDirectly(void* p_a) {}   // draw (called back by the render queue); empty (0x403930) in the original base
	virtual void Shutdown() = 0;        // shut down
};

// 32-bit particle colour (0xAARRGGBB). profile.h's cRGBA names the bytes r, g, b, a.
struct sColorBGRA {
	sColorBGRA() {}
	sColorBGRA(unsigned char p_b, unsigned char p_g, unsigned char p_r, unsigned char p_a) : m_b(p_b), m_g(p_g), m_r(p_r), m_a(p_a) {}
	// From a packed 0xAARRGGBB value: one dword store (the shockwave sparks' 0xffff8000, 0x48ae20; the PS2 caller
	// also stores the packed word into the temporary).
	sColorBGRA(unsigned int p_packed) { *(unsigned int*) this = p_packed; }
	// A user copy constructor: the original builds by-value colour arguments in the argument slot
	// (push ecx; mov eax, esp; byte stores), which VC6 does only for a class with one (0x4cf2b0).
	sColorBGRA(const sColorBGRA& p_o) { *(unsigned int*) this = *(const unsigned int*) &p_o; }

	// From four bytes in R, G, B, A order (description data).
	void FUN_inline_SetRGBA(const unsigned char* p_rgba)
	{
		m_r = p_rgba[0];
		m_g = p_rgba[1];
		m_b = p_rgba[2];
		m_a = p_rgba[3];
	}

	// Scales all four channels by p_scale / 256.
	void FUN_inline_Scale(unsigned int p_scale)
	{
		m_r = (m_r * p_scale) >> 8;
		m_g = (m_g * p_scale) >> 8;
		m_b = (m_b * p_scale) >> 8;
		m_a = (m_a * p_scale) >> 8;
	}

	unsigned char m_b; // 0x00
	unsigned char m_g; // 0x01
	unsigned char m_r; // 0x02
	unsigned char m_a; // 0x03
};

// Clamps to 0 - 255 (the sign is tested with a mask in the original).
inline unsigned int FUN_inline_ClampByte(unsigned int p_value)
{
	if (p_value & 0x80000000) {
		return 0;
	}
	if (p_value > 0xff) {
		return 0xff;
	}
	return p_value;
}

// VTABLE: LEGORACERS2 0x53632c
// SIZE 0xa8
class cParticleManager : public cObject {
public:
	// FUNCTION: LEGORACERS2 0x403910 FOLDED
	int VTable0x14() { return 0; }
	cParticleManager() : cObject(7, 0, 0), m_count(0), m_pool(0) {}
	void FUN_00479030(); // empty on PC (FOLDED; FUN_004e7080 calls it)

	void InitialiseObject();                 // vtable+0x10
	int UpdateObject(float p_time);        // VTable0x18: vtable+0x18
	void ShutDownObject();                 // vtable+0x1c
	void Render();                  // vtable+0x30
	virtual int GetObjectSize();            // vtable+0x50

	void RegisterRenderer(cEffectRenderer* p_client);
	void UnregisterRenderer(cEffectRenderer* p_client);
	cParticle* GetParticle();
	void FreeParticle(cParticle* p_node);

	int m_count;                         // 0x58
	cEffectRenderer* m_clients[16];   // 0x5c
	cParticle* m_pool;            // 0x9c
	cParticle* m_used;            // 0xa0
	cParticle* m_free;            // 0xa4
};

extern cParticleManager g_unk0x67a318;

#endif // PARTICLEPOOL_H
