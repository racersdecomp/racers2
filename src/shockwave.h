#ifndef SHOCKWAVE_H
#define SHOCKWAVE_H

#include "weapon.h"
#include "sounddesc.h"
#include "particlepool.h"
#include "effectsmanager.h"
#include "model.h"

// Unit 0x489a10 - 0x48b490: the shockwave weapon (sounds "SWCharge", "SWFire", "SWRumble"; kind 2 at
// +0x180). Created by hand like the other weapons (the constructor 0x489ae0 has one caller, in the
// weapon spawner), not through an object factory. It is a cWeapon subclass of 0x6bc bytes with two
// embedded effect objects that follow the five-slot effect interface (cUnk0x67a318Client): a
// 250 particle "spark" emitter at 0x194 (vtable 0x533b84) and a ring of up to six expanding
// shockwave quads at 0x5b4 (vtable 0x533b70). All names are guesses from behaviour.

// One of the six shockwave rings queued for drawing by the ring effect (0x1c bytes).
// SIZE 0x1c
struct sShockRingEntry {
	Vector m_unk0x00;     // 0x00 position
	unsigned int m_unk0x0c; // 0x0c noise phase
	float m_unk0x10;     // 0x10 half size
	float m_unk0x14;     // 0x14 radius
	float m_unk0x18;     // 0x18 height
};

// Vertex buffer of the ring mesh, with the slots this unit uses (renderer object).
class cShockVB {
public:
	virtual void VTable0x00();
	virtual int VTable0x04(int p_a, int p_b, int p_c, int p_d); // lock
	virtual void VTable0x08(int p_a);                           // unlock
	virtual void VTable0x0c();
	virtual void VTable0x10();
	virtual void VTable0x14();
	virtual void VTable0x18();
	virtual void VTable0x1c(int p_a);
	virtual void VTable0x20();
	virtual void VTable0x24();
	virtual void VTable0x28();
	virtual void VTable0x2c();
	virtual void VTable0x30();
	virtual void VTable0x34();
	virtual void VTable0x38();
	virtual void VTable0x3c();
	virtual void VTable0x40();
	virtual void VTable0x44();
	virtual void VTable0x48();
	virtual void VTable0x4c(int p_a);        // seek
	virtual void VTable0x50();               // next vertex
	virtual void VTable0x54();
	virtual void VTable0x58();
	virtual void VTable0x5c();
	virtual void VTable0x60();
	virtual void VTable0x64();
	virtual void VTable0x68();
	virtual void VTable0x6c();
	virtual void VTable0x70();
	virtual void VTable0x74();
	virtual void VTable0x78(const Vector* p_pos);          // set position
	virtual void VTable0x7c();
	virtual void VTable0x80();
	virtual void VTable0x84();
	virtual void VTable0x88();
	virtual void VTable0x8c();
	virtual void VTable0x90(int p_a, const float* p_uv);  // set texture coordinates
};

