#ifndef EFFECTSMANAGER_H
#define EFFECTSMANAGER_H

#include "model.h"
#include "objectlist.h"
#include "particlepool.h"
#include "random.h"
#include "secondaryfxmanager.h"
#include "unk0x684.h"
#include "skidmark.h"
#include "starfx.h"
#include "visualise.h"
class cFireWorkManager; // firework.h

// ---------------------------------------------------------------------------
// The renderer gpRenderer as the effects use it.
// ---------------------------------------------------------------------------

class cUnk0x549dfcQueue {
public:
	virtual void VTable0x00(int p_type, int p_a, void* p_item, int p_b) = 0; // queue an item
};

class cUnk0x549dfcEffectView {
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
	virtual float VTable0x60(const Vector* p_pos, Vector* p_out) = 0; // project to the screen?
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
	virtual void VTable0x124(int p_state) = 0; // set render state
	virtual void VTable0x128() = 0;
	virtual void VTable0x12c() = 0;
	virtual void VTable0x130() = 0;
	virtual void VTable0x134() = 0;
	virtual void VTable0x138() = 0;
	virtual void VTable0x13c() = 0;
	virtual void VTable0x140() = 0;
	virtual void VTable0x144(int p_tex, int p_a, float p_b, float p_c) = 0;
	virtual void VTable0x148(cParticle* p_node) = 0;
	virtual void VTable0x14c(cParticle* p_node) = 0; // first particle of a batch

	// The original pushes the floats through stack slots, as for a float parameter of an inline.
	void FUN_inline_SetSprite(int p_tex, int p_a, float p_b, float p_c) { VTable0x144(p_tex, p_a, p_b, p_c); }

	// Non-virtual renderer methods (declared on model.h's cRenderer).
	int FUN_004bdf00(const Vector* p_pos) { return ((cRenderer*) this)->FUN_004bdf00((Vector*) p_pos); }
	int LoadTexture(const char* p_name, int p_a, int p_b, int p_c, int p_d) // load a texture
	{
		return ((cRenderer*) this)->LoadTexture(p_name, p_a, p_b, p_c, p_d);
	}
	void UnloadTexture(int p_tex, int p_flag) { ((cRenderer*) this)->UnloadTexture(p_tex, p_flag); } // release a texture

	char m_unk0x04[0x78];        // 0x04
	cUnk0x549dfcQueue* m_unk0x7c; // 0x7c
	char m_unk0x80[0x450];       // 0x80
	int m_unk0x4d0;              // 0x4d0 detail level?
};

inline cUnk0x549dfcEffectView* FUN_inline_EffectView()
{
	return (cUnk0x549dfcEffectView*) gpRenderer;
}

// ---------------------------------------------------------------------------
// Effects owned by cEffectsManager that are not decompiled yet (named by constructor or vtable).
// ---------------------------------------------------------------------------

// Unit 0x4700f0: the smoke particles (cEffectCarSmoke, smokeparticles.h). Constructed inline by the
// effects manager.
class cEffectCarSmoke;
typedef cEffectCarSmoke cUnk0x532d28;

// Unit 0x47b210.
// SIZE 0x3c
class cEffectWind {
public:
	cEffectWind();
	void Update(); // update
	Vector* GetGust(float p_scale); // a random offset vector scaled by p_scale (smokeparticles.cpp)

	Vector m_pos;          // 0x00 (smokeparticles.cpp: the particles move by m_pos - m_OldWindVel)
	Vector m_OldWindVel;       // 0x0c
	Vector m_gust;         // 0x18 velocity of the wind, new random value each interval
	Vector m_offset;       // 0x24 the random vector GetGust returns
	float m_strength;     // 0x30 5.0
	float m_interval;     // 0x34 0.5
	float m_timer;        // 0x38 time to the next gust
};

// Unit 0x47a9c0: the star effect (cEffectSparkles, starfx.h). Constructed inline by the effects manager.
typedef cEffectSparkles cUnk0x532d14;

