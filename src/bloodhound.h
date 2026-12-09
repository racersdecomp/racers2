#ifndef BLOODHOUND_H
#define BLOODHOUND_H

#include "weapon.h"
#include "effectsmanager.h"
#include "eventnames.h"
#include "flarelist.h"
#include "maths.h"
#include "overlay.h"
#include "random.h"
#include "sounddesc.h"
#include "aisupervisor.h"
#include "carai.h"

// Unit 0x4815b0 - 0x483540: the bloodhound (homing missile) weapon. Evidence: the model string
// "game data\common\weapons\bloodhound\models\bloodhound_weapon.md2", the sounds "bhhit.vag" /
// "bhfirelp.vag", the texture "bh_engburst_01.tga" and the event name at 0x576fe0, "HIT BY
// BLOODHOUND" (eventnames.h), which it sends to the racer it hits. The name cWeaponBloodhound is a guess.

// One vertex of a billboard quad (0x18 bytes). The default constructor is the shared empty
// function 0x409190.
struct sBhVertex {
	// FUNCTION: LEGORACERS2 0x409190 FOLDED
	sBhVertex() {}

	float m_x;          // 0x00
	float m_y;          // 0x04
	float m_z;          // 0x08
	unsigned int m_col; // 0x0c
	sVec2 m_uv;         // 0x10
};

// Author form (A6, crk1 PLAUSIBLE): the first two fields sit in a base with its own constructor, so the type store and
// the store at +0x08 belong to two constructors (the original orders the vector-constructor pushes among them;
// vc6_scheduling.md 7.5). Which of the two fields was the sub-object in the original is a guess.
struct sBhQuadHead {
	sBhQuadHead(int p_type) : m_unk0x00(p_type) {}

	int m_unk0x00;        // 0x00
	int m_unk0x04;        // 0x04 2
};
// One of the eight exhaust quads (0x58 bytes), queued to the renderer as a primitive.
struct sBhQuad : public sBhQuadHead {
	sBhQuad() : sBhQuadHead(0), m_unk0x08(0) {}

	short m_unk0x08;      // 0x08
	short m_unk0x0a;      // 0x0a
	int m_texture;        // 0x0c
	sBhVertex m_v[3];     // 0x10
};

// Views of objects owned by other units, as far as the weapon uses them (forwarding to the real
// classes: cLegoRacer (aisupervisor.h), cAIManager / cCarAIPaths (g47 stubs), sShadowInfo (model.h)).
// The weapon's owner and its targets are cLegoRacer (aisupervisor.h; IsStealthy 0x44b0a0).

// A node of a car AI track (0x24 bytes at 0xa8 + index * 0x24): a position and a direction.
struct sBhTrackNode {
	Vector m_pos; // 0x00
	Vector m_dir; // 0x0c
	char m_unk0x18[0x24 - 0x18];
};
struct sBhTrack {
	char m_unk0x00[0xa8];
	sBhTrackNode m_nodes[1]; // 0xa8
};
struct sBhAIEntity {
	char m_unk0x00[0x68];
	sBhTrack* m_unk0x68; // 0x68
	int m_unk0x6c;       // 0x6c
};
// The AI manager at g_unk0x554474 + 0x68.
class cBhAIManager {
public:
	sBhAIEntity* GetAIObject(cObject* p_key) { return (sBhAIEntity*) ((cAIManager*) this)->GetAIObject(p_key); }
	void FindNextPoint(sBhTrack** p_track, int* p_index, Vector* p_pos, Vector* p_dir, int p_a, int p_b, cObject* p_c)
	{
		((cAISupervisor*) this)->FindNextPoint((cAISection**) p_track, p_index, (float*) p_pos, (float*) p_dir, p_a, p_b, (int) p_c);
	}
};
// g_unk0x55449c->m_unk0x64 (cExplosionManager): spawns an effect.
class cBhEffects {
public:
	void Initiate(Vector* p_pos, float p_scale, int p_type) { ((cExplosionManager*) this)->Initiate(p_pos, p_scale, p_type); }
};
// A packed colour given by one constant.
struct sBhStaticColour {
	sBhStaticColour(unsigned int p_c) : m_c(p_c) {}
	unsigned int m_c;
};

