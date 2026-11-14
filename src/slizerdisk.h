#ifndef SLIZERDISK_H
#define SLIZERDISK_H

#include "weapon.h"
#include "sounddesc.h"
#include "particlepool.h"
#include "collision.h"
#include "unk679e34.h"

extern sName24 g_unk0x577048;

// Colour as four bytes (r, g, b, a), passed by value.
struct sColour4 {
	unsigned char m_r, m_g, m_b, m_a;
};

// The effect spawner at +0x64 of the object at 0x55449c. Provisional.
class cEffectSpawner {
public:
	void FUN_00473f80(sVec3* p_pos, float p_scale);
	void FUN_00473fb0(sVec3* p_pos, float p_a, float p_b, int p_c, sColour4 p_colour, float p_d);
};
struct sUnk0x55449c {
	char m_unk0x00[0x64];
	cEffectSpawner* m_unk0x64;
};
extern sUnk0x55449c* g_unk0x55449c;

// One side of a collision contact: the object is at +4.
struct sContactSide {
	int m_unk0x00;
	cObject* m_unk0x04;
};

// Contact record passed to the collision callbacks (provisional).
struct sContact {
	int m_unk0x00;
	float m_unk0x04;
	int m_unk0x08;
	sVec3 m_unk0x0c; // 0x0c contact normal
	char m_unk0x18[0x24 - 0x18];
	float m_unk0x24; // 0x24 distance
	sContactSide* m_unk0x28;
	sContactSide* m_unk0x2c;
};

// sVec3 with a constructor (as in camera.h).
struct sVec3C : public sVec3 {
	sVec3C(float p_x, float p_y, float p_z)
	{
		m_x = p_x;
		m_y = p_y;
		m_z = p_z;
	}
};

// Two vectors (0x18 bytes); arrays of them are built by the vector constructor iterator, the
// default constructor being the empty out-of-line 0x409190.
struct sSlizerVecPair {
	sSlizerVecPair();
	sVec3 m_unk0x00;
	sVec3 m_unk0x0c;
};

// One of the 0x40 vertex records of the disk's trail ribbon (0x70 bytes).
struct sSlizerVertex {
	sSlizerVertex() : m_unk0x00(2) { m_unk0x08 = 0; }
	int m_unk0x00;                // 0x00 2
	int m_unk0x04;                // 0x04 2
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
class cDiskSensor : public cGeneralMobile {
public:
	cDiskSensor();
	~cDiskSensor();

	void FUN_004a2f10();
	void FUN_0048d830();           // reset the result
	int FUN_0048d880(sContact* p_out); // copy the result out, 0 if there is none
	void FUN_0048d8d0(const sVec3* p_pos, const sVec3* p_dir, const sVec3* p_vel);

	int m_unk0x180;    // 0x180 hit count
	sVec3 m_unk0x184;  // 0x184 hit normal
	float m_unk0x190;  // 0x190 smallest distance
	sVec3 m_unk0x194;  // 0x194 sweep direction
};

// Body-side view of a cDiskSensor: 0x48d6c0 is slot 13 of the cMobileBody vtable 0x533ca4 and is
// entered with this = the cMobileBody part (object + 0x58). Declared separately so that its
// this-pointer matches; the original has it in that vtable.
class cDiskSensorBody : public cMobileBody {
public:
	cDiskSensorBody(cObject* p_owner, sPlacementDesc* p_desc) : cMobileBody(p_owner, p_desc) {}
	int FUN_0048d6c0(sContact* p_contact); // collision callback

	int m_unk0x128;     // 0x128 (object + 0x180) hit count
	sVec3 m_unk0x12c;   // 0x12c (object + 0x184) hit normal
	float m_unk0x138;   // 0x138 (object + 0x190) smallest distance
	sVec3 m_unk0x13c;   // 0x13c (object + 0x194) sweep direction
};

class cSlizerDisk;

// Body-side view of a cSlizerDisk (this = the cMobileBody part, object + 0x58): 0x48c8f0 and
// 0x48c880 are slots 13 and 15 of the cMobileBody vtable 0x533be4.
class cSlizerDiskBody : public cMobileBody {
public:
	cSlizerDiskBody(cObject* p_owner, sPlacementDesc* p_desc) : cMobileBody(p_owner, p_desc) {}
	void FUN_0048c880(sContact* p_contact, int p_unused);
	int FUN_0048c8f0(int p_unused);

