#ifndef RAGEFLAME_H
#define RAGEFLAME_H

#include "model.h"
#include "particlepool.h"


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
// PS2 eFlameTrailStatus (sFlameTrail::Status).
enum eFlameTrailStatus {
	eFTS_Open = 1,
	eFTS_Complete = 2
};

struct sRageFlameTrail {
	sRageFlamePoint m_points[c_flameTrailPoints]; // 0x000
	eFlameTrailStatus m_status;   // 0x200 PS2 Status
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

// The vertex buffer of the flame mesh (a renderer object, reached through its vtable).
class cRageVertexBuffer {
public:
	virtual void Delete() = 0;
	virtual int Open(int p_start, int p_count, int p_flags, int p_unk) = 0; // lock
	virtual void Close(int p_flag) = 0; // unlock
	virtual void VTable0x0c() = 0;
	virtual void VTable0x10() = 0;
	virtual void Copy() = 0;
	virtual void SetModifiable() = 0;
	virtual void SetDirectAccess() = 0;
	virtual void Optimise() = 0;
	virtual void GetHardwareBuffer() = 0;
	virtual void GetFlags() = 0;
	virtual void GetVertexSize() = 0;
	virtual void GetNumVertices() = 0;
	virtual void GetNumTextureCoords() = 0;
	virtual void GetVertexOffset() = 0;
	virtual void GetVectorOffset() = 0;
	virtual void GetNormalOffset() = 0;
	virtual void GetColourOffset() = 0;
	virtual void GetTextureCoordsOffset() = 0;
	virtual void SetVertex(int p_index) = 0; // seek
	virtual void SetNextVertex() = 0; // next vertex
	virtual void VTable0x54() = 0;
	virtual void VTable0x58() = 0;
	virtual void VTable0x5c() = 0;
	virtual void VTable0x60() = 0;
	virtual void VTable0x64() = 0;
	virtual void VTable0x68() = 0;
	virtual void VTable0x6c() = 0;
	virtual void VTable0x70() = 0;
	virtual void VTable0x74() = 0;
	virtual void SetVector(const Vector* p_pos) = 0; // set the position of the current vertex
	virtual void VTable0x7c() = 0;
	virtual void VTable0x80() = 0;
	virtual void VTable0x84() = 0;
	virtual void SetColour(const cBGRA* p_colour) = 0; // set the colour
	virtual void VTable0x8c() = 0;
	virtual void SetTextureCoord(int p_stage, const cTextureUV& p_uv) = 0; // set the texture coordinates
	virtual void VTable0x94() = 0;
};

// SIZE 0x4440
// VTABLE: LEGORACERS2 0x532f40
class cEffectFlameTrails : public cEffectRenderer {
public:
	cEffectFlameTrails();

	void Initialise();        // 0x475ce0 init (not decompiled)
	int Update();         // VTable0x04: update
	void Render();        // VTable0x08: queue for drawing
	void RenderDirectly(void* p_a); // draw
	void Shutdown();        // shut down

	void Reset();
	int IsFlameVertical(Vector p_dir);                           // direction is too steep
	void DropTrail(Vector& p_pos, Vector& p_dir, cAtomPhysics* p_owner, int p_flag);  // add a point to the owner's trail
	void StartANewTrail(Vector& p_pos, Vector& p_dir, cAtomPhysics* p_owner, int p_flag, sRageFlameTrail* p_prev); // start a trail
	void ExtendTrail(Vector& p_pos, Vector& p_dir, int p_flag, sRageFlameTrail* p_trail); // extend a trail
	void UpdateFlamePoint(Vector& p_dir, sRageFlameTrail* p_trail); // the sideways vector of the last point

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