// The renderer gpRenderer with the slots the ring creation needs (model.h's view has the
// vertex buffer factory with three parameters).
class cShockRenderer {
public:
	virtual void VTable0x00();
	virtual void VTable0x04();
	virtual void VTable0x08();
	virtual void VTable0x0c();
	virtual void VTable0x10();
	virtual void VTable0x14();
	virtual void VTable0x18();
	virtual void VTable0x1c();
	virtual void VTable0x20();
	virtual void VTable0x24();
	virtual void VTable0x28();
	virtual void VTable0x2c();
	virtual void VTable0x30();
	virtual void VTable0x34();
	virtual void VTable0x38();
	virtual void VTable0x3c();
	virtual void VTable0x40();
	virtual cShockVB* VTable0x44(int p_a, int p_b, int p_c, int p_d); // create a vertex buffer
	virtual void VTable0x48(cRenderGroup* p_mesh);
	virtual void VTable0x4c();
	virtual void VTable0x50();
	virtual void VTable0x54();
	virtual void VTable0x58();
	virtual void VTable0x5c();
	virtual void VTable0x60();
	virtual void VTable0x64();
	virtual void VTable0x68();
	virtual void VTable0x6c();
	virtual void VTable0x70();
	virtual void VTable0x74();
	virtual void VTable0x78();
	virtual void VTable0x7c();
	virtual void VTable0x80();
	virtual void VTable0x84();
	virtual void VTable0x88();
	virtual void VTable0x8c();
	virtual void VTable0x90();
	virtual void VTable0x94();
	virtual void VTable0x98();
	virtual void VTable0x9c();
	virtual void VTable0xa0();
	virtual void VTable0xa4();
	virtual void VTable0xa8();
	virtual void VTable0xac();
	virtual void VTable0xb0();
	virtual void VTable0xb4();
	virtual void VTable0xb8();
	virtual void VTable0xbc();
	virtual void VTable0xc0();
	virtual void VTable0xc4();
	virtual void VTable0xc8();
	virtual void VTable0xcc();
	virtual void VTable0xd0();
	virtual void VTable0xd4();
	virtual void VTable0xd8();
	virtual void VTable0xdc();
	virtual void VTable0xe0();
	virtual void VTable0xe4();
	virtual void VTable0xe8();
	virtual void VTable0xec();
	virtual void VTable0xf0();
	virtual void VTable0xf4();
	virtual void VTable0xf8();
	virtual void VTable0xfc();
	virtual cIndexBufferView* VTable0x100(int p_a, int p_count); // create an index buffer
};

// Material description handed to the renderer's FUN_004c0770 (0x60 bytes; the fields the ring
// sets are the only ones known).
struct sShockMaterial {
	float m_unk0x00[12]; // 0x00
	float m_unk0x30;     // 0x30
	float m_unk0x34;     // 0x34
	float m_unk0x38;     // 0x38
	float m_unk0x3c;     // 0x3c
	float m_unk0x40;     // 0x40
	float m_unk0x44;     // 0x44
	int m_unk0x48;       // 0x48
	int m_unk0x4c;       // 0x4c
	int m_unk0x50;       // 0x50 4
	char m_unk0x54;      // 0x54
	char m_unk0x55[7];   // 0x55
	int m_unk0x5c;      // 0x5c
};

// The effect spawner at g_unk0x55449c->m_unk0x64 is effectsmanager.h cExplosionManager (effectspawner.cpp).

// The spark nodes of the particle pool (cParticle), with the colour setter 0x48b0c0.
class sShockNode : public cParticle {
public:
	// set the colour: the pool node's 0x48b0c0 (particlepool.h; defined in shockwave.cpp)
	void FUN_0048b0c0(unsigned int p_color) { cParticle::FUN_0048b0c0(*(sColorBGRA*) &p_color); }
};

// The expanding rings. Slots: init, update, (queue: empty), draw, shut down.
// SIZE 0xbc
// VTABLE: LEGORACERS2 0x533b70
class cShockwaveRing : public cUnk0x67a318Client {
public:
	cShockwaveRing() : m_mesh(0), m_count(0) {}

	void Initialise();         // 0x48a7a0 init
	int VTable0x04();          // 0x48aa00 update
	// FUNCTION: LEGORACERS2 0x4038d0 FOLDED
	void VTable0x08() {}       // queue (empty)
	void VTable0x0c(int p_a);  // 0x48aa10 draw one ring
	void VTable0x10();         // 0x48ab40 shut down

	// Builds the ring strip; the original passes this in ecx and does not use it.
	void FillRingVertexBuffer(cShockVB* p_vb, float p_a, float p_b, int p_c, unsigned int p_d);
	void Render(float p_a, float p_b, float p_c, unsigned int p_d, const Vector* p_pos);

