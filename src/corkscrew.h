#ifndef CORKSCREW_H
#define CORKSCREW_H

#include "effectsmanager.h"
#include "weapon.h"
#include "slizerdisk.h"
#include "skidmark.h"

struct sContact;
class cSpinner;

class cCollisionInfo;
class cPhysicsCollInfo;

// Unit 0x483530 - 0x485a10: the corkscrew weapon (kind 4 at +0x180; models
// "corkscrew_drill.md2" and "corkscrew_rocket.md2", sounds "csfire.vag", "CSfly.vag",
// "bhhit.vag", "CSDrill.vag", textures "corkscrew_trail_01..04.tga"). A cWeapon subclass of 0x5bc
// bytes made by hand (not through a factory): a drill model (cGeneralMobile), a spinner and a
// sensor ride along with the rocket, and a ring of eight textured quads draws the trail.
// Everything about the class is provisional.

// One vertex of a trail quad (0x18 bytes). Arrays of them are built by the vector constructor
// iterator with the shared empty constructor 0x409190 (here an empty out-of-line constructor).
struct sCorkVertex {
	// The shared empty constructor (D1: inline, folded by the linker).
	// FUNCTION: LEGORACERS2 0x409190 FOLDED
	sCorkVertex() {}

	Vector m_unk0x00;        // 0x00
	unsigned int m_colour;  // 0x0c
	float m_u;              // 0x10
	float m_v;              // 0x14
};

// Author form (A6, crk1 PLAUSIBLE): the first two fields sit in a base with its own constructor, so the type store and
// the store at +0x08 belong to two constructors (the original orders the vector-constructor pushes among them;
// vc6_scheduling.md 7.5). Which of the two fields was the sub-object in the original is a guess.
struct sCorkQuadHead {
	sCorkQuadHead(int p_type) : m_unk0x00(p_type) {}

	int m_unk0x00;             // 0x00
	int m_unk0x04;             // 0x04
};
// One of the eight trail quads (0x70 bytes); the renderer takes the whole record (queue type 3).
// SIZE 0x70
struct sCorkQuad : public sCorkQuadHead {
	sCorkQuad() : sCorkQuadHead(2), m_unk0x08(0) {}

	short m_unk0x08;           // 0x08
	short m_unk0x0a;           // 0x0a
	int m_texture;             // 0x0c
	sCorkVertex m_verts[4];    // 0x10
};

// Hit report of the sensor (0x48d880): the point where it touched something.
struct sCorkHit {
	char m_unk0x00[0x0c];
	Vector m_unk0x0c;      // 0x0c
	char m_unk0x18[0x0c];
	float m_unk0x24;      // 0x24 distance
	char m_unk0x28[0x08];
};

// The sensor that rides along (constructed by 0x48d590 from the static description 0x576000) is
// the slizer disk's cWeaponSensor (slizerdisk.h); 0x48d880 fills the 0x0c / 0x24 fields of a sCorkHit.
typedef cWeaponSensor cCorkscrewSensor;

// The effects manager's spark / smoke spawner (gTheGameManager.m_pEffectsManager->m_unk0x64, class cExplosionManager) and
// its trail list (m_unk0x70, class cUnk0x47a2d0): views with the functions the corkscrew calls.
class cCorkSpawnerView {
public:
	cExplosionManager* FUN_inline_Real() { return (cExplosionManager*) this; }
	void InitiateFireball(Vector* p_pos, float p_scale) { FUN_inline_Real()->InitiateFireball(*p_pos, p_scale); }
	void InitiateBlastRing(Vector* p_pos, float p_a, float p_b, float p_c, float p_d, cBGRA p_colour1, cBGRA p_colour2, const Vector* p_e)
	{
		FUN_inline_Real()->InitiateBlastRing(*p_pos, p_a, p_b, p_c, p_d, p_colour1, p_colour2, p_e);
	}
	void Initiate(Vector* p_pos, float p_a, int p_b) { FUN_inline_Real()->Initiate(*p_pos, p_a, p_b); }
};

// cEffectSkidmarks (skidmark.h) takes its arguments as raw words.
class cCorkTrailView {
public:
	cEffectSkidmarks* FUN_inline_Real() { return (cEffectSkidmarks*) this; }
	int StartSkidmark(float p_life, Vector* p_pos, Vector* p_dir, unsigned int* p_colour)
	{
		return FUN_inline_Real()->StartSkidmark(p_life, *p_pos, *p_dir, *(const cBGRA*) p_colour);
	}
	void AddSkidmark(int p_handle, Vector* p_pos, Vector* p_dir, unsigned int* p_colour)
	{
		FUN_inline_Real()->AddSkidmark(p_handle, *p_pos, *p_dir, *(const cBGRA*) p_colour);
	}
	void CloseSkidmark(int* p_handle) { FUN_inline_Real()->CloseSkidmark(*p_handle); }
};

