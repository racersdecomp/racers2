#ifndef TBWEAPON_H
#define TBWEAPON_H

#include "weapon.h"
#include "effectsmanager.h"
#include "textureuv.h"

class cSoundVoice;

// Unit 0x48e470 - 0x48fd30: a weapon whose sounds are "tbfire.vag", "tbdrop.vag" and
// "loops\tbcharge.vag" (the class name is a guess: "TB" is all the strings give). It charges, then
// blows an expanding, wobbling bubble sphere (texture "bubble.tga") around the kart; every other
// racer caught inside the sphere is hit once (the racer's slot 0x80, kind 6). Kind 6 at +0x180,
// 0x258 bytes, four of them are made by hand (not through a factory) by the pool at 0x48e4f0's
// caller. Names are guesses.

// Texture coordinate pair.
// The vertex buffer (cRenderGroup::m_unk0x0c) with the slots this unit uses (cVertexBuffer stops at 0x58).
class cTBVertexBuffer {
public:
	virtual void Delete() = 0;
	virtual int Open(int p_start, int p_count, int p_flags, int p_unk) = 0; // lock
	virtual void Close(int p_flag) = 0;                                     // unlock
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
	virtual void SetNextVertex() = 0;            // next vertex
	virtual void VTable0x54() = 0;
	virtual void VTable0x58() = 0;
	virtual void VTable0x5c() = 0;
	virtual Vector* GetNormal() = 0;            // the current vertex's normal
	virtual void VTable0x64() = 0;
	virtual void VTable0x68() = 0;
	virtual void VTable0x6c() = 0;
	virtual void VTable0x70() = 0;
	virtual void VTable0x74() = 0;
	virtual void SetVector(const Vector* p_pos) = 0;      // set the position
	virtual void VTable0x7c() = 0;
	virtual void SetNormal(const Vector* p_normal) = 0;   // set the normal
	virtual void VTable0x84() = 0;
	virtual void VTable0x88() = 0;
	virtual void VTable0x8c() = 0;
	virtual void SetTextureCoord(int p_set, const cTextureUV* p_uv) = 0; // set a texture coordinate pair
};

// cMobilePhysics (the part at +0x58 of a cGeneralMobile) with the method this unit calls.
class cTBBody : public cMobilePhysics {
public:
	// UpdateVelAndw (the velocity update) is cMobilePhysics's (mobilebody.cpp).

};

// The effects manager's cExplosionManager (flare.h: gTheGameManager.m_pEffectsManager->m_unk0x64) with the spawner this unit calls.
class cTBEffects : public cExplosionManager {
};

// UNSURE-NAME: states of cWeaponThunderBall::m_state, named after what the code does in each.
enum eThunderBallState {
	tThunderBallStateReady = 0,
	tThunderBallStateCharging = 2,
	tThunderBallStateBlast = 3,
	tThunderBallStateFading = 4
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
	void RenderDirectly(void* p_a);       // VTable0x34: slot 13: 0x48fc80 draw
	// FUNCTION: LEGORACERS2 0x48e510 FOLDED
	virtual int GetObjectSize() { return sizeof(cWeaponThunderBall); }
	// FUNCTION: LEGORACERS2 0x48e520
	virtual float GetVersionNumber() const { return m_ThunderBuildTime + m_ThunderFireTime; }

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
	virtual void ActivateWeapon(cLegoRacer* p_a);  // 0x48f060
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
	eThunderBallState m_state;                  // 0x1b0 2 charging / flying, 3 blast, 4 fading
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
	cBGRA m_blastColor0;         // 0x210
	cBGRA m_blastColor1;         // 0x214
	Vector m_pos;                  // 0x218
	Vector m_angle;                // 0x224
	Vector m_angleSpeed;           // 0x230
	Quaternion m_quat;                 // 0x23c
	cSoundVoice* m_fire;          // 0x24c "Fire"
	cSoundVoice* m_drop;          // 0x250 "Drop"
	cSoundVoice* m_charge;        // 0x254 "Charge"
public: // PS2-DECL block: PS2 method names; return types unknown (void placeholder), all UNSURE-SIG
	void GetTotalWeaponEffectTime(); // PS2-DECL: cWeaponThunderBall::GetTotalWeaponEffectTime()
};

#endif // TBWEAPON_H
