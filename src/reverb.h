#ifndef REVERB_H
#define REVERB_H

#include "soundmanager.h"

#include "gamemanager.h"

#include "hud.h"
#include "objectlist.h"
#include "objectfactory.h"

class cReverbArea;
class cReverbGateway;

// UNSURE-NAME: cReverbGateway::m_unk0xa0.
enum eReverbGatewayMode {
	tReverbGatewayNeverCrossed = 1,
	tReverbGatewayAlwaysInside = 2
};

// Description of a cReverbArea. UNSURE-NAME
struct sInitReverbArea : public sInitCObject {
	float m_unk0x34;     // 0x34 reverb parameter (passed to the sound manager)
	float m_unk0x38;     // 0x38 reverb parameter
	int m_effect;      // 0x3c reverb effect
	int m_unk0x40;     // 0x40 matched against the camera test (see cReverbAreaManager::GetReverbArea)
};

// Description of a cReverbInit: the sInitCObject head, 0x18 bytes the object never reads, then the world's default
// reverb. UNSURE-NAME: PS2 names no cReverbInit ctor or desc type; sInit<Class> deriving sInitCObject is the PS2
// pattern. Was the sReverbInitParams overlay on m_desc (op168).
// SIZE 0x58
struct sInitReverbInit : public sInitCObject {
	char m_unk0x34[0x18]; // 0x34
	int m_effect;        // 0x4c default reverb effect
	float m_unk0x50;       // 0x50 default reverb parameter
	float m_unk0x54;       // 0x54 default reverb parameter
};

// Sound manager (cSoundInterface::GetSoundSystem(1)): slot 0x28 sets the reverb. cPS2SoundInterface, soundmanager.h.


// A quad that the listener crosses to enter or leave a reverb area (0xa8 bytes).
// SIZE 0xa8
// VTABLE: LEGORACERS2 0x5311f8
class cReverbGateway : public cObject {
public:
	cReverbGateway(sObjectDesc* p_desc);
	~cReverbGateway();

	// FUNCTION: LEGORACERS2 0x49a640 FOLDED
	int UpdateObject(float) { return 1; } // VTable0x18

	void InitQuad(sObjectDesc* p_desc);
	int FUN_0043d2d0(const Vector* p_start, const Vector* p_dir, const Vector* p_end, float* p_t);
	int Contains(const Vector* p_pos);

	Vector m_pos;         // 0x58 centre
	Vector m_corners[4];  // 0x64
	Vector m_normal;      // 0x94
	int m_unk0xa0;       // 0xa0 1 = never crossed, 2 = always inside
	float m_radiusSq;    // 0xa4 squared radius around the centre outside of which the quad is not tested
	int IsCrossed(const Vector&, const Vector&, const Vector&, float&); // PS2 (no PC body; return type assumed)
};

// A reverb region with the gateways that bound it (0x8c bytes).
// SIZE 0x8c
// VTABLE: LEGORACERS2 0x531188
class cReverbArea : public cObject {
public:
	cReverbArea(sInitReverbArea* p_desc);
	~cReverbArea();

	int Contains(const Vector* p_pos, int p_flag);
	int IsCrossed(const Vector* p_start, const Vector* p_dir, const Vector* p_end, float* p_t);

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
	virtual void IsMobile() = 0;
	virtual void GetPhysicsGroup() = 0;
	virtual void CanBePutToSleep() = 0;
	virtual void GetSurfacePropsAtPos() = 0;
	virtual void CollisionEffectCallBack() = 0;
	virtual const Vector* GetPos() = 0;
};

struct sInitCObject;
// Keeps track of the reverb areas and which one each listener is in (the object at 0x5544bc).
// The name is a guess.
// SIZE 0xbc
// VTABLE: LEGORACERS2 0x531248
class cReverbAreaManager : public cObject {
public:
	cReverbAreaManager(sInitCObject* p_desc);

