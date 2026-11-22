#ifndef SLIZERDISK_H
#define SLIZERDISK_H

#include "weapon.h"
#include "sounddesc.h"
#include "particlepool.h"
#include "collision.h"
#include "unk679e34.h"

#include "camera.h"
#include "collisiongrid.h"
#include "effectsmanager.h"
#include "eventnames.h"
#include "flare.h"

// g_unk0x55449c (flare.h) is the cEffectsManager; its m_unk0x64 (cExplosionManager) spawns the effects.
// sContact: collisiongrid.h (m_shapeA/m_shapeB->m_owner = the two objects); sVec3C: camera.h.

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

// match-only: the first two fields sit in a base with its own constructor so that the type store and the
// store at +0x08 belong to two constructors (the original orders the vector-constructor pushes among them;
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
// VTABLE: LEGORACERS2 0x533ca4 cMobileBody
class cWeaponSensor : public cGeneralMobile {
public:
	// FUNCTION: LEGORACERS2 0x403910 FOLDED
	int VTable0x20() { return 0; }
	// FUNCTION: LEGORACERS2 0x403910 FOLDED
	int VTable0x24() { return 0; }
	void Render() {}
	cWeaponSensor();
	virtual int VTable0x34(sContact* p_contact); // cMobileBody slot 0x34: forwarder to cDiskSensorBody::PreventCollisionImpulse
	~cWeaponSensor();

	void InitialiseObject();
	void FUN_0048d830();           // reset the result
	int GetSensorInfo(sContact* p_out); // copy the result out, 0 if there is none
	void SetSensorPosition(const Vector* p_pos, const Vector* p_dir, const Vector* p_vel);

	int m_unk0x180;    // 0x180 hit count
	Vector m_unk0x184;  // 0x184 hit normal
	float m_unk0x190;  // 0x190 smallest distance
	Vector m_unk0x194;  // 0x194 sweep direction
};

// Body-side view of a cWeaponSensor: 0x48d6c0 is slot 13 of the cMobileBody vtable 0x533ca4 and is
// entered with this = the cMobileBody part (object + 0x58). Declared separately so that its
// this-pointer matches; the original has it in that vtable.
class cDiskSensorBody : public cMobileBody {
public:
	int PreventCollisionImpulse(sContact* p_contact); // collision callback

	int m_unk0x128;     // 0x128 (object + 0x180) hit count
	Vector m_unk0x12c;   // 0x12c (object + 0x184) hit normal
	float m_unk0x138;   // 0x138 (object + 0x190) smallest distance
	Vector m_unk0x13c;   // 0x13c (object + 0x194) sweep direction
};

class cWeaponSlizer;

// Body-side view of a cWeaponSlizer (this = the cMobileBody part, object + 0x58): 0x48c8f0 and
// 0x48c880 are slots 13 and 15 of the cMobileBody vtable 0x533be4.
class cSlizerDiskBody : public cMobileBody {
public:
	void FUN_0048c880(sContact* p_contact, int p_unused);
	int FUN_0048c8f0(int p_unused);

	inline cWeaponSlizer* FUN_inline_Disk(); // the object this body belongs to (this - 0x58)

	int m_unk0x128;                    // 0x128 (object + 0x180) weapon kind
	int m_unk0x12c;                    // 0x12c (object + 0x184) state
	char m_unk0x130[0x180 - 0x130];
	int m_unk0x180;                    // 0x180 (object + 0x1d8) bounce count
	char m_unk0x184[0x2c58 - 0x184];
	cSoundVoice* m_unk0x2c58;          // 0x2c58 (object + 0x2cb0) "SL_BOUNCE"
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
// VTABLE: LEGORACERS2 0x533be4 cMobileBody
class cWeaponSlizer : public cWeapon {
public:
	// FUNCTION: LEGORACERS2 0x403910 FOLDED
	int VTable0x14() { return 0; }
	cWeaponSlizer(sGeneralMobileDesc* p_desc);
	virtual int VTable0x34(sContact* p_contact); // cMobileBody slot 0x34: forwarder to cSlizerDiskBody::FUN_0048c8f0
	virtual void Body0x3c(int p_a, int p_b);     // cMobileBody slot 0x3c: forwarder to cSlizerDiskBody::FUN_0048c880

	void InitialiseObject();
	int VTable0x18(float p_time);
	void ShutDownObject();
	int VTable0x20();
	int VTable0x24();
	void Render();
	int VTable0x50();
	void VTable0x58(int p_a);
	void VTable0x5c();
	void VTable0x60();

	float GetLaunchRotation();
	void Launch();            // launch the disk
	void UpdateTrail(float p_time); // advance the trail
	void InitTrailParticles();
	void FUN_0048c9f0();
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

inline cWeaponSlizer* cSlizerDiskBody::FUN_inline_Disk()
{
	return (cWeaponSlizer*) ((char*) this - 0x58);
}

#endif // SLIZERDISK_H
