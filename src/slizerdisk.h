#ifndef SLIZERDISK_H
#define SLIZERDISK_H

#include "weapon.h"

class cSoundVoice;
class cParticle;
struct sContact;


class cCollisionInfo;
class cPhysicsCollInfo;

// gTheGameManager.m_pEffectsManager (flare.h) is the cEffectsManager; its m_unk0x64 (cExplosionManager) spawns the effects.
// sContact: collisiongrid.h (m_shapeA/m_shapeB->m_owner = the two objects); Vector: camera.h.

// Two vectors (0x18 bytes); arrays of them are built by the vector constructor iterator, the
// default constructor being the empty out-of-line 0x409190.
struct sSlizerVecPair {
	// FUNCTION: LEGORACERS2 0x409190 FOLDED
	sSlizerVecPair() {}

	Vector m_unk0x00;
	unsigned int m_unk0x0c; // colour
	float m_unk0x10;        // u
	float m_unk0x14;        // v
};

// Author form (A6, crk1 PLAUSIBLE): the first two fields sit in a base with its own constructor, so the type store and
// the store at +0x08 belong to two constructors (the original orders the vector-constructor pushes among them;
// vc6_scheduling.md 7.5). Which of the two fields was the sub-object in the original is a guess.
struct sSlizerVertexHead {
	sSlizerVertexHead(int p_type) : m_unk0x00(p_type) {}

	int m_unk0x00;                // 0x00 2
	int m_unk0x04;                // 0x04 2
};
// One of the 0x40 vertex records of the disk's trail ribbon (0x70 bytes).
struct sSlizerVertex : public sSlizerVertexHead {
	sSlizerVertex() : sSlizerVertexHead(2), m_unk0x08(0) {}

	short m_unk0x08;              // 0x08
	short m_unk0x0a;              // 0x0a
	int m_unk0x0c;                // 0x0c effect handle
	sSlizerVecPair m_unk0x10[4];  // 0x10
};

// The disk's sensor object: a small mobile ("disk sensor.md2") that follows the disk and records
// the nearest surface it touches. Created by hand with new (0x1a0 bytes).
// SIZE 0x1a0
// VTABLE: LEGORACERS2 0x533cf4 cObject
// VTABLE: LEGORACERS2 0x533ca4 cMobilePhysics
class cWeaponSensor : public cGeneralMobile {
public:
	virtual int UpdatePhysics(); // out of line (PS2)
	// FUNCTION: LEGORACERS2 0x403910 FOLDED
	int PreparePhysics() { return 0; }
	void Render() {}
	cWeaponSensor();
	virtual int PreventCollisionImpulse(sContact* p_contact); // cMobilePhysics slot 0x34: forwarder to cDiskSensorBody::PreventCollisionImpulse
	~cWeaponSensor();

	void InitialiseObject();
	void FUN_0048d830();           // reset the result
	int GetSensorInfo(sContact* p_out); // copy the result out, 0 if there is none
	void SetSensorPosition(const Vector& p_pos, const Vector& p_dir, const Vector& p_vel);

	int m_unk0x180;    // 0x180 hit count
	Vector m_unk0x184;  // 0x184 hit normal
	float m_unk0x190;  // 0x190 smallest distance
	Vector m_unk0x194;  // 0x194 sweep direction PS2? SensorPosition
};

// Body-side view of a cWeaponSensor: 0x48d6c0 is slot 13 of the cMobilePhysics vtable 0x533ca4 and is
// entered with this = the cMobilePhysics part (object + 0x58). Declared separately so that its
// this-pointer matches; the original has it in that vtable.
class cDiskSensorBody : public cMobilePhysics {
public:
	int PreventCollisionImpulse(sContact* p_contact); // collision callback
	// The cWeaponSensor this body is the second base of (same idiom as cWeaponIcespikes::FUN_inline_Crystal).
	cWeaponSensor* FUN_inline_Sensor() { return (cWeaponSensor*) ((char*) this - 0x58); }

	int m_unk0x128;     // 0x128 (object + 0x180) hit count
	Vector m_unk0x12c;   // 0x12c (object + 0x184) hit normal
	float m_unk0x138;   // 0x138 (object + 0x190) smallest distance
	Vector m_unk0x13c;   // 0x13c (object + 0x194) sweep direction
};

