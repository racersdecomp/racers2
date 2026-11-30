#ifndef FXCLIENTS_H
#define FXCLIENTS_H

#include "maths.h"
#include "model.h"
#include "particlepool.h"
#include "unk679e34.h"
#include "overlay.h"
#include "generalmobile.h"
#include "collisiongrid.h"

extern float g_unk0x579114;

// Unit 0x471160 - 0x473150: several particle / effect clients (no strings, so the names are
// neutral). Each has a six-slot vtable: init, update, queue for drawing, draw(int), shut down
// (slot 4 is the shared 0x4718c0, a tail jump to slot 5), and the real shut down. Their
// constructors and factory registrations are in the next unit (0x473150 onwards).

// A particle's texture block (the five dwords at node + 0x20): texture handle and two corners.
struct sFxTex {
	int m_tex;
	float m_u0;
	float m_v0;
	float m_u1;
	float m_v1;
};

#include "bgra.h"

// A vector with a constructor (Vector is an aggregate).
struct sFxVec3 {
	sFxVec3(float p_x, float p_y, float p_z) : m_x(p_x), m_y(p_y), m_z(p_z) {}

	float m_x;
	float m_y;
	float m_z;
};

// match-only (HEADER LANE): the original's Vector has an empty inline default ctor (PS2 multidef
// Vector::Vector()); ours is an aggregate. The members below use this stand-in so each element ctor
// keeps one empty member-ctor site, which is what sets the original's inliner cut in
// cExplosionManager::Initialise (cFxClient ctor called out of line in the Fireball / HotFragments /
// ScreenFlash / IdleB pool loops). Replace by Vector once Vector gets `Vector() {}`.
struct sFxVector : public Vector {
	sFxVector() {}
	void operator=(const Vector& p_v) { Vector::operator=(p_v); }
};

// PS2 cEffectRenderer (size 4, vptr only): the common base of the effect renderers. Its empty inline
// ctor is a nested inline site of the cFxClient ctor.
class cEffectRenderer {
public:
	cEffectRenderer() {}
	virtual void VTable0x00() = 0;
	virtual int VTable0x04() = 0;
	virtual void VTable0x08() = 0;
	virtual void VTable0x0c(int p_a) = 0;
	virtual void VTable0x10() = 0;
	virtual void VTable0x14() = 0;
};

// Common base of the clients in this unit (PS2 cExplosionRenderer). 0x4718c0 is slot 4 of every vtable here.
// VTABLE: LEGORACERS2 0x532db0
class cFxClient : public cEffectRenderer {
public:
	// FUNCTION: LEGORACERS2 0x473aa0
	cFxClient() : m_unk0x04(0) {} // out of line where it is not inlined
	virtual void VTable0x00() = 0;        // init
	virtual int VTable0x04() = 0;         // update
	virtual void VTable0x08() = 0;        // queue for drawing
	virtual void VTable0x0c(int p_a) = 0; // draw
	virtual void VTable0x10() { VTable0x14(); } // 0x4718c0
	virtual void VTable0x14() = 0;        // shut down

	int m_unk0x04; // 0x04
};

// One animated quad (vtable 0x532de0): steps through the 4 x 4 frames of its texture.
// SIZE 0x30
// VTABLE: LEGORACERS2 0x532de0
class cExplosionFireball : public cFxClient {
public:
	void VTable0x00();                    // 0x471180
	int VTable0x04();                     // 0x4711b0
	void VTable0x08();                    // 0x471280
	// FUNCTION: LEGORACERS2 0x403930 FOLDED
	void VTable0x0c(int p_a) {}
	void VTable0x14();                    // 0x471190

	// Start the effect at p_pos: it lasts about p_time seconds and runs through its p_frames
	// frames p_speed times a second.
	void Initiate(Vector* p_pos, float p_speed, int p_frames, int p_tex);

	cParticle* m_node; // 0x08
	sFxVector m_pos;              // 0x0c
	int m_age;                // 0x18
	int m_life;               // 0x1c
	int m_phase;              // 0x20 frame counter, 16.16: bits 16-17 column, 18+ row
	int m_step;               // 0x24
	int m_limit;              // 0x28
	int m_tex;                // 0x2c texture handle
};

// A burst of up to 1000 particles from the pool (vtable 0x532dc8), all pulled down and slowed
// each update, drawn with a brightness that fades in, holds and fades out.
// SIZE 0xfcc
// VTABLE: LEGORACERS2 0x532dc8
class cExplosionHotFragments : public cFxClient {
public:
	void VTable0x00();                    // 0x471450
	int VTable0x04();                     // 0x4714d0
	void VTable0x08();                    // 0x4715d0
	void VTable0x0c(int p_a);             // 0x4716e0
	void VTable0x14();                    // 0x471480

	// STUB, 675 bytes: starts the burst (called from 0x474xxx with a position, a size, a count...).
	void Initiate(Vector* p_pos, float p_a, float p_b, int p_tex, int p_d, int p_e, float p_f);

