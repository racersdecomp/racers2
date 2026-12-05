#ifndef TORNADO_H
#define TORNADO_H

#include "weapon.h"
#include "effectsmanager.h"
#include "maths.h"
#include "random.h"
#include "sounddesc.h"
#include "smokeparticles.h"

// Unit 0x486aa0 - 0x4888a0: the tornado weapon. Evidence: the textures
// "game data\common\effects\common\textures\tornado\test01.tga" / "whisp01.tga" and the sounds
// "ncharge.vag" (Grow), "cavewind.vag" (Loop), "ndissap.vag" (Fade), "ndrop.vag" (Drop). It derives
// cWeapon (= cLegoWeapon, 0x4813c0) like the bloodhound. The name cWeaponNemesis is a guess. The pickup
// manager creates two of them (0x490290) from the description at 0x572fc0.

// One vertex of a quad (0x18 bytes). The default constructor is the shared empty function 0x409190.
struct sTornadoVertex {
	// FUNCTION: LEGORACERS2 0x409190 FOLDED
	sTornadoVertex() {}

	float m_x;          // 0x00
	float m_y;          // 0x04
	float m_z;          // 0x08
	unsigned int m_col; // 0x0c
	float m_u;          // 0x10
	float m_v;          // 0x14
};

// match-only: the first two fields sit in a base with its own constructor so that the type store and the
// store at +0x08 belong to two constructors (the original orders the vector-constructor pushes among them;
// vc6_scheduling.md 7.5). Which of the two fields was the sub-object in the original is a guess.
struct sTornadoQuadHead {
	sTornadoQuadHead(int p_type) : m_unk0x00(p_type) {}

	int m_unk0x00;           // 0x00
	int m_unk0x04;           // 0x04 2
};
// One quad of the funnel / the whisps (0x70 bytes), queued to the renderer as a primitive.
// SIZE 0x70
struct sTornadoQuad : public sTornadoQuadHead {
	sTornadoQuad() : sTornadoQuadHead(2), m_unk0x08(0) {}

	short m_unk0x08;         // 0x08
	short m_unk0x0a;         // 0x0a
	int m_texture;           // 0x0c
	sTornadoVertex m_v[4];   // 0x10
};

// The kart that fired the tornado / the karts it pulls in, as far as the weapon uses them
// (provisional view; slot 0x80 applies a force).
class cTorKart : public cObject {
public:
	virtual int VTable0x50();
	virtual Vector* VTable0x54();
	virtual Quaternion* VTable0x58();
	virtual void VTable0x5c();
	virtual void VTable0x60();
	virtual void VTable0x64();
	virtual void VTable0x68();
	virtual void VTable0x6c();
	virtual void VTable0x70();
	virtual void VTable0x74();
	virtual void VTable0x78();
	virtual void VTable0x7c();
	virtual void VTable0x80(int p_kind, int p_a, float* p_force);
};

// g_unk0x55449c->m_unk0x58 (cEffectCarSmoke, smokeparticles.h): spawns a particle.
class cTorParticles {
public:
	void FUN_004706d0(Vector* p_pos, float p_size, unsigned int p_colour) { ((cEffectCarSmoke*) this)->FUN_004706d0(p_pos, p_size, p_colour); }
};

// The tornado weapon, 0x45a8 bytes. State (m_unk0x184, the pickup base's state) 5 = fired; its
// sub-state m_unk0x188: 1 = launch, 2 = grow, 3 = loop, 4 = drop?, 5 = fade.
// SIZE 0x45a8
// VTABLE: LEGORACERS2 0x533898 cObject
// VTABLE: LEGORACERS2 0x533848 cMobilePhysics
class cWeaponNemesis : public cWeapon {
public:
	// FUNCTION: LEGORACERS2 0x403910 FOLDED
	int VTable0x14() { return 0; }
	cWeaponNemesis(sGeneralMobileDesc* p_desc);

	void InitialiseObject();
	int UpdateObject(float p_time); // VTable0x18
	void ShutDownObject();
	int VTable0x24();
	void Render();
	// FUNCTION: LEGORACERS2 0x486c30
	int GetObjectSize() { return sizeof(cWeaponNemesis); }
	// FUNCTION: LEGORACERS2 0x486c40
	float GetVersionNumber()
	{
		float total = m_FadeTime;
		total += m_ReleaseTime;
		total += m_GrowTime;
		return total;
	}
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
};

#endif // TORNADO_H
