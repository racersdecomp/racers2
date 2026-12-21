#ifndef BONUSVORTEX_H
#define BONUSVORTEX_H

#include "Engine/Objects/GenStatic.h"
#include "Engine/Core/ClassRegister.h"
#include "Game Code/Weapons/Quad Primitive.h" // sOilQuad: the quad primitive handed to the renderer sink

struct cCollisionInfo;

// cBonusVortex is a whirlwind effect that a golden-brick style object shows in the world: five rings of 16 quads
// (the funnel) and five cones of 6 quads (the whisps), animated by a few phase angles. It is a cGeneralStatic with a
// collision part at +0x58 that tells the other body "HIT A GOLDEN BRICK" while m_active is 1.
//
// m_vortexIndex says which of the world's two bonus vortices this is. IsBonusVortexActive turns it into
// m_bonusGame, the bonus game it leads to: 0 or 1, -1 when neither is unlocked yet, -2 when unavailable (the
// vortex then stays inactive). The value also picks the colour scheme.
//
// The description is the general static head plus the vortex index.
struct sInitBonusVortex : public sInitGeneralStatic {
	sInitBonusVortex(const sInitGeneralStatic& p_head) : sInitGeneralStatic(p_head) {}

	int m_VortexIndex; // 0xdc UNSURE-NAME
};

// SIZE 0x3170
// VTABLE: LEGORACERS2 0x530c00 cObject
// VTABLE: LEGORACERS2 0x530bb0 cAtomPhysics
class cBonusVortex : public cGeneralStatic {
	// Private, by their .bss keys. Memory order blue, green, red, alpha, as in the PS2 build.
	static cBGRA VortexColourUndetermined;
	static cBGRA VortexColourEasy;
	static cBGRA VortexColourHard;
	static cBGRA VortexCircleColourUndetermined;
	static cBGRA VortexCircleColourEasy;
	static cBGRA VortexCircleColourHard;
	static float m_WhorlCircleAngle; // spin of the whorl circle
	static const float m_WhorlMaxSize; // the starting scale

public:
	cBonusVortex(sInitBonusVortex* p_desc); // called from the factory

	void InitialiseObject();            // slot 4: load the textures, build the quads
	int UpdateObject(float p_time);   // slot 6: animate
	void ShutDownObject();            // slot 7: release the textures
	void Render();            // slot 12: compute the geometry and draw it
	// FUNCTION: LEGORACERS2 0x439670
	virtual int GetObjectSize() { return sizeof(*this); }

	// cAtomPhysics slot 13: collision response. While active it notifies the other body.
	int PreventCollisionImpulse(cCollisionInfo* p_contact);
	void SwitchVisOnOff(int p_on); // 0x439b50 (one copy per class, folded); 0 sets the render/active sleep bits, non-zero clears them

	int m_VortexIndex;       // 0xb4 which of the world's bonus vortices. UNSURE-NAME
	int m_BonusGame;         // 0xb8 result of IsBonusVortexActive (-2 .. 1). UNSURE-NAME
	int m_Active;            // 0xbc
	Vector m_Pos;             // 0xc0 where the vortex stands (3.5 below the placement)
	float m_Scale;           // 0xcc 1.0
	float m_Phase;           // 0xd0 0 - 1, advances 60 per second
	int m_Frame;             // 0xd4 texture frame 0 - 15
	float m_AngleA;          // 0xd8 spin of the centre line
	float m_AngleB;          // 0xdc spin of the rings
	float m_AngleC;          // 0xe0
	float m_Whisp[5];        // 0xe4 phase of each cone (random start)
	sOilQuad m_Funnel[80];   // 0xf8 5 rings of 16
	int m_FunnelTex[16];     // 0x23f8 "test01" .. "test16"
	sOilQuad m_Cone[30];     // 0x2438 5 cones of 6
	int m_ConeTex[6];        // 0x3158 "whisp01" .. "whisp06"
};

// VTABLE: LEGORACERS2 0x530ba0
class cRegisterBonusVortex : public cObjectFactory {
public:
	cRegisterBonusVortex(const char* p_name) : cObjectFactory(p_name) {}

	// FUNCTION: LEGORACERS2 0x439580
	cObject* MakeGameObj(int p_unused, void* p_desc) { return new cBonusVortex((sInitBonusVortex*) p_desc); }
};

extern cObjectFactory* pRegisterBonusVortex;

#endif // BONUSVORTEX_H
