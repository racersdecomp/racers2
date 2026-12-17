#ifndef EFFECTSMANAGER_H
#define EFFECTSMANAGER_H

#include "model.h"
#include "objectlist.h"
#include "skidmark.h"
#include "starfx.h"

class cEffectCameraShaker;
class cFireWorkManager; // firework.h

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
	const Vector& GetWindVel() const { return m_pos; }           // PS2 WindVel (geyser / car smoke)
	const Vector& GetOldWindVel() const { return m_OldWindVel; } // last update's WindVel

	Vector m_pos;          // 0x00 (smokeparticles.cpp: the particles move by m_pos - m_OldWindVel)
	Vector m_OldWindVel;       // 0x0c
	Vector m_gust;         // 0x18 velocity of the wind, new random value each interval
	Vector m_offset;       // 0x24 the random vector GetGust returns
	float m_strength;     // 0x30 5.0
	float m_interval;     // 0x34 0.5
	float m_timer;        // 0x38 time to the next gust
	void SetWindSwirl(float p_swirl); // PS2, unreferenced (no PC code) (hdr29)
};

// Unit 0x47a9c0: the star effect (cEffectSparkles, starfx.h). Constructed inline by the effects manager.
typedef cEffectSparkles cUnk0x532d14;

// A pool of equal-sized effect clients (cExplosionRenderer subclasses, fxclients.h) owned by the spawner.
// Item +4 is the in-use flag. m_used is decremented when an item is released but never
// incremented by the allocator (the original's behaviour).
// SIZE 0x10
class cExplosionRenderer;
struct sFxPool {
	// Fills the pool and starts every item: an inline member defined with the code that uses it (effectspawner.cpp;
	// op63, was a file-local copy there). UNSURE-NAME
	inline void Init(cExplosionRenderer* p_data, int p_stride, int p_count);
	sFxPool() : m_data(0) {}

	// item p_index, or 0 (0x473b30 where the compiler does not inline it)
	// FUNCTION: LEGORACERS2 0x473b30
	cExplosionRenderer* FUN_00473b30(int p_index)
	{
		if (p_index >= m_count) {
			return 0;
		}
		return (cExplosionRenderer*) ((char*) m_data + m_stride * p_index);
	}
	void FUN_00473ec0();                  // shut down every item (slot 4) and free the storage

	cExplosionRenderer* m_data;   // 0x00 PS2 cExplosionList::pList (cExplosionRenderer*)
	int m_stride;   // 0x04 item size
	int m_count;    // 0x08
	int m_used;     // 0x0c
};

// One entry of the spawner's active list: the pool and the item taken from it.
// SIZE 0x08
struct sFxActive {
	sFxPool* m_pool;    // 0x00
	cExplosionRenderer* m_item;  // 0x04
};

class cModel;

// The effect spawner (names follow the constructor address 0x4731f0; unit 0x473150, effects.cpp):
// it owns pools of flipbooks, bursts, trails, hosted effects and sprites, takes items out of them on
// request (GetElement) and keeps the live ones in an active list that it updates and draws.
// SIZE 0xd0
class cExplosionManager {
public:
	cExplosionManager();                              // 0x4731f0
	void ReinitialiseElements(int p_count, sFxPool* p_pool); // shut down the first p_count items of a pool (slot 5)
	void Initialise(); // after the manager's init
	int Update();  // update
	void Render(); // 0x473c60, PS2 name (elimination + body: renders every active element)
	void Shutdown(); // shut down
	cExplosionRenderer* GetElement(sFxPool* p_pool); // take a free item from the pool and make it active, or 0
	void InitiateFireball(const Vector& p_pos, float p_scale);
	void InitiateHotFragments(const Vector& p_pos, float p_a, float p_b, int p_c, cBGRA p_colour, float p_d);
	void InitiateVolanicBoulder(const Vector& p_pos, float p_a, float p_b, cModel* p_model); // spawn rock particles (boulderspitter.cpp)
	void InitiateBlastRing(const Vector& p_pos, float p_a, float p_b, float p_c, float p_d, cBGRA p_colour1, cBGRA p_colour2, const Vector* p_e); // (corkscrew.cpp)
	void InitiateSmokingDebris(const Vector& p_pos, float p_a, int p_count, cModel* p_model); // spawn p_count rocks
	void InitiateScreenFlash(cBGRA p_colour, const Vector* p_pos, float p_speed, float p_range); // spawn a sprite
	void Initiate(const Vector& p_pos, float p_scale, int p_type); // spawn effects by type bits (corkscrew.cpp, bloodhound.cpp)

