#ifndef REVERB_H
#define REVERB_H

#include "gmglobals.h"

#include "hud.h"
#include "objectlist.h"

class cReverbArea;
class cReverbGateway;

// Parameters of a cReverbArea / cReverbGateway in their descriptions (overlaying sPlacementDesc).
struct sReverbAreaParams {
	float m_unk0x34;     // 0x34 reverb parameter (passed to the sound manager)
	float m_unk0x38;     // 0x38 reverb parameter
	int m_effect;      // 0x3c reverb effect
	int m_unk0x40;     // 0x40 matched against the camera test (see cReverbAreaManager::GetReverbArea)
};

// Parameters of a cReverbInit in its description.
struct sReverbInitParams {
	char m_unk0x00[0x4c]; // 0x00
	int m_effect;        // 0x4c default reverb effect
	float m_unk0x50;       // 0x50 default reverb parameter
	float m_unk0x54;       // 0x54 default reverb parameter
};

// Sound manager (FUN_004af2f0(1)): slot 0x28 sets the reverb. cPS2SoundInterface, soundmanager.h.

// Bit set with one bit (or all bits for 0xfc) set. Constructor 0x43d260; probably cLayerMask's own.
struct sBitSetInit : public cLayerMask {
	sBitSetInit(unsigned char p_group);
};

// A quad that the listener crosses to enter or leave a reverb area (0xa8 bytes).
// SIZE 0xa8
// VTABLE: LEGORACERS2 0x5311f8
class cReverbGateway : public cObject {
public:
	cReverbGateway(sObjectDesc* p_desc);
	~cReverbGateway();

	// FUNCTION: LEGORACERS2 0x49a640 FOLDED
	int VTable0x18(float) { return 1; }

	void FUN_inline_InitQuad(sObjectDesc* p_desc);
	int FUN_0043d2d0(const Vector* p_start, const Vector* p_dir, const Vector* p_end, float* p_t);
	int FUN_0043d5d0(const Vector* p_pos);

	Vector m_pos;         // 0x58 centre
	Vector m_corners[4];  // 0x64
	Vector m_normal;      // 0x94
	int m_unk0xa0;       // 0xa0 1 = never crossed, 2 = always inside
	float m_radiusSq;    // 0xa4 squared radius around the centre outside of which the quad is not tested
};

// A reverb region with the gateways that bound it (0x8c bytes).
// SIZE 0x8c
// VTABLE: LEGORACERS2 0x531188
class cReverbArea : public cObject {
public:
	cReverbArea(sObjectDesc* p_desc);
	~cReverbArea();

	// match-only (cmp8: the site that halves FUN_inline_InitQuad's share)
	void FUN_inline_AddGateway(cReverbGateway* p_gateway)
	{
		m_gateways[m_numGateways] = p_gateway;
		m_numGateways++;
	}
	int FUN_0043d660(const Vector* p_pos, int p_flag);
	int FUN_0043d6c0(const Vector* p_start, const Vector* p_dir, const Vector* p_end, float* p_t);

	float m_unk0x58;                 // 0x58
	float m_unk0x5c;                 // 0x5c
	int m_effect;                  // 0x60
	int m_unk0x64;                 // 0x64
	int m_numGateways;             // 0x68
	cReverbGateway* m_gateways[8]; // 0x6c
};

// The position source embedded at +0x58 of the objects in the object list (its vtable slot 5 returns the position).
class sPosSource {
public:
	virtual void VTable0x00() = 0;
	virtual void VTable0x04() = 0;
	virtual void VTable0x08() = 0;
	virtual void VTable0x0c() = 0;
	virtual void VTable0x10() = 0;
	virtual const Vector* VTable0x14() = 0;
};

// Keeps track of the reverb areas and which one each listener is in (the object at 0x5544bc).
// The name is a guess.
// SIZE 0xbc
// VTABLE: LEGORACERS2 0x531248
class cReverbAreaManager : public cObject {
public:
	cReverbAreaManager(sObjectDesc* p_desc);

	void FUN_0043d750();
	void SetDefaultsAndInitialise(int p_effect, float p_a, float p_b);
	int IsOutsideAllAreas(cObject* p_listener);
	int FUN_0043d870(int p_index, Vector p_pos);
	int VTable0x18(float p_time);
	void EnterArea(int p_index, cReverbArea* p_area);
	void LeaveArea(int p_index, int p_flag);
	void EnterPauseMode();
	void FUN_0043dbc0();
	void FUN_0043dbf0(int p_index, const Vector* p_pos);
	void FUN_0043dc30();
	cReverbArea* GetReverbArea(const Vector* p_pos);

	int m_numAreas;               // 0x58
	cReverbArea* m_areas[8];      // 0x5c
	float m_unk0x7c;                // 0x7c default reverb parameter
	float m_unk0x80;                // 0x80 default reverb parameter
	int m_defaultEffect;          // 0x84
	int m_currentEffect;          // 0x88
	cReverbArea* m_current[2];    // 0x8c area each listener is in
	Vector m_lastPos[2];           // 0x94
	cObject* m_listeners[2];      // 0xac
	int m_unk0xb4;                // 0xb4
	int m_unk0xb8;                // 0xb8
};


// Sets the default reverb when the world starts and clears it when it ends (0x58 bytes).
// SIZE 0x58
extern int gDefaultReverb; // reverb.cpp (PS2 name)

