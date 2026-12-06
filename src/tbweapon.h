#ifndef TBWEAPON_H
#define TBWEAPON_H

#include "weapon.h"
#include "sounddesc.h"
#include "model.h"
#include "effectsmanager.h"
#include "camera.h"
#include "carai.h"
#include "controller.h"
#include "flare.h"
#include "terrain.h"
#include "random.h"
#include "memmanager.h"
#include "rendererview.h"

// Unit 0x48e470 - 0x48fd30: a weapon whose sounds are "tbfire.vag", "tbdrop.vag" and
// "loops\tbcharge.vag" (the class name is a guess: "TB" is all the strings give). It charges, then
// blows an expanding, wobbling bubble sphere (texture "bubble.tga") around the kart; every other
// racer caught inside the sphere is hit once (the racer's slot 0x80, kind 6). Kind 6 at +0x180,
// 0x258 bytes, four of them are made by hand (not through a factory) by the pool at 0x48e4f0's
// caller. Names are guesses.

// The renderer at gpRenderer, slots up to 0x100 with the signatures this unit needs (model.h's
// cRenderer declares slot 0x44 with three arguments and slot 0x30 without any).
class cTBRenderer {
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
	virtual void VTable0x30(Matrix* p_rot, Vector* p_pos) = 0; // set the world transform
	virtual void VTable0x34() = 0;
	virtual void VTable0x38() = 0;
	virtual void VTable0x3c() = 0;
	virtual void VTable0x40() = 0;
	virtual cVertexBufferView* VTable0x44(int p_a, int p_b, int p_c, int p_d) = 0; // make a vertex buffer
	virtual void VTable0x48(cRenderGroup* p_mesh) = 0;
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
	virtual cIndexBufferView* VTable0x100(int p_a, int p_b) = 0; // make an index buffer
};

// Texture coordinate pair.
struct sTBUV {
	float m_u;
	float m_v;
};

// The vertex buffer (cRenderGroup::m_unk0x0c) with the slots this unit uses (cVertexBufferView stops at 0x58).
class cTBVertexBuffer {
public:
	virtual void VTable0x00() = 0;
	virtual int VTable0x04(int p_start, int p_count, int p_flags, int p_unk) = 0; // lock
	virtual void VTable0x08(int p_flag) = 0;                                     // unlock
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
	virtual void VTable0x50() = 0;            // next vertex
	virtual void VTable0x54() = 0;
	virtual void VTable0x58() = 0;
	virtual void VTable0x5c() = 0;
	virtual Vector* VTable0x60() = 0;          // the current vertex's normal
	virtual void VTable0x64() = 0;
	virtual void VTable0x68() = 0;
	virtual void VTable0x6c() = 0;
	virtual void VTable0x70() = 0;
	virtual void VTable0x74() = 0;
	virtual void VTable0x78(const Vector* p_pos) = 0;      // set the position
	virtual void VTable0x7c() = 0;
	virtual void VTable0x80(const Vector* p_normal) = 0;   // set the normal
	virtual void VTable0x84() = 0;
	virtual void VTable0x88() = 0;
	virtual void VTable0x8c() = 0;
	virtual void VTable0x90(int p_set, const sTBUV* p_uv) = 0; // set a texture coordinate pair
};

// The force-feedback side of the input device (cControllerInputDevice has only four slots).
class cTBDevice {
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
	virtual int VTable0x24() = 0;                       // has force feedback
	virtual void VTable0x28(int p_a, float p_b) = 0;    // rumble
	virtual void VTable0x2c() = 0;
	virtual void VTable0x30() = 0;
	virtual void VTable0x34(float p_a) = 0;
	virtual void VTable0x38() = 0;
	virtual void VTable0x3c() = 0;
	virtual void VTable0x40() = 0;
	virtual void VTable0x44() = 0;
	virtual void VTable0x48() = 0;                      // stop
};

// cMobilePhysics (the part at +0x58 of a cGeneralMobile) with the method this unit calls.
class cTBBody : public cMobilePhysics {
public:
	// UpdateVelAndw (the velocity update) is cMobilePhysics's (mobilebody.cpp).