	cParticle* m_nodes[1000]; // 0x008
	int m_count;                     // 0xfa8
	sFxVector m_pos;                     // 0xfac
	float m_time;                    // 0xfb8
	float m_duration;                // 0xfbc
	float m_phase;                   // 0xfc0
	float m_phaseStep;               // 0xfc4
	int m_color;                     // 0xfc8
};

// One of the 24 entries of cExplosionBlastRing (0x70 bytes).
struct sFxTrailEntry {
	int m_unk0x00;     // 0x00 4
	int m_unk0x04;     // 0x04
	int m_unk0x08;     // 0x08 -1
	char m_unk0x0c[0x10];
	int m_unk0x1c;     // 0x1c 0
	int m_unk0x20;     // 0x20 0
	char m_unk0x24[0x10];
	float m_unk0x34;   // 0x34 1.0
	float m_unk0x38;   // 0x38 0
	char m_unk0x3c[0x10];
	float m_unk0x4c;   // 0x4c 0
	float m_unk0x50;   // 0x50 1.0
	char m_unk0x54[0x10];
	float m_unk0x64;   // 0x64 1.0
	float m_unk0x68;   // 0x68 1.0
	int m_unk0x6c;     // 0x6c
};

// A vertex of a ribbon quad.
// SIZE 0x18
struct sFxTrailVertex {
	sFxVector m_pos;          // 0x00
	unsigned int m_colour; // 0x0c
	float m_u;            // 0x10
	float m_v;            // 0x14
};

// A quad of the ribbon as the renderer sees it (0x70 bytes at this + 8 + 0x70 * i). The entries
// above start 4 bytes into it.
// SIZE 0x70
struct sFxTrailQuad {
	int m_unk0x00;          // 0x00 2
	int m_unk0x04;          // 0x04 4
	int m_unk0x08;          // 0x08 (short at 0x08 is cleared by the constructor)
	int m_tex;              // 0x0c
	sFxTrailVertex m_v[4];  // 0x10
};

// A ribbon of 24 entries (vtable 0x532e98); slots 4 and 5 are the empty 0x4038d0 and 0x479030.
// SIZE 0xac8 (the entries end at 0xa8c but 0x471f40 writes a position at 0xa88)
// VTABLE: LEGORACERS2 0x532e98
class cExplosionBlastRing : public cFxClient {
public:
	// FUNCTION: LEGORACERS2 0x473b80
	cExplosionBlastRing() // out of line where it is not inlined
	{
		char* base = (char*) this;
		for (int i = 0; i < 24; i++) {
			*(int*) (base + 8 + i * 0x70) = 2;
			*(short*) (base + 0x10 + i * 0x70) = 0;
		}
	}

	void VTable0x00();                    // 0x471b80
	int VTable0x04();                     // 0x471bc0
	void VTable0x08();                    // 0x471c30
	// FUNCTION: LEGORACERS2 0x403930 FOLDED
	void VTable0x0c(int p_a) {}
	// FUNCTION: LEGORACERS2 0x4038d0 FOLDED
	void VTable0x10() {}
	// FUNCTION: LEGORACERS2 0x4038d0 FOLDED
	void VTable0x14() {}

	void Initiate(Vector* p_pos, float p_a, float p_b, float p_c, float p_d, float p_e, int p_f, int p_g,
					  unsigned int p_col1, unsigned int p_col2, Vector* p_follow);

	char m_unk0x08[4];                    // 0x08
	sFxTrailEntry m_entries[24];          // 0x0c
	char m_unk0xa8c[8];                   // 0xa8c
	float m_unk0xa94;                     // 0xa94
	float m_unk0xa98;                     // 0xa98
	float m_unk0xa9c;                     // 0xa9c
	float m_unk0xaa0;                     // 0xaa0
	float m_unk0xaa4;                     // 0xaa4
	float m_unk0xaa8;                     // 0xaa8
	int m_unk0xaac;                       // 0xaac
	int m_unk0xab0;                       // 0xab0
	int m_unk0xab4;                       // 0xab4
	int m_unk0xab8;                       // 0xab8
	unsigned int m_unk0xabc;              // 0xabc colour
	unsigned int m_unk0xac0;              // 0xac0 colour
	Vector* m_unk0xac4;                    // 0xac4 position to follow
};

// A game object (a cObject subclass) that cExplosionSmokingDebris effects hang off. The member at 0x58 has a
// vtable whose slot 5 returns the position.
class cSoundVoice;

class cFxHostPart {
public:
	virtual void VTable0x00() {}
	virtual void VTable0x04() {}
	virtual void VTable0x08() {}
	virtual void VTable0x0c() {}
	virtual void VTable0x10() {}
	virtual Vector* VTable0x14() { return 0; }
};

// The collision shape's slot 0, as the boulder asks it.
class cFxShapeView {
public:
	virtual int VTable0x00(int p_a) = 0;
};

