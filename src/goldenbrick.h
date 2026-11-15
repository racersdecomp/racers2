#ifndef GOLDENBRICK_H
#define GOLDENBRICK_H

#include "collisiongrid.h"
#include "effectsmanager.h"
#include "generalstatic.h"
#include "model.h"
#include "modelinstance.h"
#include "particlepool.h"

// Unit 0x43b370 - 0x43c230: the golden bricks ("cGoldenBrick", factory string at 0x541e6c, factory
// object g_goldenBrickFactory at 0x56cbd0). Three of them (numbered 1-3 by the last character of the
// object's name) are hidden in each world; once collected they are recorded in the save game and
// are not created again.
//
// The brick is a cGeneralStatic with a collision body (cUnk0x54 part at +0x58) and no model of its
// own: when it is alive it draws six copies of one of two shard models ("gbshard_01.MD2" /
// "gbshard_02.MD2", alternating) arranged in a ring that spins around it, plus a trail of dust
// sprites from the particle pool (85 slots, texture "snowflake2.tga"). Hitting it while it is in
// state 1 sends the "HIT A GOLDEN BRICK" event to the other body (g_hitAGoldenBrick) and the
// receiver (the player's car) calls FUN_0043c140(1) to start the fade-out.
//
// m_state (0xb4):  0 = visible and idle, 1 = fully faded out / collected (collision still reports),
//                  2 = fading out (m_fade 1 -> 0), 3 = fading in (m_fade 0 -> 1).
//                  A brick that is already in the save game never gets a model (see FUN_004a2f10).
//
// External callers (other units, 18 of them through the sUnk0x08 constructor 0x43b860 plus the save game
// code through cSaveTracked::FUN_0043c190 in gameprogress.h) only need FUN_0043c140 / FUN_0043c190
// and the vtables; everything else is internal.
//
// SIZE 0x128
// VTABLE: LEGORACERS2 0x530f3c cObject
// VTABLE: LEGORACERS2 0x530eec cUnk0x54
class cGoldenBrick : public cGeneralStatic {
public:
	cGoldenBrick(sObjectDesc* p_desc); // 0x43b4e0, out of line (called from the factory)

	// Slot 4 of the cObject vtable (0x43b550): clears the render flags (FUN_00439b50) or, when the
	// brick is still in the world, builds the model instance, the shard models, the rotations and
	// the particle slots. Ends with cGeneralStatic::FUN_004a2f10.
	void FUN_004a2f10();
	// Slot 6 (0x43b980): per-frame update. Spins the rotation, spawns dust sprites into the ring buffer
	// m_nodes (one every m_spawnInterval ticks), ages the live ones and runs the fade. Returns 0.
	int VTable0x18(float p_time);
	// Slot 7 (0x43b8c0): releases the texture, the sprite slots, the shard models, the model instance and
	// unregisters from the save game. Starts with cGeneralStatic::FUN_004a2fe0.
	void FUN_004a2fe0();
	// Slot 12 (0x43bce0): draws the six shards, then queues the sprites (VTable0x34) with the renderer.
	void FUN_004aa790();
	// Slot 13 (0x43bee0): the render queue callback; draws the dust sprites (cObject::VTable0x34(int)).
	void VTable0x34(int p_a);
	// Slot 20 (0x43b540): returns 0x128.
	virtual int VTable0x50() { return sizeof(*this); }

	// cUnk0x54 slot 13 (0x43c100): collision response. In state 1 it notifies the other object.
	// The original function is entered with this = the cUnk0x54 part (this - 0x58 is the brick); here
	// the compiler generates an adjusting thunk instead.
	int VTable0x34(sContact* p_contact);

	// 0x43c140: p_collected 0 = fade in (state 3), non-zero = hide and fade out (state 2).
	void FUN_0043c140(int p_collected);
	// 0x43c190: FUN_0043c140(0). Called through cSaveTracked::FUN_0043c190 (gameprogress.h).
	void FUN_0043c190();
	// 0x43c1a0: p_out = quaternion for a rotation of p_angle (radians) around p_axis (not normalised).
	// A member in the original (ecx is passed but unused).
	void FUN_0043c1a0(sQuat* p_out, const sVec3* p_axis, float p_angle);
	// 0x43c060: draws one shard: temporarily installs the brick's own instance (m_inst) as m_unk0x48,
	// places it at p_pos with rotation p_rot and the model p_model, and queues the model.
	void FUN_0043c060(const sVec3* p_pos, const sQuat* p_rot, cModel* p_model);
	// 0x439b50 (in the neighbouring cBonusVortex unit, a cObject-level helper that clears or sets the
	// render/active flag bits 1, 2, 3 (and 0x2000000 when re-enabling)). Called with 0 to hide the brick
	// and with 1 to show it... see stubs_u11.cpp for the implementation used until that unit lands.
	void FUN_00439b50(int p_param);

	int m_state;                 // 0xb4
	float m_fade;                // 0xb8 1 = fully shown
	cModel* m_shards[2];         // 0xbc the two shard models
	cUnk0x48* m_inst;            // 0xc4 model instance that draws the shards
	sQuat m_rot;                 // 0xc8 current orientation of the ring
	sQuat m_spin;                // 0xd8 rotation applied between consecutive shards
	sQuat m_step;                // 0xe8 per-frame rotation of m_rot
	sQuat m_tilt;                // 0xf8 fixed tilt of every shard
	float m_angle;               // 0x108 phase of the vertical bobbing of the shards, 0 - 2 pi
	float m_spawnTimer;          // 0x10c
	float m_spawnInterval;       // 0x110 20.0f
	int m_head;                  // 0x114 next slot of m_nodes
	int m_count;                 // 0x118 0x55
	sUnk0x67a318Node** m_nodes;  // 0x11c
	int m_texture;               // 0x120 "snowflake2.tga"
	int m_counter;               // 0x124 updates since the last re-normalisation of m_rot
};

// VTABLE: LEGORACERS2 0x530edc
class cGoldenBrickFactory : public cObjectFactory {
public:
	cGoldenBrickFactory(const char* p_name) : cObjectFactory(p_name) {}

	cObject* FUN_004a3e60(int p_unused, sObjectDesc* p_desc); // 0x43b4b0
};

extern cGoldenBrickFactory g_goldenBrickFactory; // 0x56cbd0

// The save game (g_unk0x554484 / g_saveGame at 0x554484). The real class is in gameprogress.h
// (worktree g15, cSaveGame); this partial declaration is what this unit needs. At integration remove
// it and the two stubs in stubs_u11.cpp, and change cSaveTracked in gameprogress.h to cGoldenBrick.
class cSaveGame {
public:
	int FUN_004111b0(cGoldenBrick* p_brick); // 0x4111b0: register; returns 1 when the brick has not been collected yet
	void FUN_00411230(cGoldenBrick* p_brick); // 0x411230: unregister
};
class cUnk0x554484;
extern cUnk0x554484* g_unk0x554484;

extern float g_unk0x579128; // 0x579128 (frame rate related; the dust sprite lifetime is 50 * this frames)

#endif // GOLDENBRICK_H