	float FUN_inline_Unk0x120() { return *(float*) ((char*) this + 0x120); }
};

// The effects manager's cExplosionManager (flare.h: g_unk0x55449c->m_unk0x64) with the spawner this unit calls.
class cTBEffects : public cExplosionManager {
};

// SIZE 0x258
// VTABLE: LEGORACERS2 0x533ed8 cObject
// VTABLE: LEGORACERS2 0x533e88 cMobilePhysics
class cWeaponThunderBall : public cWeapon {
public:
	cWeaponThunderBall(sGeneralMobileDesc* p_desc); // 0x48e4f0
	~cWeaponThunderBall();                          // 0x48e550 (the scalar deleting destructor 0x48e530 is generated)

	void InitialiseObject();            // slot 4: 0x48e570 build the mesh, textures and sounds
	int UpdateObject(float p_time);   // VTable0x18: slot 6: 0x48f1d0
	void ShutDownObject();            // slot 7: 0x48efc0
	void Render();            // slot 12: 0x48fbf0 queue for drawing
	void RenderDirectly(int p_a);       // VTable0x34: slot 13: 0x48fc80 draw
	// FUNCTION: LEGORACERS2 0x48e510 FOLDED
	virtual int GetObjectSize() { return sizeof(cWeaponThunderBall); }
	// FUNCTION: LEGORACERS2 0x48e520
	virtual float GetVersionNumber() { return m_ThunderBuildTime + m_ThunderFireTime; }

	static const float m_ThunderBuildTime; // PS2 names
	static const float m_ThunderFireTime;
	// The ball's mesh: a grid of m_XComplexity x m_YComplexity quads. Only the two deltas are read at run time; the
	// five ints fold into every use and stay in .rdata unreferenced (0x533e6c - 0x533e7c), as on PS2.
	static const int m_XComplexity;
	static const int m_YComplexity;
	static const int m_NumIndices;
	static const int m_NumTriangles;
	static const int m_NumVectors;
	static const float m_GV_UDelta;
	static const float m_GV_VDelta;
	virtual void ActivateWeapon(int p_a);  // 0x48f060
	virtual void UseWeapon();      // 0x48f0d0
	virtual void DeactivateWeapon();      // 0x48f190

	int RadiusCollisionCheck(int p_state, int p_value);
	void GenerateVertices(float p_radius, int p_mode);

	int m_unk0x194;               // 0x194
	int m_unk0x198;               // 0x198
	float m_time;                 // 0x19c seconds since the shot
	float m_radius;               // 0x1a0 radius of the sphere
	int m_unk0x1a4;               // 0x1a4
	float m_radiusSpeed;          // 0x1a8
	float m_fade;                 // 0x1ac 0 - 1
	int m_state;                  // 0x1b0 2 charging / flying, 3 blast, 4 fading
	int m_phase;                  // 0x1b4 0 waiting, 1 released, 2 charging
	int m_wavePhase;              // 0x1b8 0 - 16, rotates the wobble
	int m_hit[8];                 // 0x1bc per racer: already hit
	cRenderGroup* m_mesh;           // 0x1dc
	float* m_params;              // 0x1e0 the material's colours
	int m_material;               // 0x1e4
	int m_tex1;                   // 0x1e8 bubble texture
	int m_tex2;                   // 0x1ec sky box texture
	float m_color0[4];            // 0x1f0
	float m_color1[4];            // 0x200
	sColour m_blastColor0;        // 0x210
	sColour m_blastColor1;        // 0x214
	Vector m_pos;                  // 0x218
	Vector m_angle;                // 0x224
	Vector m_angleSpeed;           // 0x230
	Quaternion m_quat;                 // 0x23c
	cSoundVoice* m_fire;          // 0x24c "Fire"
	cSoundVoice* m_drop;          // 0x250 "Drop"
	cSoundVoice* m_charge;        // 0x254 "Charge"
};

#endif // TBWEAPON_H