// One of the 0x40 recorded positions of the disk's trail (0x38 bytes).
struct sSlizerTrail {
	Vector m_unk0x00;  // 0x00 position
	Vector m_unk0x0c;  // 0x0c left edge of the ribbon
	Vector m_unk0x18;  // 0x18 right edge of the ribbon
	Vector m_unk0x24;  // 0x24 sideways direction
	float m_unk0x30;  // 0x30 half width (grows)
	float m_unk0x34;  // 0x34 age, 0 when unused
};

// The slizer disk weapon ("Weapon slizer"), 0x2cb8 bytes. Created by hand, not through an object
// factory.
// SIZE 0x2cb8
// VTABLE: LEGORACERS2 0x533c34 cObject
// VTABLE: LEGORACERS2 0x533be4 cMobilePhysics
class cWeaponSlizer : public cWeapon {
public:
	// FUNCTION: LEGORACERS2 0x485d30 FOLDED
	virtual float GetVersionNumber() const { return 1.0f; }
	static int m_ParticleTextureIndex; // PS2 cWeaponSlizer::m_ParticleTextureIndex (0x548c80)
	static int m_PolygonTextureIndex; // PS2 cWeaponSlizer::m_PolygonTextureIndex (0x548c84)
	// FUNCTION: LEGORACERS2 0x403910 FOLDED
	int ReInitialisable() { return 0; } // VTable0x14
	cWeaponSlizer(sGeneralMobileDesc* p_desc);
	virtual int PreventCollisionImpulse(sContact* p_contact); // cMobilePhysics slot 0x34 (0x48c8f0, this = body): PS2 PreventCollisionImpulse
	virtual void CollisionCallBack(cCollisionInfo* p_info, cPhysicsCollInfo& p_phys);     // cMobilePhysics slot 0x3c (0x48c880, this = body): PS2 CollisionCallBack

	void InitialiseObject();
	int UpdateObject(float p_time); // VTable0x18
	void ShutDownObject();
	int UpdatePhysics();
	int PreparePhysics();
	void Render();
	// FUNCTION: LEGORACERS2 0x48b8c0
	int GetObjectSize() { return sizeof(cWeaponSlizer); }
	void ActivateWeapon(cLegoRacer* p_a);
	void UseWeapon();
	void DeactivateWeapon();

	float GetLaunchRotation();
	void Launch();            // launch the disk
	void UpdateTrail(float p_time); // advance the trail
	void InitTrailParticles();
	void InitTrailPolys();
	void FreeTrailParticles();
	void LoadSounds();
	void FreeSounds();

	union {
		int m_unk0x194;             // 0x194
		float m_unk0x194f;          // (time since launch / since the weapon was taken)
	};
	union {
		int m_unk0x198;             // 0x198
		float m_unk0x198f;          // (spin angle)
	};
	union {
		int m_unk0x19c;             // 0x19c
		float m_unk0x19cf;          // (spin phase)
	};
	int m_unk0x1a0;                 // 0x1a0
	Vector m_unk0x1a4;               // 0x1a4 launch direction
	Vector m_unk0x1b0;              // 0x1b0
	float m_unk0x1bc;              // 0x1bc
	Vector m_unk0x1c0;              // 0x1c0 target velocity
	Vector m_unk0x1cc;              // 0x1cc
	int m_unk0x1d8;                // 0x1d8 bounce count
	cWeaponSensor* m_unk0x1dc;       // 0x1dc
	cParticle* m_unk0x1e0[0x30]; // 0x1e0 particles from the pool at 0x67a318
	int m_unk0x2a0;                // 0x2a0
	sSlizerTrail m_unk0x2a4[0x40]; // 0x2a4
	sSlizerVertex m_unk0x10a4[0x40]; // 0x10a4
	int m_unk0x2ca4;               // 0x2ca4
	cSoundVoice* m_unk0x2ca8;      // 0x2ca8 "SL_FIRE"
	cSoundVoice* m_unk0x2cac;      // 0x2cac "SL_FLY"
	cSoundVoice* m_unk0x2cb0;      // 0x2cb0 "SL_BOUNCE"
	cSoundVoice* m_unk0x2cb4;      // 0x2cb4 "SL_EXPLODE"
};

struct sInitGeneralMobile;
extern sInitGeneralMobile DefaultLWSlizerInit;

#endif // SLIZERDISK_H
