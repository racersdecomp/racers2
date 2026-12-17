#ifndef BONUSVORTEX_H
#define BONUSVORTEX_H

#include "generalstatic.h"
#include "objectfactory.h"
#include "quadprim.h" // sOilQuad: the quad primitive handed to the renderer sink

struct cCollisionInfo;

// A vertex colour, stored b, g, r, a (the byte order of sOilColour). It is a colour like the
// vertex colours it is written into, so it derives from the same 4-byte type.
struct sVortexColour : public sOilColour {
	sVortexColour(int p_r, int p_g, int p_b, int p_a)
	{
		m_b = p_b;
		m_g = p_g;
		m_r = p_r;
		m_a = p_a;
	}
};

// Unit 0x439380 - 0x43a0d0: cBonusVortex, a whirlwind effect (textures "tornado\test01.tga" /
// "tornado\whisp01.tga") that a golden-brick style object shows in the world: five rings of 16
// quads (the funnel) and five cones of 6 quads (the whisps), animated by a few phase angles. It
// is a cGeneralStatic with a collision part at +0x58 whose only job is to tell the other body
// "HIT A GOLDEN BRICK" while m_active is 1 (VTable0x34 of the cAtomPhysics vtable).
//
// m_unk0xb4 is the save game record number (description +0xdc); IsBonusVortexActive of the save game
// maps it to m_unk0xb8: 0 / 1 pick one of two colour schemes, -1 the third, -2 = not available
// (the vortex stays inactive, m_active 0).
//
// Description of a bonus vortex: the general static head plus the save game record at 0xdc
// (PS2: cBonusVortex::cBonusVortex(sInitBonusVortex*)).
struct sInitBonusVortex : public sInitGeneralStatic {
	sInitBonusVortex(const sInitGeneralStatic& p_head) : sInitGeneralStatic(p_head) {}

	int m_saveRecord; // 0xdc
};

// SIZE 0x3170
// VTABLE: LEGORACERS2 0x530c00 cObject
// VTABLE: LEGORACERS2 0x530bb0 cAtomPhysics
class cBonusVortex : public cGeneralStatic {
public:
	static float m_WhorlCircleAngle; // PS2 cBonusVortex::m_WhorlCircleAngle (0x56c340)
	static const float m_WhorlMaxSize; // PS2 cBonusVortex::m_WhorlMaxSize: dead data in Bonus Vortex.cpp (LR2.MAP); PC value / pairing unattested (0x530b98 LOW), declared only (hsolve4)
	static sVortexColour VortexColourUndetermined; // PS2 cBonusVortex::VortexColourUndetermined (0x56c33c)
	static sVortexColour VortexColourEasy; // PS2 cBonusVortex::VortexColourEasy (0x56c310)
	static sVortexColour VortexColourHard; // PS2 cBonusVortex::VortexColourHard (0x56cb70)
	static sVortexColour VortexCircleColourUndetermined; // PS2 cBonusVortex::VortexCircleColourUndetermined (0x56c344)
	static sVortexColour VortexCircleColourEasy; // PS2 cBonusVortex::VortexCircleColourEasy (0x56cb20)
	static sVortexColour VortexCircleColourHard; // PS2 cBonusVortex::VortexCircleColourHard (0x56c334)
	cBonusVortex(sInitBonusVortex* p_desc); // 0x4395b0, out of line (called from the factory)

	void InitialiseObject();            // slot 4: 0x439680 load the textures, build the quads
	int UpdateObject(float p_time);   // VTable0x18: slot 6: 0x439a20 animate
	void ShutDownObject();            // slot 7: 0x4399d0 release the textures
	void Render();            // slot 12: 0x439bd0 compute the geometry and draw it
	virtual int GetObjectSize(); // slot 20: 0x439670

	// cAtomPhysics slot 13 (0x439b10): collision response. While active it notifies the other body.
	int PreventCollisionImpulse(cCollisionInfo* p_contact);

	int m_unk0xb4;           // 0xb4 save game record (description +0xdc)
	int m_unk0xb8;           // 0xb8 result of IsBonusVortexActive (-2 .. 1)
	int m_active;            // 0xbc
	Vector m_pos;             // 0xc0 where the vortex stands (3.5 below the placement)
	float m_scale;           // 0xcc 1.0
	float m_phase;           // 0xd0 0 - 1, advances 60 per second
	int m_frame;             // 0xd4 texture frame 0 - 15
	float m_angleA;          // 0xd8 spin of the centre line
	float m_angleB;          // 0xdc spin of the rings
	float m_angleC;          // 0xe0
	float m_whisp[5];        // 0xe4 phase of each cone (random start)
	sOilQuad m_funnel[80];   // 0xf8 5 rings of 16
	int m_funnelTex[16];     // 0x23f8 "test01" .. "test16"
	sOilQuad m_cone[30];     // 0x2438 5 cones of 6
	int m_coneTex[6];        // 0x3158 "whisp01" .. "whisp06"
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
