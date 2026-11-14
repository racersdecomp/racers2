#ifndef SMOKEPARTICLES_H
#define SMOKEPARTICLES_H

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

// The camera-like object at g_unk0x55449c->m_unk0x5c (not decompiled; 0x47b400 returns a random
// offset vector scaled by the argument).
class cUnk0x55449cCamera {
public:
	sVec3* FUN_0047b400(float p_scale);

	sVec3 m_pos;    // 0x00
	sVec3 m_oldPos; // 0x0c
	sVec3 m_unk0x18;
	sVec3 m_unk0x24;
};

// g_unk0x55449c as the units around 0x470000 use it.
struct sUnk0x55449cG13 {
	char m_unk0x00[0x5c];
	cUnk0x55449cCamera* m_unk0x5c; // 0x5c
	char m_unk0x60[4];
	class cUnk0x474170* m_unk0x64; // 0x64
};

extern sUnk0x55449cG13* g_unk0x55449c;

// 0.0f in the shared float constant pool (0x52f2f0); defined in stubs_g13.cpp so that it is loaded.
extern const float g_unk0x52f2f0;
extern const float g_unk0x52f440; // 3.0f

// The renderer g_unk0x549dfc (the slots used here; the others are placeholders).
class cUnk0x549dfcSmokeHook {
public:
	virtual void VTable0x00(int p_a, int p_b, void* p_client, int p_c) = 0;
};

class cUnk0x549dfcSmokeView {
public:
	virtual void VTable0x00() = 0;
	virtual void VTable0x04() = 0;
	virtual void VTable0x08() = 0;
	virtual void VTable0x0c() = 0;
	virtual void VTable0x10() = 0;
	virtual void VTable0x14() = 0;
	virtual void VTable0x18() = 0;
	virtual void VTable0x1c() = 0;
	virtual void VTable0x20() = 0;
	virtual void VTable0x24() = 0;
	virtual void VTable0x28() = 0;
	virtual void VTable0x2c() = 0;
	virtual void VTable0x30() = 0;
	virtual void VTable0x34() = 0;
	virtual void VTable0x38() = 0;
	virtual void VTable0x3c() = 0;
	virtual void VTable0x40() = 0;
	virtual void VTable0x44() = 0;
	virtual void VTable0x48() = 0;
	virtual void VTable0x4c() = 0;
	virtual void VTable0x50() = 0;
	virtual void VTable0x54() = 0;
	virtual void VTable0x58() = 0;
	virtual void VTable0x5c() = 0;
	virtual void VTable0x60() = 0;
	virtual void VTable0x64() = 0;
	virtual void VTable0x68() = 0;
	virtual void VTable0x6c() = 0;
	virtual void VTable0x70() = 0;
	virtual void VTable0x74() = 0;
	virtual void VTable0x78() = 0;
	virtual void VTable0x7c() = 0;
	virtual void VTable0x80() = 0;
	virtual void VTable0x84() = 0;
	virtual void VTable0x88() = 0;
	virtual void VTable0x8c() = 0;
	virtual void VTable0x90() = 0;
	virtual void VTable0x94() = 0;
	virtual void VTable0x98() = 0;
	virtual void VTable0x9c() = 0;
	virtual void VTable0xa0() = 0;
	virtual void VTable0xa4() = 0;
	virtual void VTable0xa8() = 0;
	virtual void VTable0xac() = 0;
	virtual void VTable0xb0() = 0;
	virtual void VTable0xb4() = 0;
	virtual void VTable0xb8() = 0;
	virtual void VTable0xbc() = 0;
	virtual void VTable0xc0() = 0;
	virtual void VTable0xc4() = 0;
	virtual void VTable0xc8() = 0;
	virtual void VTable0xcc() = 0;
	virtual void VTable0xd0() = 0;
	virtual void VTable0xd4() = 0;
	virtual void VTable0xd8() = 0;
	virtual void VTable0xdc() = 0;
	virtual void VTable0xe0() = 0;
	virtual void VTable0xe4() = 0;
	virtual void VTable0xe8() = 0;
	virtual void VTable0xec() = 0;
	virtual void VTable0xf0() = 0;
	virtual void VTable0xf4() = 0;
	virtual void VTable0xf8() = 0;
	virtual void VTable0xfc() = 0;
	virtual void VTable0x100() = 0;
	virtual void VTable0x104() = 0;
	virtual void VTable0x108() = 0;
	virtual void VTable0x10c() = 0;
	virtual void VTable0x110() = 0;
	virtual void VTable0x114() = 0;
	virtual void VTable0x118() = 0;
	virtual void VTable0x11c() = 0;
	virtual void VTable0x120() = 0;
	virtual void VTable0x124(int p_mode) = 0;
	virtual void VTable0x128() = 0;
	virtual void VTable0x12c() = 0;
	virtual void VTable0x130() = 0;
	virtual void VTable0x134() = 0;
	virtual void VTable0x138() = 0;
	virtual void VTable0x13c() = 0;
	virtual void VTable0x140() = 0;
	virtual void VTable0x144(int p_texture, int p_unk, float p_a, float p_b) = 0;
	virtual void VTable0x148(sUnk0x67a318Node* p_node) = 0;

	int FUN_004c0b70(const char* p_name, int p_a, int p_b, int p_c, int p_d); // load a texture
	void FUN_004c0ee0(int p_texture, int p_free);                            // release it

	char m_unk0x04[0x78];
	cUnk0x549dfcSmokeHook* m_unk0x7c; // 0x7c
};

// SIZE 0x40c
class cSmokeParticles {
public:
	virtual void FUN_00470110();       // slot 0: load the texture, no particles
	virtual int FUN_00470190();        // slot 1: update
	virtual void FUN_00470390();       // slot 2: draw (registers FUN_004703b0 with the renderer)
	virtual void FUN_004703b0(int p_a); // slot 3: the renderer's draw callback
	virtual void FUN_00470140();       // slot 4: free the particles and the texture

	int FUN_00470430(sVec3* p_pos, float p_life, unsigned int p_color); // add a particle
	void FUN_00470630(sVec3* p_center);                                 // ring of 64 particles
	int FUN_004706d0(sVec3* p_pos, float p_life, unsigned int p_color);

	sUnk0x67a318Node* m_particles[0x100]; // 0x004
	int m_count;                          // 0x404
	int m_texture;                        // 0x408
};

#endif // SMOKEPARTICLES_H
