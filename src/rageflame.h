#ifndef RAGEFLAME_H
#define RAGEFLAME_H

#include "model.h"
#include "particlepool.h"
#include "objectlist.h"

extern float g_unk0x579114; // (defined in stubs_game.cpp until its owner is merged)

// Unit 0x475bb0 - 0x476f10: the rage flame effect (texture "rageflame_01.tga" .. "08"). A
// registered effect of the particle pool (the five-slot interface: init, update, queue for
// drawing, draw, shut down) that keeps up to 32 flame trails of up to 16 points each. The name
// cEffectFlameTrails is a guess from the texture.

// One point of a trail. The constructor is empty (the vector constructor iterator calls 0x409190,
// the folded empty constructor).
// SIZE 0x20
struct sRageFlamePoint {
	// FUNCTION: LEGORACERS2 0x409190 FOLDED
	sRageFlamePoint() {}

	Vector m_pos;  // 0x00
	float m_dist; // 0x0c distance from the previous point
	Vector m_dir;  // 0x10
	float m_life; // 0x1c counts down to 0
};

// Pool sizes: points per trail and trails per manager.
enum { c_flameTrailPoints = 16, c_flameTrails = 32 };

// One trail.
// SIZE 0x220
struct sRageFlameTrail {
	sRageFlamePoint m_points[c_flameTrailPoints]; // 0x000
	int m_state;                  // 0x200 1 = active
	short m_count;                // 0x204 points in use
	short m_unk0x206;             // 0x206
	float m_unk0x208;             // 0x208
	float m_unk0x20c;             // 0x20c
	float m_unk0x210;             // 0x210
	int m_id;                     // 0x214
	sRageFlameTrail* m_prev;      // 0x218
	sRageFlameTrail* m_next;      // 0x21c

	// PS2 sFlameTrail statics (Flame Trail.cpp dead-data list, same order as this unit's constants)
	static const float TextureScalar;    // 0.25: texture U per unit of trail length
	static const float IntensityScalar1; // 0.05
	static const float IntensityScalar2; // 0.2
};

// The mesh renderer gpRenderer->m_unk0x7c as this unit uses it.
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

// The vertex buffer of the flame mesh (a renderer object, reached through its vtable).
class cRageVertexBuffer {
public:
	virtual void VTable0x00() = 0;
	virtual int VTable0x04(int p_start, int p_count, int p_flags, int p_unk) = 0; // lock
	virtual void VTable0x08(int p_flag) = 0; // unlock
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
	virtual void VTable0x4c(int p_index) = 0; // seek
	virtual void VTable0x50() = 0; // next vertex
	virtual void VTable0x54() = 0;
	virtual void VTable0x58() = 0;
	virtual void VTable0x5c() = 0;
	virtual void VTable0x60() = 0;
	virtual void VTable0x64() = 0;
	virtual void VTable0x68() = 0;
	virtual void VTable0x6c() = 0;
	virtual void VTable0x70() = 0;
	virtual void VTable0x74() = 0;
	virtual void VTable0x78(const Vector* p_pos) = 0; // set the position of the current vertex
	virtual void VTable0x7c() = 0;
	virtual void VTable0x80() = 0;
	virtual void VTable0x84() = 0;
	virtual void VTable0x88(const sColorBGRA* p_colour) = 0; // set the colour
	virtual void VTable0x8c() = 0;
	virtual void VTable0x90(int p_stage, const float* p_uv) = 0; // set the texture coordinates
	virtual void VTable0x94() = 0;
};

// The renderer gpRenderer as the flame uses it (see lightning.h for the same slots).
class cRageRendererView {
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
	virtual void VTable0x3c(Vector* p_a, int p_b, int p_c, int* p_d) = 0;
	virtual void VTable0x40() = 0;
	virtual cRageVertexBuffer* VTable0x44(int p_a, int p_size, int p_b, int p_c) = 0; // create a vertex buffer
	virtual void VTable0x48(cRenderGroup* p_mesh) = 0; // register a mesh
	virtual void VTable0x4c(cRenderGroup* p_mesh) = 0; // draw a mesh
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
	virtual cIndexBufferView* VTable0x100(int p_a, int p_b) = 0; // create an index buffer
};

// SIZE 0x4440
// VTABLE: LEGORACERS2 0x532f40
class cEffectFlameTrails : public cUnk0x67a318Client {
public:
	cEffectFlameTrails();

	void Initialise();        // 0x475ce0 init (not decompiled)
	int Update();         // VTable0x04: update
	void Render();        // VTable0x08: queue for drawing
	void RenderDirectly(int p_a); // draw
	void Shutdown();        // shut down

	void Reset();
	int IsFlameVertical(Vector p_dir);                           // direction is too steep
	void DropTrail(Vector* p_pos, Vector* p_dir, cUnk0x54* p_owner, int p_flag);  // add a point to the owner's trail
	void StartANewTrail(Vector* p_pos, Vector* p_dir, cUnk0x54* p_owner, int p_flag, sRageFlameTrail* p_prev); // start a trail
	void ExtendTrail(Vector* p_pos, Vector* p_dir, int p_flag, sRageFlameTrail* p_trail); // extend a trail
	void UpdateFlamePoint(Vector* p_dir, sRageFlameTrail* p_trail); // the sideways vector of the last point

	int m_count;                 // 0x0004
	sRageFlameTrail m_Trails[c_flameTrails]; // 0x0008
	int m_textures[8];           // 0x4408
	cRenderGroup* m_mesh;          // 0x4428
	int m_material;              // 0x442c
	int m_frame;                 // 0x4430 16.16 fixed point
	int TextureFrameDelta;             // 0x4434
	int TextureFrameMax;              // 0x4438
	int UpdateIntensities;             // 0x443c

	// Tuning constants. Names and order from the PS2 build's dead-data list for Flame Trail.cpp; the
	// derived ones are dynamically initialised (.bss), the rest are this unit's .rdata constants
	// (m_FrameRate, m_Grow and m_Hold are never read on PC).
	static const float m_MaxSectionTime;
	static float m_InitialFade;
	static float m_TerminalFade;
	static const float m_MaxSectionLength;
	static float m_InvMaxSectionLength;
	static float m_MaxSectionLengthSQ;
	static const float m_MaxLinkedLengthSQ;
	static const float m_FrameRate;
	static const float m_MaxSectionHeight;
	static const float m_Grow;
	static const float m_Hold;
	static const float m_SegWidth;
};

#endif // RAGEFLAME_H