	cRenderGroup* m_mesh;             // 0x04
	int m_tex;                      // 0x08
	int m_material;                 // 0x0c
	int m_count;                    // 0x10 rings queued this frame
	sShockRingEntry m_entries[6];   // 0x14
};

// The 250 sparks flying out from the weapon's owner.
// SIZE 0x41c
// VTABLE: LEGORACERS2 0x533b84
class cShockwaveParticles : public cUnk0x67a318Client {
public:
	cShockwaveParticles() : m_tex(-1), m_count(0) {}

	// FUNCTION: LEGORACERS2 0x4038d0 FOLDED
	void Initialise() {}       // init (empty)
	// FUNCTION: LEGORACERS2 0x403920 FOLDED
	int VTable0x04() { return 1; }
	// FUNCTION: LEGORACERS2 0x4038d0 FOLDED
	void VTable0x08() {}       // queue (empty)
	void VTable0x0c(int p_a);  // 0x48b330 draw
	void VTable0x10();         // 0x48b440 shut down

	void FUN_0048ae20(float p_a, float p_b);  // create the sparks
	int Update(float p_t, float p_total); // update them
	void Render(const Vector* p_pos);

	sShockNode* m_nodes[250];  // 0x004
	int m_count;               // 0x3ec
	int m_tex;                 // 0x3f0
	Vector m_unk0x3f4;          // 0x3f4 rotation angles
	Vector m_unk0x400;          // 0x400 current position
	Vector m_unk0x40c;          // 0x40c last position delta
	float m_unk0x418;          // 0x418 spin rate
};

// SIZE 0x6bc
// VTABLE: LEGORACERS2 0x533b08 cObject
// VTABLE: LEGORACERS2 0x533ab8 cMobilePhysics
class cWeaponShockwave : public cWeapon {
public:
	// FUNCTION: LEGORACERS2 0x403910 FOLDED
	int VTable0x14() { return 0; }
	cWeaponShockwave(sGeneralMobileDesc* p_desc); // 0x489ae0

	void InitialiseObject();           // slot 4: 0x489b60
	int VTable0x18(float p_time);  // slot 6: 0x48a2f0
	void ShutDownObject();           // slot 7: 0x48a1e0
	void Render();           // slot 12: 0x48a650
	// FUNCTION: LEGORACERS2 0x489b40
	virtual int VTable0x50() { return sizeof(cWeaponShockwave); }
	// FUNCTION: LEGORACERS2 0x489b50
	virtual float VTable0x54()
	{
		float r = m_ShockFireTime;
		r += m_ShockBuildTime;
		return r;
	}
	virtual void VTable0x58(int p_a);  // 0x48e020 (stealth's copy, folded)
	virtual void VTable0x5c();     // 0x48a260
	virtual void VTable0x60();     // 0x48a2b0

	void FUN_0048a730();           // tell the other karts
	float CalculateRingColour(float p_a); // ring colour for a radius (does not use this)

	// The phase lengths (PS2 class statics, .rodata, in this order).
	static const float m_ShockBuildTime; // 0x533aac
	static const float m_ShockFireTime;  // 0x533ab0

	cShockwaveParticles m_sparks;      // 0x194
	int m_unk0x5b0;             // 0x5b0 texture
	cShockwaveRing m_ring;          // 0x5b4
	float m_unk0x670[6];        // 0x670 ring radii
	int m_unk0x688[6];          // 0x688 ring noise phases
	float m_unk0x6a0;           // 0x6a0 ring speed
	float m_unk0x6a4;           // 0x6a4 timer
	float m_unk0x6a8;           // 0x6a8 rumble timer
	int m_unk0x6ac;             // 0x6ac rumble count
	cSoundVoice* m_unk0x6b0;    // 0x6b0 "SWCharge"
	cSoundVoice* m_unk0x6b4;    // 0x6b4 "SWFire"
	cSoundVoice* m_unk0x6b8;    // 0x6b8 "SWRumble"
};

#endif // SHOCKWAVE_H
