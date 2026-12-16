#ifndef FXCLIENTS_H
#define FXCLIENTS_H

#include "collisiongrid.h"

#include "maths.h"
#include "model.h"
#include "particlepool.h"
#include "generalmobile.h"


// Unit 0x471160 - 0x473150: several particle / effect clients (no strings, so the names are
// neutral). Each has a six-slot vtable: init, update, queue for drawing, draw(int), shut down
// (slot 4 is 0x4718c0 = cExplosionHotFragments::Shutdown, a tail jump to slot 5, shared by folding), and the real shut down. Their
// constructors and factory registrations are in the next unit (0x473150 onwards).

#include "bgra.h"

struct cOverlay;
struct sContact;

class cCollisionInfo;
class cPhysicsCollInfo;


// Common base of the clients in this unit (PS2 name; it has its own PS2 vtable).
// VTABLE: LEGORACERS2 0x532db0
class cExplosionRenderer : public cEffectRenderer {
public:
	void SetInUse(int p_inUse) { m_unk0x04 = p_inUse; } // PS2 field cExplosionRenderer::InUse; op63: was a file-local copy in effectspawner.cpp. UNSURE-NAME
	// FUNCTION: LEGORACERS2 0x473aa0
	cExplosionRenderer() : m_unk0x04(0) {} // out of line where it is not inlined
	virtual void Initialise() = 0;        // init
	virtual int Update() = 0;         // update
	virtual void Render() = 0;        // queue for drawing
	// Shutdown stays pure here (slot 4 of 0x532db0 is _purecall); the derived classes define it.
	// FUNCTION: LEGORACERS2 0x4038d0 FOLDED
	virtual void Reinitialise() {}          // PS2 cExplosionRenderer::Reinitialise (empty)

	int m_unk0x04; // 0x04
};

// One animated quad (vtable 0x532de0): steps through the 4 x 4 frames of its texture.
// SIZE 0x30
// VTABLE: LEGORACERS2 0x532de0
class cExplosionFireball : public cExplosionRenderer {
public:
	void Initialise();                    // 0x471180
	int Update();                     // 0x4711b0
	void Render();                    // 0x471280
	// FUNCTION: LEGORACERS2 0x403930 FOLDED
	void RenderDirectly(void* p_a) {}
	void Shutdown() { Reinitialise(); }     // identical to cExplosionHotFragments::Shutdown: folded at 0x4718c0
	void Reinitialise();                    // 0x471190

	// Start the effect at p_pos: it lasts about p_time seconds and runs through its p_frames
	// frames p_speed times a second.
	void Initiate(const Vector& p_pos, float p_speed, int p_frames, int p_tex);

	cParticle* m_node; // 0x08
	Vector m_pos;              // 0x0c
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
class cExplosionHotFragments : public cExplosionRenderer {
public:
	void Initialise();                    // 0x471450
	int Update();                     // 0x4714d0
	void Render();                    // 0x4715d0
	void RenderDirectly(void* p_a);             // 0x4716e0
	void Shutdown();                        // 0x4718c0
	void Reinitialise();                    // 0x471480

	// STUB, 675 bytes: starts the burst (called from 0x474xxx with a position, a size, a count...).
	void Initiate(const Vector& p_pos, float p_a, float p_b, int p_tex, int p_d, cBGRA p_colour, float p_f);

	cParticle* m_nodes[1000]; // 0x008
	int m_count;                     // 0xfa8
	Vector m_pos;                     // 0xfac
	float m_time;                    // 0xfb8
	float m_duration;                // 0xfbc
	float m_phase;                   // 0xfc0
	float m_phaseStep;               // 0xfc4
	cBGRA m_color;                   // 0xfc8
};

// A vertex of a ribbon quad.
// SIZE 0x18
struct sFxTrailVertex {
	Vector m_pos;          // 0x00
	cBGRA m_colour;        // 0x0c
	float m_u;            // 0x10
	float m_v;            // 0x14
};

// A quad of the ribbon (cExplosionBlastRing::m_quads; the constructor at 0x473b80 builds 24 inline,
// each with the vector constructor iterator over its 4 vertices).
// SIZE 0x08 (the head; sFxTrailQuad is 0x70: 0x473b80 does lea [quad+0x10] and add 0x70 per quad)
// Author form (A6, crk1 PLAUSIBLE): the type word sits in a base with its own constructor, as sCorkQuadHead
// (corkscrew.h); the inlined base constructor's `this` is a second pointer, so its store may alias the +0x08 store and is issued
// before the last vector-constructor push (vc6_scheduling.md 7.5, un1).
struct sFxTrailQuadHead {
	sFxTrailQuadHead(int p_type) : m_unk0x00(p_type) {}