// The bloodhound weapon, 0x4f0 bytes. State (m_unk0x184, the pickup base's state) 4 = fired; its
// sub-state m_unk0x188: 1 = launch, 2 = climb, 3 = fly towards the target, 4 = final approach,
// 5 = explode.
// SIZE 0x4f0
// VTABLE: LEGORACERS2 0x5335e0 cObject
// VTABLE: LEGORACERS2 0x533590 cMobilePhysics
class cWeaponBloodhound : public cWeapon {
public:
	static float m_BestAngleDot; // PS2 cWeaponBloodhound::m_BestAngleDot (0x5737b8)
	static float m_BestAngleRemainder; // PS2 cWeaponBloodhound::m_BestAngleRemainder (0x5737bc)
	static float m_FastAngleDot; // PS2 cWeaponBloodhound::m_FastAngleDot (0x5737c0)
	static float m_FastAngleRemainder; // PS2 cWeaponBloodhound::m_FastAngleRemainder (0x5737c4)
	static const Vector m_FlareOffset; // PS2 cWeaponBloodhound::m_FlareOffset (0x5736f8)
	static sBhStaticColour m_EngineColour; // PS2 cWeaponBloodhound::m_EngineColour (0x5737b4)
	static const float m_LaunchStartVel; // PS2 cWeaponBloodhound::m_LaunchStartVel (0x533570)
	static const float m_MaxEngineFlare; // PS2 cWeaponBloodhound::m_MaxEngineFlare (0x533574)
	static const float m_MaxFlyTime; // PS2 cWeaponBloodhound::m_MaxFlyTime (0x533578)
	static const float m_MaxSpeed; // PS2 cWeaponBloodhound::m_MaxSpeed (0x53357c)
	static const float m_MinSpeed; // PS2 cWeaponBloodhound::m_MinSpeed (0x533580)
	static const float m_AccelVal; // PS2 cWeaponBloodhound::m_AccelVal (0x533584)
	static const float m_StrikeRangeSQ; // PS2 cWeaponBloodhound::m_StrikeRangeSQ (0x533588)
	static const float m_MinFlyTime; // PS2 cWeaponBloodhound::m_MinFlyTime (0x53358c)
	static float m_LaunchVelStep; // PS2 cWeaponBloodhound::m_LaunchVelStep (0x573228)
	static float m_FlareStartTime; // PS2 cWeaponBloodhound::m_FlareStartTime (0x573790)
	// FUNCTION: LEGORACERS2 0x403910 FOLDED
	int VTable0x14() { return 0; }
	cWeaponBloodhound(sGeneralMobileDesc* p_desc);
	virtual void Body0x3c(int p_a, int p_b); // cMobilePhysics slot 0x3c: forwarder to cBloodhoundBody::FUN_00483460

	void InitialiseObject();
	int UpdateObject(float p_time); // VTable0x18
	void ShutDownObject();
	int VTable0x20();
	int VTable0x24();
	void Render();
	// FUNCTION: LEGORACERS2 0x4819d0
	int GetObjectSize() { return sizeof(cWeaponBloodhound); }
	// FUNCTION: LEGORACERS2 0x4819e0
	float GetVersionNumber() { return m_LaunchTime; }

	static const float m_LaunchTime; // PS2 name
	void ActivateWeapon(int p_a);
	void UseWeapon();
	void DeactivateWeapon();
	int GetWeaponTarget(cLegoRacer*& p_target);

	void CheckForTargettingChange(int p_direction);
	int TrackTarget();
	int AttackTarget();
	void FlyTowardsPoint(Vector* p_target, int p_mode);

	float m_unk0x194[8];             // 0x194 cos table
	float m_unk0x1b4[8];             // 0x1b4 the same
	float m_unk0x1d4;                // 0x1d4 time in the state
	float m_unk0x1d8;                // 0x1d8 launch boost
	Vector m_unk0x1dc;                // 0x1dc direction
	int m_unk0x1e8;                  // 0x1e8 flare handle
	float m_unk0x1ec;                // 0x1ec exhaust level
	float m_unk0x1f0;                // 0x1f0 exhaust alpha
	int m_unk0x1f4;                  // 0x1f4 redraw flag
	sBhQuad m_unk0x1f8[8];           // 0x1f8
	int m_unk0x4b8[3];               // 0x4b8 textures
	sBhTrack* m_unk0x4c4;            // 0x4c4
	int m_unk0x4c8;                  // 0x4c8
	cLegoRacer* m_unk0x4cc;          // 0x4cc target racer
	Vector m_unk0x4d0;                // 0x4d0 aim point
	float m_unk0x4dc;                // 0x4dc speed
	int m_unk0x4e0;                  // 0x4e0
	cSoundVoice* m_unk0x4e4;         // 0x4e4 "Launch"
	cSoundVoice* m_unk0x4e8;         // 0x4e8 "FlyLoop"
	cSoundVoice* m_unk0x4ec;         // 0x4ec "Explode"
};

// Body-side view of a cWeaponBloodhound (this = the cMobilePhysics part, object + 0x58): 0x483460 is slot
// 15 of the cMobilePhysics vtable 0x533590 (the vtable of this class is not wired to it).
class cBloodhoundBody : public cMobilePhysics {
public:
	void FUN_00483460(sContact* p_contact, int p_unused);
};

#endif // BLOODHOUND_H
