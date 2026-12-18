#ifndef TORNADO_H
#define TORNADO_H

#include "weapon.h"
#include "maths.h"
#include "bgra.h"

class cSoundVoice;

// Unit 0x486aa0 - 0x4888a0: the tornado weapon. Evidence: the textures
// "game data\common\effects\common\textures\tornado\test01.tga" / "whisp01.tga" and the sounds
// "ncharge.vag" (Grow), "cavewind.vag" (Loop), "ndissap.vag" (Fade), "ndrop.vag" (Drop). It derives
// cWeapon (= cLegoWeapon, 0x4813c0) like the bloodhound. cWeaponNemesis is the PS2 class name. The pickup
// manager creates two of them (0x490290) from the description at 0x572fc0.

// One vertex of a quad (0x18 bytes). The default constructor is the shared empty function 0x409190.
struct sTornadoVertex {
	// FUNCTION: LEGORACERS2 0x409190 FOLDED
	sTornadoVertex() {}

	Vector m_pos;       // 0x00
	cBGRA m_col;        // 0x0c
	float m_u;          // 0x10
	float m_v;          // 0x14
};

// The first two fields of a quad, in a base with its own constructor (two constructors write the quad, which fixes the
// order of the vector-constructor pushes). Which two fields formed the original sub-object is a guess.
struct sTornadoQuadHead {
	sTornadoQuadHead(int p_type) : m_type(p_type) {}

	int m_type;           // 0x00 sPrimitive type (UNSURE-NAME)
	int m_blend;          // 0x04 transparency mode, 2 (UNSURE-NAME)
};
// One quad of the funnel / the whisps (0x70 bytes), queued to the renderer as a primitive.
// SIZE 0x70
struct sTornadoQuad : public sTornadoQuadHead {
	// Unit texture coordinates. UNSURE-NAME
	void SetUnitUVs()
	{
		m_v[0].m_u = 0.0f;
		m_v[1].m_u = 1.0f;
		m_v[2].m_u = 0.0f;
		m_v[3].m_u = 1.0f;
		m_v[0].m_v = 0.0f;
		m_v[1].m_v = 0.0f;
		m_v[2].m_v = 1.0f;
		m_v[3].m_v = 1.0f;
	}
	// All four vertex colours from one colour taken by value (PS2 copies it into a parameter temporary, then reads it
	// back byte by byte for each vertex). UNSURE-NAME
	void SetColour(cBGRA p_col)
	{
		m_v[0].m_col = p_col;
		m_v[1].m_col = p_col;
		m_v[2].m_col = p_col;
		m_v[3].m_col = p_col;
	}
	sTornadoQuad() : sTornadoQuadHead(2), m_flags(0) {}

	short m_flags;        // 0x08 sPrimitive flags, 0 (UNSURE-NAME)
	short m_unk0x0a;         // 0x0a
	int m_texture;           // 0x0c
	sTornadoVertex m_v[4];   // 0x10
};

// UNSURE-NAME: the tornado's sub-state m_subState (the pickup base declares it int).
enum eTornadoPhase { tTornadoLaunch = 1, tTornadoGrow = 2, tTornadoLoop = 3, tTornadoDrop = 4, tTornadoFade = 5 };

// The tornado weapon, 0x45a8 bytes. State (m_state) tWeaponStateInUse once fired; its
// sub-state m_subState: 1 = launch, 2 = grow, 3 = loop (attached to the kart), 4 = dropped, 5 = fade.
// SIZE 0x45a8
// VTABLE: LEGORACERS2 0x533898 cObject
// VTABLE: LEGORACERS2 0x533848 cMobilePhysics
class cWeaponNemesis : public cWeapon {
public:
	static const float m_EffectRadius; // PS2 cWeaponNemesis::m_EffectRadius (0x533830)
	static const float m_WhorlMaxSizeAttached; // PS2 cWeaponNemesis::m_WhorlMaxSizeAttached (0x533840)
	static const float m_WhorlMaxSize; // PS2 cWeaponNemesis::m_WhorlMaxSize (0x533844)
	static float m_WhorlCircleAngle; // PS2 cWeaponNemesis::m_WhorlCircleAngle (0x575260)
	static float m_OneOverEffectRadius; // PS2 cWeaponNemesis::m_OneOverEffectRadius (0x5753f8)
	// FUNCTION: LEGORACERS2 0x403910 FOLDED
	int ReInitialisable() { return 0; } // VTable0x14
	cWeaponNemesis(sInitLegoWeapon* p_desc);

	void InitialiseObject();
	int UpdateObject(float p_time); // VTable0x18
	void ShutDownObject();
	int PreparePhysics();
	void Render();
	// FUNCTION: LEGORACERS2 0x486c30
	int GetObjectSize() { return sizeof(cWeaponNemesis); }
	// FUNCTION: LEGORACERS2 0x486c40
	float GetTotalWeaponEffectTime()
	{
		float total = m_FadeTime;
		total += m_ReleaseTime;
		total += m_GrowTime;
		return total;
	}
	void ActivateWeapon(cLegoRacer* p_a); // slot 22: 0x48e020 (folded shared body: cWeapon::ActivateWeapon)
	void UseWeapon();
	void DeactivateWeapon();

	// The phase lengths (PS2 class statics, .rodata, in this order; the car AI reads m_ReleaseTime).
	static const float m_GrowTime;    // 0x533834
	static const float m_ReleaseTime; // 0x533838
	static const float m_FadeTime;    // 0x53383c

	float m_phaseTime;               // 0x194 seconds in the sub-state (UNSURE-NAME)
	Vector m_centre;                 // 0x198 foot of the funnel: pulls racers and objects (UNSURE-NAME)
	float m_whorlSize;               // 0x1a4 funnel size (UNSURE-NAME)
	float m_whorlSizeRate;           // 0x1a8 size change per second (UNSURE-NAME)
	float m_frameTime;               // 0x1ac fraction of the next texture frame (UNSURE-NAME)
	int m_frame;                     // 0x1b0 funnel texture frame, 0 - 15 (UNSURE-NAME)
	float m_swayAngle;               // 0x1b4 sway of the ring centres (UNSURE-NAME)
	float m_ringAngle;               // 0x1b8 spin of the funnel rings (UNSURE-NAME)
	float m_bobAngle;                // 0x1bc vertical wobble of ring and whisp points (UNSURE-NAME)
	float m_whispAngles[7];          // 0x1c0 start angle of each level's whisps (UNSURE-NAME)
	sTornadoQuad m_whorlQuads[112];  // 0x1dc funnel: 7 rings of 16 (UNSURE-NAME)
	int m_whorlTextures[16];         // 0x32dc (UNSURE-NAME)
	sTornadoQuad m_whispQuads[42];   // 0x331c 7 levels of 6 (UNSURE-NAME)
	int m_whispTextures[6];          // 0x457c (UNSURE-NAME)
	unsigned int m_attachFlags;      // 0x4594 bit 0: the funnel follows the kart (UNSURE-NAME)
	cSoundVoice* m_growSound;        // 0x4598 "Grow" (UNSURE-NAME)
	cSoundVoice* m_loopSound;        // 0x459c "Loop" (UNSURE-NAME)
	cSoundVoice* m_fadeSound;        // 0x45a0 "Fade" (UNSURE-NAME)
	cSoundVoice* m_dropSound;        // 0x45a4 "Drop" (UNSURE-NAME)
};

#endif // TORNADO_H
