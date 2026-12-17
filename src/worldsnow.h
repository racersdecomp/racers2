#ifndef WORLDSNOW_H
#define WORLDSNOW_H

#include "particlepool.h"
#include "objectfactory.h"

struct cOverlay;

// Unit 0x46d7d0 - 0x46eba0: the snow weather effect (factory string "cWorldSnow", textures
// "game data\arctic\textures\snowflakes\snowflake1.tga" / "snowflake2.tga", the pool block is
// tagged "Snow particles"). cWorldSnowManager (vtable 0x532af4) is a game object that makes one cWorldSnow per
// active camera (up to four), exactly like the rain's cWorldRainManager (worktree u4, worldrain.h); each
// cWorldSnow keeps a cloud of flakes taken from the particle pool (gParticleManager) in a 50 unit box
// around the camera, drawn as pool sprites in two halves (one texture per half), plus 15
// screen-space overlay sprites ("snow on the lens") that spin and fade. The class names are guesses.

class cCamera;
// SIZE 0x1c
struct sSnowSlot {
	sSnowSlot() : m_sprite(0) {}

	void FUN_0046d880(float p_aspect); // restart at a random position
	float FUN_0046d7f0();              // random screen coordinate

	cOverlay* m_sprite; // 0x00
	int m_age;                // 0x04 updates since the last change of m_target
	int m_cur;                // 0x08 current sideways drift
	int m_target;             // 0x0c
	int m_life;               // 0x10 remaining updates, also the sprite alpha
	int m_active;             // 0x14
	float m_spin;             // 0x18 rotation speed factor, -1 - 1
};

// Description of a cWorldSnowManager record: the common head followed by the number of flakes and a mode.
// SIZE 0x3c
struct sWorldSnowDesc : public sInitCObject {
	sWorldSnowDesc() : sInitCObject(cObjectControl(0, 0, 0, 0, 0, 0, 0, 0, 0, 0), &String24("NoName"), &String24(g_emptyName)) {}

	int m_numFlakes; // 0x34
	int m_mode;      // 0x38 copied to cWorldSnow::m_mode
};

// VTABLE: LEGORACERS2 0x532ad8
// SIZE 0x200
class cWorldSnow : public cEffectRenderer {
public:
	cWorldSnow(sWorldSnowDesc* p_desc, cObject* p_owner);
	~cWorldSnow() {}

	void Initialise();        // 0x46da20 init
	int Update();         // VTable0x04: 0x46dcd0 update
	void Render();        // VTable0x08: 0x46e340 queue for drawing
	void RenderDirectly(void* p_a); // 0x46e3a0 draw
	void Shutdown();        // 0x46e5c0 shut down

	void FUN_0046e650(Vector* p_out); // random flake velocity
	void SetupParticles();             // scatter all flakes around the camera
	float FUN_0046d9e0();            // random flake offset

	cCamera* m_owner;            // 0x004 the camera this snow is drawn for
	cParticle** m_flakes; // 0x008 array of m_numFlakes pool nodes
	int m_numFlakes;             // 0x00c always even
	int m_tex1;                  // 0x010 "snowflake1.tga", first half of the flakes
	int m_tex2;                  // 0x014 "snowflake2.tga", second half
	Vector m_pos;                 // 0x018 centre of the box (25 units ahead of the camera)
	Vector m_prevPos;             // 0x024 camera position at the last update
	Vector m_vel;                 // 0x030 wind
	Vector m_gust;                // 0x03c change of m_vel per update while a gust lasts
	int m_gustTimer;             // 0x048 -300 = idle, counts down from 200
	int m_mode;                  // 0x04c 1 = heavier snow (gusts are stronger, flakes fall straight)
	int m_outside;               // 0x050 not in a covered area
	float m_intensity;           // 0x054 0 - 1
	float m_aspect;              // 0x058 camera aspect ratio
	sSnowSlot m_slots[15];       // 0x05c
public: // PS2-DECL block: PS2 method names; return types unknown (void placeholder), all UNSURE-SIG
	void GetRandomPos(); // stripped on PS2, absent from PS2 function list (unused in LR2.MAP): cWorldSnow::GetRandomPos()
	void SetupParticle(cParticle*); // stripped on PS2, absent from PS2 function list (unused in LR2.MAP): cWorldSnow::SetupParticle(cParticle*)
};

// VTABLE: LEGORACERS2 0x532af4
// SIZE 0xa8
class cWorldSnowManager : public cObject {
public:
	// FUNCTION: LEGORACERS2 0x403910 FOLDED
	int ReInitialisable() { return 0; } // VTable0x14
	cWorldSnowManager(sObjectDesc* p_desc);

	void InitialiseObject();          // slot 4 (0x46e9b0): create the cSnows
	int UpdateObject(float p_time); // VTable0x18: slot 6 (0x46d6f0 in the rain unit, same code): update them
	void ShutDownObject();          // slot 7 (0x46eb00): destroy them
	void Render();          // slot 12 (0x46ead0, shared with the rain): queue them for drawing

	cWorldSnow* m_snow[4];       // 0x58
	int m_count;            // 0x68
	sWorldSnowDesc m_desc;  // 0x6c
};

// VTABLE: LEGORACERS2 0x532b44
class cRegisterWorldSnow : public cObjectFactory {
public:
	cRegisterWorldSnow(const char* p_name) : cObjectFactory(p_name) {}

	// FUNCTION: LEGORACERS2 0x46eb70
	cObject* MakeGameObj(int p_unused, void* p_desc) { return new cWorldSnowManager((sObjectDesc*) p_desc); }
};

extern cRegisterWorldSnow g_worldSnowFactory; // 0x571ba0

extern cObjectFactory* g_unk0x54714c;

#endif // WORLDSNOW_H