	inline cSlizerDisk* FUN_inline_Disk(); // the object this body belongs to (this - 0x58)

	int m_unk0x128;                    // 0x128 (object + 0x180) weapon kind
	int m_unk0x12c;                    // 0x12c (object + 0x184) state
	char m_unk0x130[0x180 - 0x130];
	int m_unk0x180;                    // 0x180 (object + 0x1d8) bounce count
	char m_unk0x184[0x2c58 - 0x184];
	cSoundVoice* m_unk0x2c58;          // 0x2c58 (object + 0x2cb0) "SL_BOUNCE"
};

// One of the 0x40 recorded positions of the disk's trail (0x38 bytes).
struct sSlizerTrail {
	char m_unk0x00[0x34];
	float m_unk0x34; // 0x34 age, 0 when unused
};

// The slizer disk weapon ("Weapon slizer"), 0x2cb8 bytes. Created by hand, not through an object
// factory.
// SIZE 0x2cb8
// VTABLE: LEGORACERS2 0x533c34 cObject
// VTABLE: LEGORACERS2 0x533be4 cMobileBody
class cSlizerDisk : public cWeapon {
public:
	cSlizerDisk(sGeneralMobileDesc* p_desc);

	void FUN_004a2f10();
	int VTable0x18(float p_time);
	void FUN_004a2fe0();
	int VTable0x20();
	int VTable0x24();
	void VTable0x30();
	int VTable0x50();
	void VTable0x58(int p_a);
	void VTable0x5c();
	void VTable0x60();

	float FUN_0048bee0();
	void FUN_0048c910();
	void FUN_0048c9f0();
	void FUN_0048ca20();
	void FUN_0048d310();
	void FUN_0048d3e0();

	char m_unk0x188[0x190 - 0x188]; // 0x188
	cWeaponOwner* m_unk0x190;       // 0x190
	int m_unk0x194;                 // 0x194
	int m_unk0x198;                 // 0x198
	int m_unk0x19c;                 // 0x19c
	int m_unk0x1a0;                 // 0x1a0
	char m_unk0x1a4[0x1b0 - 0x1a4]; // 0x1a4
	sVec3 m_unk0x1b0;              // 0x1b0
	float m_unk0x1bc;              // 0x1bc
	sVec3 m_unk0x1c0;              // 0x1c0 target velocity
	sVec3 m_unk0x1cc;              // 0x1cc
	int m_unk0x1d8;                // 0x1d8 bounce count
	cDiskSensor* m_unk0x1dc;       // 0x1dc
	sUnk0x67a318Node* m_unk0x1e0[0x30]; // 0x1e0 particles from the pool at 0x67a318
	int m_unk0x2a0;                // 0x2a0
	sSlizerTrail m_unk0x2a4[0x40]; // 0x2a4
	sSlizerVertex m_unk0x10a4[0x40]; // 0x10a4
	int m_unk0x2ca4;               // 0x2ca4
	cSoundVoice* m_unk0x2ca8;      // 0x2ca8 "SL_FIRE"
	cSoundVoice* m_unk0x2cac;      // 0x2cac "SL_FLY"
	cSoundVoice* m_unk0x2cb0;      // 0x2cb0 "SL_BOUNCE"
	cSoundVoice* m_unk0x2cb4;      // 0x2cb4 "SL_EXPLODE"
};

inline cSlizerDisk* cSlizerDiskBody::FUN_inline_Disk()
{
	return (cSlizerDisk*) ((char*) this - 0x58);
}

#endif // SLIZERDISK_H
