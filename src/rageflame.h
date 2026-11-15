#ifndef RAGEFLAME_H
#define RAGEFLAME_H

#include "model.h"
#include "particlepool.h"

extern float g_unk0x579114; // (defined in stubs_game.cpp until its owner is merged)

// Unit 0x475bb0 - 0x476f10: the rage flame effect (texture "rageflame_01.tga" .. "08"). A
// registered effect of the particle pool (the five-slot interface: init, update, queue for
// drawing, draw, shut down) that keeps up to 32 flame trails of up to 16 points each. The name
// cRageFlame is a guess from the texture.

// One point of a trail. The constructor is empty (the vector constructor iterator calls 0x409190,
// the folded empty constructor).
// SIZE 0x20
struct sRageFlamePoint {
	sRageFlamePoint() {}

	sVec3 m_pos;  // 0x00
	float m_dist; // 0x0c distance from the previous point
	sVec3 m_dir;  // 0x10
	float m_life; // 0x1c counts down to 0
};

// One trail.
// SIZE 0x220
struct sRageFlameTrail {
	sRageFlamePoint m_points[16]; // 0x000
	int m_state;                  // 0x200 1 = active
	short m_count;                // 0x204 points in use
	short m_unk0x206;             // 0x206
	float m_unk0x208;             // 0x208
	float m_unk0x20c;             // 0x20c
	float m_unk0x210;             // 0x210
	int m_id;                     // 0x214
	sRageFlameTrail* m_prev;      // 0x218
	sRageFlameTrail* m_next;      // 0x21c
};

// The mesh renderer g_unk0x549dfc->m_unk0x7c as this unit uses it.
class cRageRenderer {
public:
	virtual void VTable0x00(int p_a, int p_b, void* p_object, int p_c) = 0;

	int m_unk0x04;
	int m_unk0x08;
	int m_unk0x0c;
	int m_unk0x10;
	int m_unk0x14; // 0x14
	int m_unk0x18;
	int m_unk0x1c; // 0x1c
};

// SIZE 0x4440
// VTABLE: LEGORACERS2 0x532f40
class cRageFlame : public cUnk0x67a318Client {
public:
	cRageFlame();

	void VTable0x00();        // 0x475ce0 init (not decompiled)
	int VTable0x04();         // update
	void VTable0x08();        // queue for drawing
	void VTable0x0c(int p_a); // draw
	void VTable0x10();        // shut down

	void FUN_00476040();
	int FUN_00476d40(sVec3 p_dir);                           // direction is too steep
	void FUN_004766c0(float* p_pos, int p_unk, int p_id, int p_flag);
	void FUN_004767c0(float* p_pos, int p_unk, int p_id, int p_flag, sRageFlameTrail* p_prev);

	int m_count;                 // 0x0004
	sRageFlameTrail m_trails[32]; // 0x0008
	int m_textures[8];           // 0x4408
	sModelMesh* m_mesh;          // 0x4428
	int m_material;              // 0x442c
	int m_frame;                 // 0x4430 16.16 fixed point
	int m_frameStep;             // 0x4434
	int m_frameEnd;              // 0x4438
	int m_unk0x443c;             // 0x443c
};

#endif // RAGEFLAME_H
