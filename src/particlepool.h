#ifndef PARTICLEPOOL_H
#define PARTICLEPOOL_H

#include "objectlist.h"
#include "overlay.h" // sVec2 (its constructor 0x409190 is a shared COMDAT)
#include "bgra.h"    // cBGRA (cParticle Colour / ColourStore)

// Unit 0x4bd250 - 0x4bd5cc: a cObject (type category 7) at 0x67a318 that owns a pool of 4000
// 0x68-byte nodes and up to 16 registered clients that it updates (VTable0x18) and draws
// (VTable0x30). Callers (e.g. the smoke code that loads "game data/common/textures/Smoke...")
// take nodes from the pool and fill in position, velocity and colour, so these are most likely
// particles; the names here stay neutral.

// PS2 name cParticle (Particles.cpp; the pool is cParticleManager)
// SIZE 0x68
class cParticle {
public:
	cParticle() : m_prev(0), m_next(0) {}

	// Inline colour setter (PS2 inlines it everywhere). VC6 does not inline an inline function whose by-value class
	// argument comes from an implicit conversion and builds that argument in the argument slot: the three callers
	// that pass a plain value (shockwave 0xffff8000, waterfall 0) call this out-of-line copy (shockwave.cpp's COMDAT).
	// FUNCTION: LEGORACERS2 0x48b0c0
	void FUN_0048b0c0(cBGRA p_color) { m_colour = p_color; }
	const cBGRA& GetColourStore() const { return m_colourStore; } // base colour the effects fade from
	Vector& GetPosition() { return m_position; } // PS2 Position; by reference: the effects read and write through it (acs2: the geyser update needs the write sites)
	Vector& GetVelocity() { return m_velocity; } // PS2 Velocity

	void FUN_inline_SetSize(float p_w, float p_h)
	{
		m_xSize = p_w;
		m_ySize = p_h;
	}
	// Sizes read by value: the renderer's particle setup receives them through the FPU.
	float FUN_inline_GetXSize() const { return m_xSize; }
	float FUN_inline_GetMaxSize() const { return m_maxSize; }

	Vector m_velocity;           // 0x00
	cBGRA m_colourStore;       // 0x0c PS2 ColourStore: base colour (the effects fade it into m_colour)
	Vector m_position;           // 0x10
	cBGRA m_colour;            // 0x1c PS2 Colour
	cTextureRect m_texture; // 0x20
	float m_maxSize;           // 0x34
	float m_xSize;           // 0x38
	float m_ySize;           // 0x3c
	int m_angle;             // 0x40
	float m_zBias;           // 0x44 PS2 ZBias (depth bias)
	int m_transparency;             // 0x48
	// PS2 DWARF: an anonymous union of five per-effect user slots (PS2 UserFloats / UserInts); each effect
	// gives them its own meaning (age, life, state, size, ...).
	union {
		float m_userFloats[5]; // 0x4c
		int m_userInts[5];     // 0x4c
	};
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
	int ReInitialisable() { return 0; } // VTable0x14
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

extern cParticleManager gParticleManager;

#endif // PARTICLEPOOL_H
