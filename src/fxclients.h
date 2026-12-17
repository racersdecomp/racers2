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
struct cCollisionInfo;

class cPhysicsCollInfo;


// Common base of the clients in this unit (PS2 name; it has its own PS2 vtable).
// VTABLE: LEGORACERS2 0x532db0
class cExplosionRenderer : public cEffectRenderer {
public:
	void SetInUse(int p_inUse) { m_inUse = p_inUse; } // UNSURE-NAME
	// FUNCTION: LEGORACERS2 0x473aa0
	cExplosionRenderer() : m_inUse(0) {} // out of line where it is not inlined
	virtual void Initialise() = 0;        // init
	virtual int Update() = 0;         // update
	virtual void Render() = 0;        // queue for drawing
	// Shutdown stays pure here (slot 4 of 0x532db0 is _purecall); the derived classes define it.
	// FUNCTION: LEGORACERS2 0x4038d0 FOLDED
	virtual void Reinitialise() {}          // PS2 cExplosionRenderer::Reinitialise (empty)

	int m_inUse; // 0x04 1 while the pool item is on the active list. UNSURE-NAME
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

	// Start the effect at p_pos: it lasts p_frames frames of p_speed milliseconds each and loops
	// through the p_frames animation frames of p_tex.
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

	// Start a burst at p_pos: speed p_a, duration p_b, p_d particles of size p_f.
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

// A vertex of a ring quad.
// SIZE 0x18
struct sFxTrailVertex {
	Vector m_pos;          // 0x00
	cBGRA m_colour;        // 0x0c
	float m_u;            // 0x10
	float m_v;            // 0x14
};

// A quad of the ring, queued to the renderer as a primitive: the fields are those of
// sPrimitive (display.h), which cDisplay::RenderPolygon reads.
// SIZE 0x08 (the head; sFxTrailQuad is 0x70)
// The head has its own constructor: its inlined `this` is a second pointer, which orders the
// +0x08 store among the vertex constructor's pushes.
struct sFxTrailQuadHead {
	sFxTrailQuadHead(int p_type) : m_type(p_type) {}

	int m_type;             // 0x00 eRenderPrimitive: 2, a quad. UNSURE-NAME
	int m_blend;            // 0x04 eTransparencyType: 4, saturative colour. UNSURE-NAME
};
struct sFxTrailQuad : public sFxTrailQuadHead {
	sFxTrailQuad() : sFxTrailQuadHead(2), m_flags(0) {}

	short m_flags;          // 0x08 bit 7: m_tex is a raw texture slot. UNSURE-NAME
	short m_unk0x0a;        // 0x0a
	int m_tex;              // 0x0c
	sFxTrailVertex m_v[4];  // 0x10
};

// An expanding ring of 24 textured quads (vtable 0x532e98); slots 4 and 5 are the empty
// 0x4038d0 and 0x479030.
// SIZE 0xac8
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
	Vector m_pos;                         // 0xa88 ring centre. UNSURE-NAME
	float m_radius;                       // 0xa94 inner radius; the effect ends at m_maxRadius. UNSURE-NAME
	float m_maxRadius;                    // 0xa98 UNSURE-NAME
	float m_width;                        // 0xa9c outer radius minus inner. UNSURE-NAME
	float m_radiusStep;                   // 0xaa0 added to m_radius every update. UNSURE-NAME
	float m_unk0xaa4;                     // 0xaa4 accumulates m_unk0xaa8; never read
	float m_unk0xaa8;                     // 0xaa8
	int m_phase;                          // 0xaac texture frame counter, 16.16. UNSURE-NAME
	int m_step;                           // 0xab0 added to m_phase every update. UNSURE-NAME
	int m_limit;                          // 0xab4 m_phase wraps here. UNSURE-NAME
	int* m_textures;                      // 0xab8 texture handle per frame. UNSURE-NAME
	unsigned int m_innerColour;           // 0xabc UNSURE-NAME
	unsigned int m_outerColour;           // 0xac0 UNSURE-NAME
	Vector* m_follow;                     // 0xac4 position the centre tracks, or 0. UNSURE-NAME
};