	int m_unk0x00;          // 0x00 2
	int m_unk0x04;          // 0x04 4
};
struct sFxTrailQuad : public sFxTrailQuadHead {
	sFxTrailQuad() : sFxTrailQuadHead(2), m_unk0x08(0) {}

	short m_unk0x08;        // 0x08
	short m_unk0x0a;        // 0x0a
	int m_tex;              // 0x0c
	sFxTrailVertex m_v[4];  // 0x10
};

// A ribbon of 24 entries (vtable 0x532e98); slots 4 and 5 are the empty 0x4038d0 and 0x479030.
// SIZE 0xac8 (the entries end at 0xa8c but 0x471f40 writes a position at 0xa88)
// VTABLE: LEGORACERS2 0x532e98
class cExplosionBlastRing : public cExplosionRenderer {
public:
	cExplosionBlastRing(); // 0x473b80 (fxclients.cpp)

	void Initialise();                    // 0x471b80
	int Update();                     // 0x471bc0
	void Render();                    // 0x471c30
	// FUNCTION: LEGORACERS2 0x403930 FOLDED
	void RenderDirectly(void* p_a) {}
	virtual void Shutdown(); // out of line empty (PS2)
	// FUNCTION: LEGORACERS2 0x4038d0 FOLDED
	void Reinitialise() {}

	void Initiate(const Vector& p_pos, float p_a, float p_b, float p_c, float p_d, float p_e, int p_f, int* p_g,
					  cBGRA p_col1, cBGRA p_col2, const Vector* p_follow);

	sFxTrailQuad m_quads[24];             // 0x08
	Vector m_unk0xa88;                    // 0xa88
	float m_unk0xa94;                     // 0xa94
	float m_unk0xa98;                     // 0xa98
	float m_unk0xa9c;                     // 0xa9c
	float m_unk0xaa0;                     // 0xaa0
	float m_unk0xaa4;                     // 0xaa4
	float m_unk0xaa8;                     // 0xaa8
	int m_unk0xaac;                       // 0xaac
	int m_unk0xab0;                       // 0xab0
	int m_unk0xab4;                       // 0xab4
	int* m_unk0xab8;                      // 0xab8 texture handle table (Initiate's p_g)
	unsigned int m_unk0xabc;              // 0xabc colour
	unsigned int m_unk0xac0;              // 0xac0 colour
	Vector* m_unk0xac4;                    // 0xac4 position to follow
};

// A game object (a cObject subclass) that cExplosionSmokingDebris effects hang off. The member at 0x58 has a
// vtable whose slot 5 returns the position.
class cSoundVoice;

class cFxHostPart {
public:
	virtual void IsMobile() {}
	virtual void GetPhysicsGroup() {}
	virtual void CanBePutToSleep() {}
	virtual void GetSurfacePropsAtPos() {}
	virtual void CollisionEffectCallBack() {}
	virtual Vector* GetPos() { return 0; }
};

// The collision shape's slot 0, as the boulder asks it.
class cFxShapeView {
public:
	virtual int IsMobile(int p_a) = 0;
};

// The explosion boulder / rock hosted effects hang off (vtables 0x532e48 and 0x532df8, size 0x188):
// a cGeneralMobile with two more fields. Its constructor 0x473ab0 is inline.
// VTABLE: LEGORACERS2 0x532e48 cObject
// VTABLE: LEGORACERS2 0x532df8 cMobilePhysics
class cBoulderObject : public cGeneralMobile {
public:
	// FUNCTION: LEGORACERS2 0x473ab0
	cBoulderObject(cTypeId p_type, sInitGeneralMobile* p_desc) : cGeneralMobile(p_type, p_desc) {}