// VTABLE: LEGORACERS2 0x5312a8
class cReverbInit : public cObject {
public:
	cReverbInit(sObjectDesc* p_desc) : cObject(10, p_desc, 0) {}

	// FUNCTION: LEGORACERS2 0x43dd60
	void InitialiseObject()
	{
		cObject::InitialiseObject();
		sReverbInitParams* params = (sReverbInitParams*) m_desc;
		g_unk0x5544bc->SetDefaultsAndInitialise(params->m_effect, params->m_unk0x50, params->m_unk0x54);
		g_unk0x5544bc->LeaveArea(0, 1);
	}
	// FUNCTION: LEGORACERS2 0x43dda0
	void ShutDownObject()
	{
		cObject::ShutDownObject();
		if (g_unk0x5544bc) {
			g_unk0x5544bc->m_currentEffect = gDefaultReverb;
		}

		FUN_004af2f0(1)->VTable0x28(0, 0);
	}
};

inline cReverbArea::~cReverbArea()
{
	g_unk0x5544bc->FUN_0043d750();
}

inline cReverbGateway::~cReverbGateway()
{
	g_unk0x5544bc->FUN_0043d750();
}

// The body is split into two inline members (match-only shapes, cmp8): the original calls the Vector operators
// from the normal's `*=` on - a nested-share cut (I2): the quad set-up gets half of the ctor's budget because one
// more candidate site (the area's AddGateway) follows it. Ours still calls the normal's Set as well: its share
// is ~40-45 IL short there (inlprobe: < 48 before the Set; the original inlines Set and calls `*=`). Writing c1
// field by field closes the cut but changes c1's code (85.1 vs 83.5), so it is not used. notes/vc6_inlining.md.
inline cReverbGateway::cReverbGateway(sObjectDesc* p_desc)
	: cObject(9, p_desc, 0), m_pos(p_desc->m_placement.m_pos),
	  m_unk0xa0(*(int*) &p_desc->m_placement.m_unk0x24),
	  m_radiusSq(-1.0f)
{
	FUN_inline_InitQuad(p_desc);

	if (p_desc->m_parentName.m_name[0]) {
		unsigned char group = p_desc->m_flags >> 5;
		cReverbArea* area = (cReverbArea*) FUN_004a37f0(&p_desc->m_parentName, 1, &sBitSetInit(group));
		area->FUN_inline_AddGateway(this);
	}
}

// match-only
inline void cReverbGateway::FUN_inline_InitQuad(sObjectDesc* p_desc)
{
	Matrix m;
	m.FUN_004a4d30(&p_desc->m_placement.m_rot);

	sVec3C c0(m.m_m[0][0], m.m_m[1][0], m.m_m[2][0]);
	c0 *= p_desc->m_placement.m_unk0x1c * 0.5f;
	sVec3C c1(m.m_m[0][1], m.m_m[1][1], m.m_m[2][1]);
	c1 *= p_desc->m_placement.m_unk0x20 * 0.5f;

	m_normal.FUN_inline_Set(m.m_m[0][2], m.m_m[1][2], m.m_m[2][2]);
	m_normal *= -1.0f;

	m_corners[0] = m_pos;
	m_corners[0] += c1;
	m_corners[1] = m_corners[0];
	m_corners[0] -= c0;
	m_corners[1] += c0;
	m_corners[2] = m_pos;
	m_corners[2] -= c1;
	m_corners[3] = m_corners[2];
	m_corners[2] += c0;
	m_corners[3] -= c0;

	Vector t = m_corners[0];
	t -= m_pos;
	t *= 1.5f;
	m_radiusSq = t.FUN_00431ef0(t) + 5.0f;
}

// VTABLE: LEGORACERS2 0x5311d8
class cRegisterReverbArea : public cObjectFactory {
public:
	cRegisterReverbArea(const char* p_name) : cObjectFactory(p_name) {}

	// FUNCTION: LEGORACERS2 0x43ced0
	cObject* MakeGameObj(int p_unused, sObjectDesc* p_desc)
	{
		if ((p_desc->m_flags & 4) != 4) {
			p_desc->m_flags |= 4;
		}

		return new cReverbArea(p_desc);
	}
};

// VTABLE: LEGORACERS2 0x5311e8
class cRegisterReverbGateway : public cObjectFactory {
public:
	cRegisterReverbGateway(const char* p_name) : cObjectFactory(p_name) {}

	// FUNCTION: LEGORACERS2 0x43cf40
	cObject* MakeGameObj(int p_unused, sObjectDesc* p_desc)
	{
		if ((p_desc->m_flags & 4) != 4) {
			p_desc->m_flags |= 4;
		}

		return new cReverbGateway(p_desc);
	}
};

// VTABLE: LEGORACERS2 0x531298
class cRegisterReverbInit : public cObjectFactory {
public:
	cRegisterReverbInit(const char* p_name) : cObjectFactory(p_name) {}

	// FUNCTION: LEGORACERS2 0x43dd20
	cObject* MakeGameObj(int p_unused, sObjectDesc* p_desc) { return new cReverbInit(p_desc); }
};

// Current reverb effect (the manager's, else the default); called by the sound manager.
int FUN_0043dcd0();

#endif // REVERB_H