// A pool of equal-sized effect clients (cFxClient subclasses, fxclients.h) owned by the spawner.
// Item +4 is the in-use flag. m_used is decremented when an item is released but never
// incremented by the allocator (the original's behaviour).
// SIZE 0x10
class cFxClient;
struct sFxPool {
	sFxPool() : m_data(0) {}

	// item p_index, or 0 (0x473b30 where the compiler does not inline it)
	// FUNCTION: LEGORACERS2 0x473b30
	cFxClient* FUN_00473b30(int p_index)
	{
		if (p_index >= m_count) {
			return 0;
		}
		return (cFxClient*) ((char*) m_data + m_stride * p_index);
	}
	void FUN_00473ec0();                  // shut down every item (slot 4) and free the storage

	cFxClient* m_data;   // 0x00 PS2 cExplosionList::pList (cExplosionRenderer*)
	int m_stride;   // 0x04 item size
	int m_count;    // 0x08
	int m_used;     // 0x0c
};

// One entry of the spawner's active list: the pool and the item taken from it.
// SIZE 0x08
struct sFxActive {
	sFxPool* m_pool;    // 0x00
	cFxClient* m_item;  // 0x04
};

class cModel;

// The effect spawner (names follow the constructor address 0x4731f0; unit 0x473150, effects.cpp):
// it owns pools of flipbooks, bursts, trails, hosted effects and sprites, takes items out of them on
// request (FUN_00473f00) and keeps the live ones in an active list that it updates and draws.
// SIZE 0xd0
class cExplosionManager {
public:
	cExplosionManager();                              // 0x4731f0
	void ReinitialiseElements(int p_count, sFxPool* p_pool); // shut down the first p_count items of a pool (slot 5)
	void Initialise(); // after the manager's init
	int Update();  // update
	void FUN_00473c60(); // draw
	void Shutdown(); // shut down
	cFxClient* FUN_00473f00(sFxPool* p_pool); // take a free item from the pool and make it active, or 0
	void InitiateFireball(Vector* p_pos, float p_scale);
	void InitiateHotFragments(Vector* p_pos, float p_a, float p_b, int p_c, sColour p_colour, float p_d);
	void InitiateVolanicBoulder(Vector* p_pos, int p_a, int p_b, cModel* p_model); // spawn rock particles (boulderspitter.cpp)
	void InitiateBlastRing(Vector* p_pos, float p_a, float p_b, float p_c, float p_d, sColour p_colour1, sColour p_colour2, int p_e); // (corkscrew.cpp)
	void InitiateSmokingDebris(Vector* p_pos, float p_a, int p_count, cModel* p_model); // spawn p_count rocks
	void InitiateScreenFlash(sColour p_colour, Vector* p_pos, float p_speed, float p_range); // spawn a sprite
	void Initiate(Vector* p_pos, float p_scale, int p_type); // spawn effects by type bits (corkscrew.cpp, bloodhound.cpp)

	sFxActive* m_unk0x00;   // 0x00 active list (0x69 entries)
	int m_unk0x04;          // 0x04 capacity
	int m_unk0x08;          // 0x08 count
	sFxPool m_unk0x0c;      // 0x0c 32 flipbooks (cExplosionFireball)
	sFxPool m_unk0x1c;      // 0x1c 8 bursts (cExplosionHotFragments)
	sFxPool m_unk0x2c;      // 0x2c 8 trails (cExplosionBlastRing)
	sFxPool m_unk0x3c;      // 0x3c 16 idle clients (vtable 0x532d98)
	sFxPool m_unk0x4c;      // 0x4c 32 hosted effects (cExplosionSmokingDebris)
	sFxPool m_unk0x5c;      // 0x5c 1 sprite (cExplosionScreenFlash)
	sFxPool m_unk0x6c;      // 0x6c 8 idle clients (vtable 0x532d68)
	int m_unk0x7c[16];      // 0x7c ring textures
	int m_unk0xbc;          // 0xbc explosion texture
	int m_unk0xc0;          // 0xc0 fireball texture
	int m_unk0xc4;          // 0xc4 snowflake texture
	cModel* m_unk0xc8;      // 0xc8 the rock model
	int m_unk0xcc;          // 0xcc set once the terrain's sound id has been applied
};