	void Reset();
	void SetDefaultsAndInitialise(int p_effect, float p_a, float p_b);
	int IsOutsideAllAreas(cObject* p_listener);
	int FUN_0043d870(int p_index, Vector p_pos);
	int UpdateObject(float p_time); // VTable0x18
	void EnterArea(int p_index, cReverbArea* p_area);
	void LeaveArea(int p_index, int p_flag);
	void EnterPauseMode();
	void ExitPauseMode();
	void CameraHasJumped(int p_index, const Vector* p_pos);
	void ListenerHasCutToNewPosition();
	cReverbArea* GetReverbArea(const Vector& p_pos);

	int m_numAreas;               // 0x58
	cReverbArea* m_areas[8];      // 0x5c
	float m_unk0x7c;                // 0x7c default reverb parameter
	float m_unk0x80;                // 0x80 default reverb parameter
	int m_defaultEffect;          // 0x84
	int m_currentEffect;          // 0x88
	cReverbArea* m_current[2];    // 0x8c area each listener is in
	Vector m_lastPos[2];           // 0x94
	cObject* m_listeners[2];      // 0xac
	int m_unk0xb4;                // 0xb4 PS2? CutToNewPosition
	int m_unk0xb8;                // 0xb8
public: // PS2-DECL block: PS2 method names; return types unknown (void placeholder), all UNSURE-SIG
	void SetReverbArea(int, const Vector&); // PS2-DECL: cReverbAreaManager::SetReverbArea(int,const Vector&)
};


// Sets the default reverb when the world starts and clears it when it ends (0x58 bytes).
// SIZE 0x58
extern int gDefaultReverb; // reverb.cpp (PS2 name)

// VTABLE: LEGORACERS2 0x5312a8
class cReverbInit : public cObject {
public:
	cReverbInit(sInitReverbInit* p_desc) : cObject(tGeneralP1, p_desc, 0) {}

	// FUNCTION: LEGORACERS2 0x43dd60
	void InitialiseObject()
	{
		cObject::InitialiseObject();
		sInitReverbInit* desc = (sInitReverbInit*) m_desc;
		gTheGameManager.m_pReverbAreaManager->SetDefaultsAndInitialise(desc->m_effect, desc->m_unk0x50, desc->m_unk0x54);
		gTheGameManager.m_pReverbAreaManager->LeaveArea(0, 1);
	}
	// FUNCTION: LEGORACERS2 0x43dda0
	void ShutDownObject()
	{
		cObject::ShutDownObject();
		if (gTheGameManager.m_pReverbAreaManager) {
			gTheGameManager.m_pReverbAreaManager->m_currentEffect = gDefaultReverb;
		}

		cSoundInterface::GetSoundSystem(1)->MasterSetReverb(0, 0);
	}
};

inline cReverbArea::~cReverbArea()
{
	gTheGameManager.m_pReverbAreaManager->Reset();
}

inline cReverbGateway::~cReverbGateway()
{
	gTheGameManager.m_pReverbAreaManager->Reset();
}


// VTABLE: LEGORACERS2 0x5311d8
class cRegisterReverbArea : public cObjectFactory {
public:
	cRegisterReverbArea(const char* p_name) : cObjectFactory(p_name) {}

	// FUNCTION: LEGORACERS2 0x43ced0
	cObject* MakeGameObj(int p_unused, void* p_desc)
	{
		((sInitReverbArea*) p_desc)->m_flags.SetUpdateSleep(1);

		return new cReverbArea((sInitReverbArea*) p_desc);
	}
};


// VTABLE: LEGORACERS2 0x531298
class cRegisterReverbInit : public cObjectFactory {
public:
	cRegisterReverbInit(const char* p_name) : cObjectFactory(p_name) {}

	// FUNCTION: LEGORACERS2 0x43dd20
	cObject* MakeGameObj(int p_unused, void* p_desc) { return new cReverbInit((sInitReverbInit*) p_desc); }
};

// Current reverb effect (the manager's, else the default); called by the sound manager.

extern cObjectFactory* g_unk0x542260;
extern cObjectFactory* g_unk0x542264;
extern cObjectFactory* g_unk0x542268;

#endif // REVERB_H