// Static descriptions (constructed at start-up by 0x4835e0, 0x4836e0 and 0x483880; descinit.h types):
// the spinner (0x573a80, sSpinnerDescInit, descinit.h), the drill (0x573eb8) and the weapon itself (0x573fb0).

// Helpers of the update (0x484a60): velocity = momentum * scale (the scale stays on the FPU stack), and
// a matrix column from three by-value floats (the original copies the columns through the FPU).
inline void FUN_inline_CorkScale(Vector* p_out, const Vector* p_in, float p_s)
{
	p_out->m_x = p_in->m_x * p_s;
	p_out->m_y = p_in->m_y * p_s;
	p_out->m_z = p_in->m_z * p_s;
}

inline void FUN_inline_CorkColumn(Matrix& p_m, int p_c, float p_x, float p_y, float p_z)
{
	p_m.m_m[0][p_c] = p_x;
	p_m.m_m[1][p_c] = p_y;
	p_m.m_m[2][p_c] = p_z;
}

// SIZE 0x5bc
// VTABLE: LEGORACERS2 0x5336b4 cObject
// VTABLE: LEGORACERS2 0x533664 cMobilePhysics
class cWeaponCorkScrew : public cWeapon {
public:
	cWeaponCorkScrew(sInitLegoWeapon* p_desc); // 0x483a50
	~cWeaponCorkScrew();                          // 0x483b00 (0x483ae0 is the deleting destructor)

	void InitialiseObject();             // slot 4: 0x483b20
	int UpdateObject(float p_time);    // VTable0x18: slot 6: 0x484a60
	void ShutDownObject();             // slot 7: 0x4845b0
	int UpdatePhysics();                // slot 8: 0x4857b0 (and the body's slot 0x2c)
	int PreparePhysics();                // slot 9: 0x485520 (and the body's slot 0x30)
	void Render();             // slot 12: 0x485110
	int PreventCollisionImpulse(sContact* p_contact);  // body slot 0x34: 0x485990
	void CollisionCallBack(cCollisionInfo* p_info, cPhysicsCollInfo& p_phys);      // body slot 0x3c: 0x485980 (mobilebody.h names it apart from cObject's)
	// FUNCTION: LEGORACERS2 0x483ac0
	virtual int GetObjectSize() { return sizeof(*this); }
	// FUNCTION: LEGORACERS2 0x483ad0
	virtual float GetTotalWeaponEffectTime() { return m_CorkBuildTime + m_CorkFireTime; }

	static const float m_CorkBuildTime; // PS2 names
	static const float m_CorkFireTime;
	virtual void ActivateWeapon(cLegoRacer* p_owner); // 0x4846c0: take the kart (a cLegoRacer*)
	virtual void UseWeapon();       // 0x484750
	virtual void DeactivateWeapon();       // 0x484960

	void AddFurrow(Vector* p_pos, int p_flag);
	void StopFurrow();
	void InitEngineEffect();
	void UpdateEngineEffect();

	int m_unk0x194;                 // 0x194
	int m_unk0x198;                 // 0x198
	float m_unk0x19c;               // 0x19c time since launch
	int m_unk0x1a0;                 // 0x1a0 phase (1 launch, 2 / 3 flying)
	int m_unk0x1a4;                 // 0x1a4 hit something
	int m_unk0x1a8;                 // 0x1a8
	Vector m_unk0x1ac;               // 0x1ac heading
	Vector m_unk0x1b8;               // 0x1b8 wanted heading
	Vector m_unk0x1c4;               // 0x1c4 thrust
	Vector m_unk0x1d0;               // 0x1d0 offset from the kart
	Vector m_unk0x1dc;               // 0x1dc trail direction
	float m_unk0x1e8;               // 0x1e8
	int m_unk0x1ec;                 // 0x1ec
	int m_unk0x1f0;                 // 0x1f0
	cGeneralMobile* m_unk0x1f4;     // 0x1f4 drill model
	cSpinner* m_unk0x1f8;           // 0x1f8
	cBGRA m_unk0x1fc;         // 0x1fc colour
	cBGRA m_unk0x200;         // 0x200 colour
	int m_unk0x204;                 // 0x204 trail handle
	cCorkscrewSensor* m_unk0x208;   // 0x208
	Vector m_unk0x20c;               // 0x20c
	int m_unk0x218[4];              // 0x218 trail textures
	int m_unk0x228;                 // 0x228
	sCorkQuad m_unk0x22c[8];        // 0x22c
	cSoundVoice* m_unk0x5ac[4];     // 0x5ac launch, fly loop, explode, drill
};

// 0x576fc8 is eventnames.h's g_hitByCorkScrew.

// An sInitWeaponSlizer (slizerdisk.h): the PS2 and PC initialisers have the slizer one's extra temporary -> global copy
// (the bloodhound / icespikes ones construct in place), and its name is the slizer's ("Weapon slizer"). UNSURE (op144).
extern sInitWeaponSlizer DefaultLWCorkScrewInit;

#endif // CORKSCREW_H