// No vtable: cEffectCameraShaker (unk0x684.h), unit 0x46fab0.

// Unit 0x479ba0: the skid marks (cEffectSkidmarks, skidmark.h; vtable set by its constructor 0x47a2d0).
typedef cEffectSkidmarks cUnk0x47a2d0;

// Subclasses without overrides, constructed inline by the effects manager.
// VTABLE: LEGORACERS2 0x532d00
class cUnk0x532d00 : public cUnk0x47a2d0 {
public:
	cUnk0x532d00() : cUnk0x47a2d0(tCorkScrewTrail, 0x80, 0x10) {}
};

// VTABLE: LEGORACERS2 0x532cec
class cUnk0x532cec : public cUnk0x47a2d0 {
public:
	cUnk0x532cec() : cUnk0x47a2d0(tIceCracks, 0x80, 0x10) {}
};

// PS2 cEffectGeyser (ps2_types: size 0x24, cEffectsManager 0x7c m_pGeysers). The geysers (unit 0x4774e0): eight cGeyserObject objects created up front. m_unk0x7c of the effects
// manager. geyser.h has cGeyserObject.
class cGeyserObject;
// SIZE 0x24
class cEffectGeyser {
public:
	cEffectGeyser();      // 0x477fd0
	~cEffectGeyser();     // 0x478010
	void FUN_00478030(); // init
	void FUN_00478050(); // shut down
	int FUN_00478070();  // update
	void FUN_00478090(); // draw
	void FUN_004780b0(const Vector* p_pos, const int* p_color, float p_strength); // start a geyser

	int m_CurrentGeyserIndex;       // 0x00 geysers started so far (PS2 member names)
	cGeyserObject* m_Geysers[8];    // 0x04
};

// Unit 0x4742b0: the fireworks (cFireWorkManager, firework.h).

// Unit 0x475bb0: the rage flame (cEffectFlameTrails, rageflame.h).
class cEffectFlameTrails;
typedef cEffectFlameTrails cUnk0x475c90;


class cEffectDustPuffs;
class cEffectFlares;

// Unit 0x470c60 - 0x471160: the "Effects Manager" object (CreateInGameManagers creates it under that
// name). It owns the particle effects, creates
// them in its init, updates them (VTable0x18) and queues them for drawing (VTable0x30). The
// class name follows the object name.
// SIZE 0x8c
// VTABLE: LEGORACERS2 0x532c88
class cEffectsManager : public cObject {
public:
	cEffectsManager(sObjectDesc* p_desc);
	~cEffectsManager();

	void InitialiseObject();         // vtable+0x10
	int UpdateObject(float p_time);  // VTable0x18: vtable+0x18
	void ShutDownObject();         // vtable+0x1c
	void Render();         // vtable+0x30

	cUnk0x532d28* m_unk0x58;  // 0x58
	cEffectWind* m_unk0x5c;  // 0x5c
	cUnk0x532d14* m_unk0x60;  // 0x60
	cExplosionManager* m_unk0x64;  // 0x64
	cEffectCameraShaker* m_unk0x68;     // 0x68
	cUnk0x47a2d0* m_unk0x6c;  // 0x6c
	cUnk0x47a2d0* m_unk0x70;  // 0x70 (a cUnk0x532d00)
	cUnk0x47a2d0* m_unk0x74;  // 0x74 (a cUnk0x532cec)
	cEffectDustPuffs* m_unk0x78;    // 0x78
	cEffectGeyser* m_unk0x7c;  // 0x7c
	cFireWorkManager* m_unk0x80;  // 0x80
	cEffectFlares* m_unk0x84;  // 0x84 flares
	cUnk0x475c90* m_unk0x88;  // 0x88
};

#endif // EFFECTSMANAGER_H
