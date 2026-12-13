#ifndef ICECRYSTAL_H
#define ICECRYSTAL_H

#include "weapon.h"

// Unit 0x485a10 - 0x486a90: the ice crystal weapon (texture "game data\arctic\textures\icecrystal.tga",
// kind 9 at +0x180). It is built like the slizer disk: created by hand (not through a factory),
// a cWeapon subclass of 0x9f8 bytes with a ring of 16 shards, each of them a small particle
// record. Everything about the class is provisional.

// Two vectors (0x18 bytes); arrays of them are built by the vector constructor iterator, the
// default constructor being the empty out-of-line 0x409190.
struct sIceVecPair {
	// FUNCTION: LEGORACERS2 0x409190 FOLDED
	sIceVecPair() {}
	Vector m_unk0x00;
	Vector m_unk0x0c;
};

// First 0x10 bytes of a shard; the constructor at 0x485d00 takes the first field.
// SIZE 0x10
struct sIceShardHead {
	sIceShardHead(int p_a); // 0x485d00

	int m_unk0x00;   // 0x00
	int m_unk0x04;   // 0x04
	short m_unk0x08; // 0x08
	short m_unk0x0a; // 0x0a
	int m_unk0x0c;   // 0x0c
};

// A vertex of a shard's triangle (0x18 bytes): position, colour, texture coordinates. Overlays
// sIceShard::m_unk0x10 (whose constructor-iterator type is sIceVecPair).
struct sIceVertex {
	Vector m_pos;
	unsigned int m_color;
	float m_u;
	float m_v;
};

// One of the 16 shards (0x84 bytes).
// SIZE 0x84
struct sIceShard {
	sIceShard() : m_unk0x00(0) {}

	sIceShardHead m_unk0x00;  // 0x00
	sIceVecPair m_unk0x10[3]; // 0x10
	Vector m_unk0x58;          // 0x58 centre
	char m_unk0x64[0x0c];     // 0x64
	Vector m_unk0x70;          // 0x70 velocity
	float m_unk0x7c;          // 0x7c sin of the spin step
	float m_unk0x80;          // 0x80 cos of the spin step

	sIceVertex* FUN_inline_Vertices() { return (sIceVertex*) m_unk0x10; }
};

// One side of a collision contact: the object is at +4.
struct sIceContactSide {
	int m_unk0x00;
	cObject* m_unk0x04;
};

// Contact record passed to the body's collision callback (provisional).
struct sIceContact {
	char m_unk0x00[0x28];
	sIceContactSide* m_unk0x28;
	sIceContactSide* m_unk0x2c;
};

// Per shard, four vectors computed by 0x485d40: the shard's centre offset (0, 5, 0), the two
// outer vertices on a ring of radius 2.4 and a third vertex on the half-radius ring.
struct sIceShardDirs {
	sIceShardDirs() {}

	Vector m_centre; // 0x00 (four named members: an array of Vector would be built with the vector ctor iterator, 0x485ac0 has none)
	Vector m_outer1; // 0x0c
	Vector m_outer2; // 0x18
	Vector m_inner;  // 0x24
};


// SIZE 0x9f8
// VTABLE: LEGORACERS2 0x5337b4 cObject
// VTABLE: LEGORACERS2 0x533764 cMobilePhysics
class cWeaponIcespikes : public cWeapon {
public:
	static int m_PositionsSet; // PS2 cWeaponIcespikes::m_PositionsSet (0x5740a0)
	static sIceShardDirs m_ShardPositions[16]; // PS2 cWeaponIcespikes::m_ShardPositions (0x5741c0)
	static const float m_RiseTime; // PS2 cWeaponIcespikes::m_RiseTime (0x53373c)
	static const float m_HoldTime; // PS2 cWeaponIcespikes::m_HoldTime (0x533740)
	static const float m_MeltTime; // PS2 cWeaponIcespikes::m_MeltTime (0x533744)
	static const float m_ShatterTime; // PS2 cWeaponIcespikes::m_ShatterTime (0x533748)
	static const float m_MaxHeight; // PS2 cWeaponIcespikes::m_MaxHeight (0x53374c)
	static const float m_FudgeVertical; // PS2 cWeaponIcespikes::m_FudgeVertical (0x533750)
	static const float m_ShardSizeRandom; // PS2 cWeaponIcespikes::m_ShardSizeRandom (0x533754)
	static const float m_ShardVelMax; // PS2 cWeaponIcespikes::m_ShardVelMax (0x533758)
	static const float m_ShardMaxRot; // PS2 cWeaponIcespikes::m_ShardMaxRot (0x53375c)
	static const float m_ShardBaseRadius; // PS2 cWeaponIcespikes::m_ShardBaseRadius (0x533760)
	virtual int PreparePhysics(); // out of line (PS2)
	// FUNCTION: LEGORACERS2 0x403910 FOLDED
	int ReInitialisable() { return 0; } // VTable0x14
	cWeaponIcespikes(sGeneralMobileDesc* p_desc); // 0x485c90
	virtual int PreventCollisionImpulse(sContact* p_contact); // cMobilePhysics slot 0x34: forwarder to cIceCrystalBody::PreventCollisionImpulse

	void InitialiseObject();           // slot 4: 0x485d40
	int UpdateObject(float p_time);  // VTable0x18: slot 6: 0x486080
	void ShutDownObject();           // slot 7: 0x485f90
	int UpdatePhysics();              // slot 8: 0x486a70
	void Render();             // slot 12: 0x4864c0
	// FUNCTION: LEGORACERS2 0x485d20
	virtual int GetObjectSize() { return sizeof(*this); }
	// FUNCTION: LEGORACERS2 0x485d30 FOLDED
	virtual float GetVersionNumber() const { return 1.0f; }
	virtual void ActivateWeapon(cLegoRacer* p_a); // 0x488b00 (not in this unit)
	virtual void UseWeapon();     // 0x485fb0
	virtual void DeactivateWeapon();     // 0x486030

	int DropASpike();
	void ShatterSpike();

	int m_unk0x194;            // 0x194 texture handle
	sIceShard m_unk0x198[16];  // 0x198
	float m_unk0x9d8;          // 0x9d8
	Vector m_unk0x9dc;          // 0x9dc
	Vector m_unk0x9e8;          // 0x9e8
	int m_unk0x9f4;            // 0x9f4
};

// Body-side view of a cWeaponIcespikes (this = the cMobilePhysics part, object + 0x58): 0x486a20 is slot 13
// of the cMobilePhysics vtable 0x533764. Declared separately so that its this-pointer matches.
class cIceCrystalBody : public cMobilePhysics {
public:
	int PreventCollisionImpulse(sIceContact* p_contact);

	inline cWeaponIcespikes* FUN_inline_Crystal() { return (cWeaponIcespikes*) ((char*) this - 0x58); }
};

// 0x576f98 is g_hitAnIceSpike (eventnames.h).

struct sWeaponDescInit;
extern sWeaponDescInit DefaultLWIcespikesInit;

#endif // ICECRYSTAL_H