// The explosion boulder / rock hosted effects hang off (vtables 0x532e48 and 0x532df8, size 0x188):
// a cGeneralMobile with two more fields. Its constructor 0x473ab0 is inline.
// VTABLE: LEGORACERS2 0x532e48 cObject
// VTABLE: LEGORACERS2 0x532df8 cMobilePhysics
class cBoulderObject : public cGeneralMobile {
public:
	// FUNCTION: LEGORACERS2 0x473ab0
	cBoulderObject(cTypeId p_type, sGeneralMobileDesc* p_desc) : cGeneralMobile(p_type, p_desc) {}

	void Render();       // 0x472d60 (slot 0x30): fade, then queue for drawing
	void VTable0x34(int p_a);  // 0x472e20: release the model instance
	// A contact with something that refuses (body slot 0x3c). In the class body: the original
	// emits it in the inline flush after the constructor, before ??_G (b274).
	// FUNCTION: LEGORACERS2 0x473ae0
	void Body0x3c(int p_a, int p_b)
	{
		sContact* contact = (sContact*) p_a;
		void* self = (void*) cObject::m_unk0x54;
		void* other;
		if (contact->m_shapeA == self) {
			other = contact->m_shapeB;
		} else {
			other = contact->m_shapeA;
		}

		if (((cFxShapeView*) other)->VTable0x00(0) == 0) {
			m_unk0x180 = 1;
		}
	}

	Vector* FUN_inline_GetPos() { return ((cFxHostPart*) ((char*) this + 0x58))->VTable0x14(); } // the cMobilePhysics at 0x58

	int m_unk0x180;        // 0x180
	int m_unk0x184;        // 0x184
};

// An effect attached to a game object (vtable 0x532eb0): 110 pool nodes.
// VTABLE: LEGORACERS2 0x532eb0
class cExplosionSmokingDebris : public cFxClient {
public:
	// FUNCTION: LEGORACERS2 0x473be0
	cExplosionSmokingDebris() {} // out of line in cExplosionManager::Initialise

	void VTable0x00();                    // 0x472110
	int VTable0x04();                     // 0x4721b0
	void VTable0x08();                    // 0x472490
	void VTable0x0c(int p_a);             // 0x4724d0
	void VTable0x10();                    // 0x4725a0
	void VTable0x14();                    // 0x472120

	// STUBs: 0x4725d0 (812 bytes) binds the effect to a host object, 0x472900 (622 bytes) allocates
	// and fills one more node.
	void Initiate(Vector* p_pos, cModel* p_model, float p_b, int p_c, int p_tex, float p_d, float p_e);
	cParticle* GetNewParticle();

	void SetupParticleTexture(cParticle* p_node);
	void ToggleDebrisObject(int p_a);

	cParticle* m_nodes[110]; // 0x008
	float m_unk0x1c0;               // 0x1c0 age
	float m_unk0x1c4;               // 0x1c4 life
	float m_unk0x1c8;               // 0x1c8 time of the next spawn (mode 0)
	float m_unk0x1cc;               // 0x1cc spawn interval (mode 0)
	float m_unk0x1d0;               // 0x1d0 time
	cBGRA m_unk0x1d4;               // 0x1d4 colour (cBGRA: its empty inline ctor makes the SD ctor large enough to be
	                                //   called in cExplosionManager::Initialise, as in the original; fx39)
	int m_unk0x1d8;                 // 0x1d8
	int m_unk0x1dc;                 // 0x1dc mode: 0 puffs at a rate, else steps through the frames
	unsigned int m_unk0x1e0;        // 0x1e0 frame mask
	int m_unk0x1e4;                 // 0x1e4 texture
	sFxVector m_unk0x1e8;               // 0x1e8 position of the last spawn (mode 1)
	cBoulderObject* m_host;                // 0x1f4
	cSoundVoice* m_sound;           // 0x1f8
};

// A screen sprite (class 0x532d80, size 0x28) whose opacity falls off with the distance to the
// camera. Slot 3 is the shared empty 0x403930; slot 4 frees the sprite (not the shared 0x4718c0).
// VTABLE: LEGORACERS2 0x532d80
class cExplosionScreenFlash : public cFxClient {
public:
	void VTable0x00();                    // 0x472e30
	int VTable0x04();                     // 0x472f80
	void VTable0x08();                    // 0x472ff0
	// FUNCTION: LEGORACERS2 0x403930 FOLDED
	void VTable0x0c(int p_a) {}
	void VTable0x10();                    // 0x4730d0
	void VTable0x14();                    // 0x472f70

	void Initiate(unsigned int p_color, float p_alpha, float p_fade, Vector* p_pos, float p_range);

	cOverlay* m_sprite; // 0x08
	float m_alpha;            // 0x0c
	float m_fade;             // 0x10 taken off m_alpha every update
	sFxVector m_pos;              // 0x14
	int m_hasPos;             // 0x20 1: fade with the distance to m_pos
	float m_range;            // 0x24
};

#endif // FXCLIENTS_H