// Position interface of a game object that cExplosionSmokingDebris effects hang off.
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

// The explosion boulder / rock hosted effects hang off (vtables 0x532e48 and 0x532df8, size 0x188):
// a cGeneralMobile with two more fields. Its constructor 0x473ab0 is inline.
// VTABLE: LEGORACERS2 0x532e48 cObject
// VTABLE: LEGORACERS2 0x532df8 cMobilePhysics
class cBoulderObject : public cGeneralMobile {
public:
	// FUNCTION: LEGORACERS2 0x473ab0
	cBoulderObject(eObjType p_type, sInitGeneralMobile* p_desc) : cGeneralMobile(p_type, p_desc) {}

	void Render();       // 0x472d60 (slot 0x30): fade, then queue for drawing
	void RenderDirectly(void* p_a);  // VTable0x34: 0x472e20: draw the model
	// Flags the boulder on contact with anything that is not mobile.
	// In the class body so it is emitted after the constructor.
	// FUNCTION: LEGORACERS2 0x473ae0
	void CollisionCallBack(cCollisionInfo* contact, cPhysicsCollInfo& p_phys)
	{
		cAtomPhysics* self = cObject::m_pPhysicsObject;
		cAtomPhysics* other;
		if (contact->m_objects[0] == self) {
			other = contact->m_objects[1];
		} else {
			other = contact->m_objects[0];
		}

		if (other->IsMobile(0) == 0) {
			m_hasCollided = 1;
		}
	}

	Vector* FUN_inline_GetPos() { return GetPos(); } // slot 5 of the cMobilePhysics base (+0x58)

	int m_hasCollided;     // 0x180 set by CollisionCallBack; stops the debris effect spawning. UNSURE-NAME
	float m_fade;          // 0x184 model fade, 0..1. UNSURE-NAME
};

// Smoke or fire trailing a thrown boulder (vtable 0x532eb0): up to 110 pool particles.
// VTABLE: LEGORACERS2 0x532eb0
class cExplosionSmokingDebris : public cExplosionRenderer {
public:
	cBoulderObject* GetHost() { return m_host; } // UNSURE-NAME
	// FUNCTION: LEGORACERS2 0x473be0
	cExplosionSmokingDebris() {} // out of line in cExplosionManager::Initialise

	void Initialise();                    // 0x472110
	int Update();                     // 0x4721b0
	void Render();                    // 0x472490
	void RenderDirectly(void* p_info);             // 0x4724d0
	void Shutdown();                    // 0x4725a0
	void Reinitialise();                    // 0x472120

	// Initiate launches the host boulder; GetNewParticle allocates and fills one more node.
	void Initiate(const Vector& p_pos, cModel* p_model, float p_b, int p_c, int p_tex, float p_d, float p_e);
	cParticle* GetNewParticle();

	void SetupParticleTexture(cParticle* p_node);
	void ToggleDebrisObject(int p_a);

	cParticle* m_nodes[110]; // 0x008
	float m_age;                    // 0x1c0 updates since Initiate. UNSURE-NAME
	float m_life;                   // 0x1c4 the effect ends when m_age reaches it. UNSURE-NAME
	float m_nextSpawnTime;          // 0x1c8 compared with m_time (mode 0). UNSURE-NAME
	float m_spawnInterval;          // 0x1cc (mode 0) UNSURE-NAME
	float m_time;                   // 0x1d0 milliseconds (mode 0). UNSURE-NAME
	// cBGRA: its empty inline constructor keeps this class's constructor out of line.
	cBGRA m_color;                  // 0x1d4 particle colour. UNSURE-NAME
	int m_unk0x1d8;                 // 0x1d8
	int m_newParticle;                 // 0x1dc mode: 0 puffs at a rate, else steps through the frames
	unsigned int m_frameMask;       // 0x1e0 wraps a particle's frame counter. UNSURE-NAME
	int m_tex;                      // 0x1e4 texture. UNSURE-NAME
	Vector m_lastSpawnPos;          // 0x1e8 (mode 1) UNSURE-NAME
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
