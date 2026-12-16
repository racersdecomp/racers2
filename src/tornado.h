#ifndef TORNADO_H
#define TORNADO_H

#include "weapon.h"
#include "maths.h"

class cSoundVoice;

// Unit 0x486aa0 - 0x4888a0: the tornado weapon. Evidence: the textures
// "game data\common\effects\common\textures\tornado\test01.tga" / "whisp01.tga" and the sounds
// "ncharge.vag" (Grow), "cavewind.vag" (Loop), "ndissap.vag" (Fade), "ndrop.vag" (Drop). It derives
// cWeapon (= cLegoWeapon, 0x4813c0) like the bloodhound. The name cWeaponNemesis is a guess. The pickup
// manager creates two of them (0x490290) from the description at 0x572fc0.

// One vertex of a quad (0x18 bytes). The default constructor is the shared empty function 0x409190.
struct sTornadoVertex {
	// FUNCTION: LEGORACERS2 0x409190 FOLDED
	sTornadoVertex() {}

	Vector m_pos;       // 0x00
	unsigned int m_col; // 0x0c
	float m_u;          // 0x10
	float m_v;          // 0x14
};

// Author form (A6, crk1 PLAUSIBLE): the first two fields sit in a base with its own constructor, so the type store and
// the store at +0x08 belong to two constructors (the original orders the vector-constructor pushes among them;
// vc6_scheduling.md 7.5). Which of the two fields was the sub-object in the original is a guess.
struct sTornadoQuadHead {
	sTornadoQuadHead(int p_type) : m_unk0x00(p_type) {}

	int m_unk0x00;           // 0x00
	int m_unk0x04;           // 0x04 2
};
// One quad of the funnel / the whisps (0x70 bytes), queued to the renderer as a primitive.
// SIZE 0x70
struct sTornadoQuad : public sTornadoQuadHead {
	// Unit texture coordinates (op63: was tornado.cpp's file-local copy). UNSURE-NAME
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
	sTornadoQuad() : sTornadoQuadHead(2), m_unk0x08(0) {}

	short m_unk0x08;         // 0x08
	short m_unk0x0a;         // 0x0a
	int m_texture;           // 0x0c
	sTornadoVertex m_v[4];   // 0x10
};

// UNSURE-NAME: the tornado's sub-state m_unk0x188 (the pickup base declares it int).
enum eTornadoPhase { tTornadoLaunch = 1, tTornadoGrow = 2, tTornadoLoop = 3, tTornadoDrop = 4, tTornadoFade = 5 };

// The tornado weapon, 0x45a8 bytes. State (m_unk0x184, the pickup base's state) 5 = fired; its
// sub-state m_unk0x188: 1 = launch, 2 = grow, 3 = loop, 4 = drop?, 5 = fade.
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
	cWeaponNemesis(sGeneralMobileDesc* p_desc);

	void InitialiseObject();
	int UpdateObject(float p_time); // VTable0x18
	void ShutDownObject();
	int PreparePhysics();
	void Render();
	// FUNCTION: LEGORACERS2 0x486c30
	int GetObjectSize() { return sizeof(cWeaponNemesis); }
	// FUNCTION: LEGORACERS2 0x486c40
	float GetVersionNumber() const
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

	float m_unk0x194;                // 0x194 time in the sub-state
	Vector m_unk0x198;                // 0x198 position
	float m_unk0x1a4;                // 0x1a4 size
	float m_unk0x1a8;                // 0x1a8 growth rate
	float m_unk0x1ac;                // 0x1ac frame accumulator
	int m_unk0x1b0;                  // 0x1b0 frame
	float m_unk0x1b4;                // 0x1b4 angle
	float m_unk0x1b8;                // 0x1b8 angle
	float m_unk0x1bc;                // 0x1bc angle
	float m_unk0x1c0[7];             // 0x1c0 whisp angles
	sTornadoQuad m_unk0x1dc[112];    // 0x1dc funnel quads (7 rings of 16)
	int m_unk0x32dc[16];             // 0x32dc funnel textures
	sTornadoQuad m_unk0x331c[42];    // 0x331c whisp quads (7 of 6)
	int m_unk0x457c[6];              // 0x457c whisp textures
	unsigned int m_unk0x4594;        // 0x4594 flags (bit 0: attached to the kart)
	cSoundVoice* m_unk0x4598;        // 0x4598 "Grow"
	cSoundVoice* m_unk0x459c;        // 0x459c "Loop"
	cSoundVoice* m_unk0x45a0;        // 0x45a0 "Fade"
	cSoundVoice* m_unk0x45a4;        // 0x45a4 "Drop"
public: // PS2-DECL block: PS2 method names; return types unknown (void placeholder), all UNSURE-SIG
	void GetTotalWeaponEffectTime(); // PS2-DECL: cWeaponNemesis::GetTotalWeaponEffectTime()
};

#endif // TORNADO_H