	sFxActive* m_pElements;   // 0x00 active list (0x69 entries)
	int m_maxElements;          // 0x04 capacity
	int m_numElements;          // 0x08 count
	sFxPool m_explosionFireballs;      // 0x0c 32 flipbooks (cExplosionFireball)
	sFxPool m_explosionHotFragments;      // 0x1c 8 bursts (cExplosionHotFragments)
	sFxPool m_explosionBlastRings;      // 0x2c 8 trails (cExplosionBlastRing)
	sFxPool m_explosionCampFires;      // 0x3c 16 idle clients (vtable 0x532d98)
	sFxPool m_explosionSmokingDebris;      // 0x4c 32 hosted effects (cExplosionSmokingDebris)
	sFxPool m_explosionScreenFlash;      // 0x5c 1 sprite (cExplosionScreenFlash)
	sFxPool m_explosionSparks;      // 0x6c 8 idle clients (vtable 0x532d68)
	int m_blastRingTextures[16];      // 0x7c ring textures
	int m_fireballTexture;          // 0xbc explosion texture
	int m_firetrailTexture;          // 0xc0 fireball texture
	int m_hotFragmentsTexture;          // 0xc4 snowflake texture
	cModel* m_pRockModel;      // 0xc8 the rock model
	int m_rockMapped;          // 0xcc set once the terrain's sound id has been applied
	void AddToList(sFxPool* p_list); // PS2, unreferenced (no PC code) (hdr29)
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
	void Initialise(); // init
	void FUN_00478050(); // shut down
	int Update();  // update
	void FUN_00478090(); // draw
	void FUN_004780b0(const Vector* p_pos, const cBGRA* p_color, float p_strength); // start a geyser // PS2? cRegisterGeyser::MakeGameObj

	int m_CurrentGeyserIndex;       // 0x00 geysers started so far (PS2 member names)
	cGeyserObject* m_Geysers[8];    // 0x04
	void MakeGeyser(const Vector& p_pos, const cBGRA& p_colour, float p_size); // PS2, unreferenced (no PC code) (hdr29)
};

// Unit 0x4742b0: the fireworks (cFireWorkManager, firework.h).

// Unit 0x475bb0: the rage flame (cEffectFlameTrails, rageflame.h).
class cEffectFlameTrails;
typedef cEffectFlameTrails cUnk0x475c90;


class cEffectDustPuffs;
class cEffectFlares;

// PS2 sInitEffectsManager (cEffectsManager::cEffectsManager(sInitEffectsManager*)): the description is an sInitCObject head built as a temporary and copied in
// (op66, plan S2: these ctor heads were the invented ManagerDesc helper).
struct sInitEffectsManager : public sInitCObject {
	sInitEffectsManager(const sInitCObject& p_head) : sInitCObject(p_head) {}
};

// Unit 0x470c60 - 0x471160: the "Effects Manager" object (CreateInGameManagers creates it under that
// name). It owns the particle effects, creates
// them in its init, updates them (VTable0x18) and queues them for drawing (VTable0x30). The
// class name follows the object name.
// SIZE 0x8c
// VTABLE: LEGORACERS2 0x532c88
class cEffectsManager : public cObject {
public:
	cEffectsManager(sInitEffectsManager* p_desc);
	~cEffectsManager();

	void InitialiseObject();         // vtable+0x10
	int UpdateObject(float p_time);  // VTable0x18: vtable+0x18
	void ShutDownObject();         // vtable+0x1c
	void Render();         // vtable+0x30
	cExplosionManager* FUN_00496130(); // 0x496130: returns m_pExplosionManager

	cUnk0x532d28* m_pFXCarSmoke;  // 0x58
	cEffectWind* m_pFXWind;  // 0x5c
	cUnk0x532d14* m_pFXSparkles;  // 0x60
	cExplosionManager* m_pExplosionManager;  // 0x64
	cEffectCameraShaker* m_pCameraShaker;     // 0x68
	cUnk0x47a2d0* m_pSkidmarks;  // 0x6c
	cUnk0x47a2d0* m_pCorkFurrow;  // 0x70 (a cUnk0x532d00)
	cUnk0x47a2d0* m_pIceCracks;  // 0x74 (a cUnk0x532cec)
	cEffectDustPuffs* m_pDustPuffs;    // 0x78
	cEffectGeyser* m_pGeysers;  // 0x7c
	cFireWorkManager* m_pFireWorks;  // 0x80
	cEffectFlares* m_pFXFlares;  // 0x84 flares
	cUnk0x475c90* m_pFlameTrails;  // 0x88
public: // PS2-DECL block: PS2 method names; return types unknown (void placeholder), all UNSURE-SIG
};

#endif // EFFECTSMANAGER_H