	void Render();       // 0x472d60 (slot 0x30): fade, then queue for drawing
	void RenderDirectly(void* p_a);  // VTable0x34: 0x472e20: release the model instance
	// A contact with something that refuses (body slot 0x3c). In the class body: the original
	// emits it in the inline flush after the constructor, before ??_G (b274).
	// FUNCTION: LEGORACERS2 0x473ae0
	void CollisionCallBack(cCollisionInfo* p_info, cPhysicsCollInfo& p_phys)
	{
		sContact* contact = (sContact*) p_info;
		void* self = (void*) cObject::m_pPhysicsObject;
		void* other;
		if (contact->m_shapeA == self) {
			other = contact->m_shapeB;
		} else {
			other = contact->m_shapeA;
		}

		if (((cFxShapeView*) other)->IsMobile(0) == 0) {
			m_unk0x180 = 1;
		}
	}

	Vector* FUN_inline_GetPos() { return GetPos(); } // the cMobilePhysics base (+0x58) answers slot 5

	int m_unk0x180;        // 0x180
	float m_unk0x184;      // 0x184 fade amount, 0..1 (read as a float everywhere in fxclients.cpp)
};

// An effect attached to a game object (vtable 0x532eb0): 110 pool nodes.
// VTABLE: LEGORACERS2 0x532eb0
class cExplosionSmokingDebris : public cExplosionRenderer {
public:
	cBoulderObject* GetHost() { return m_host; } // op63: was a file-local copy in effectspawner.cpp. UNSURE-NAME
	// FUNCTION: LEGORACERS2 0x473be0
	cExplosionSmokingDebris() {} // out of line in cExplosionManager::Initialise

	void Initialise();                    // 0x472110
	int Update();                     // 0x4721b0
	void Render();                    // 0x472490
	void RenderDirectly(void* p_info);             // 0x4724d0
	void Shutdown();                    // 0x4725a0
	void Reinitialise();                    // 0x472120

	// STUBs: 0x4725d0 (812 bytes) binds the effect to a host object, 0x472900 (622 bytes) allocates
	// and fills one more node.
	void Initiate(const Vector& p_pos, cModel* p_model, float p_b, int p_c, int p_tex, float p_d, float p_e);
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
	int m_newParticle;                 // 0x1dc mode: 0 puffs at a rate, else steps through the frames
	unsigned int m_unk0x1e0;        // 0x1e0 frame mask
	int m_unk0x1e4;                 // 0x1e4 texture
	Vector m_unk0x1e8;               // 0x1e8 position of the last spawn (mode 1)
	cBoulderObject* m_host;                // 0x1f4
	cSoundVoice* m_sound;           // 0x1f8
};

// A screen sprite (class 0x532d80, size 0x28) whose opacity falls off with the distance to the
// camera. Slot 3 is the shared empty 0x403930; slot 4 frees the sprite (not the shared 0x4718c0).
// VTABLE: LEGORACERS2 0x532d80
class cExplosionScreenFlash : public cExplosionRenderer {
public:
	void Initialise();                    // 0x472e30
	int Update();                     // 0x472f80
	void Render();                    // 0x472ff0
	// FUNCTION: LEGORACERS2 0x403930 FOLDED
	void RenderDirectly(void* p_a) {}
	void Shutdown();                    // 0x4730d0
	void Reinitialise();                    // 0x472f70

	void Initiate(cBGRA p_color, float p_alpha, float p_fade, const Vector* p_pos, float p_range);

	cOverlay* m_sprite; // 0x08
	float m_alpha;            // 0x0c
	float m_fade;             // 0x10 taken off m_alpha every update
	Vector m_pos;              // 0x14
	int m_hasPos;             // 0x20 1: fade with the distance to m_pos
	float m_range;            // 0x24
};

#endif // FXCLIENTS_H
