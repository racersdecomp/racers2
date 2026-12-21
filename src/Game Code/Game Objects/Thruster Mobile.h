#ifndef THRUSTERMOBILE_H
#define THRUSTERMOBILE_H

#include "Engine/Objects/GenMobile.h"
#include "Engine/Render/RGBA.h"

class cSteamPoint;

// Description of a cThrusterMobile: sInitGeneralMobile plus three colours and a flare texture.
// Member names from behaviour (UNSURE-NAME).
struct sThrusterMobileDesc : public sInitGeneralMobile {
	cRGBA m_FlareColour;       // 0xf0 the two thruster flares
	cRGBA m_SteamColour;       // 0xf4 the two steam points
	cRGBA m_EngineFlareColour; // 0xf8
	int m_EngineFlareTexture;  // 0xfc FlareEnum
};

// Mobile object with two thruster flares ("cThrusterMobile"), 0x19c bytes.
// VTABLE: LEGORACERS2 0x531db0 cObject
// VTABLE: LEGORACERS2 0x531d60 cMobilePhysics
class cThrusterMobile : public cGeneralMobile {
public:
	virtual int UpdateObject(float p_time); // out of line (PS2)
	cThrusterMobile(sThrusterMobileDesc* p_desc);
	~cThrusterMobile();
	virtual void InitialiseObject();
	virtual void ShutDownObject();

	int GetEffectPosition(Vector& p_out, char* p_name);

	// Member names from behaviour (UNSURE-NAME).
	int m_FlaresAdded;           // 0x180 set once the flares exist
	cSteamPoint* m_pSteamPoint01; // 0x184 at THRUSTERPOS01
	cSteamPoint* m_pSteamPoint02; // 0x188 at THRUSTERPOS02
	cRGBA m_FlareColour;         // 0x18c
	cRGBA m_SteamColour;         // 0x190
	cRGBA m_EngineFlareColour;   // 0x194
	int m_EngineFlareTexture;    // 0x198
};

class cObjectFactory;
extern cObjectFactory* pRegisterThrusterMobile;

#endif // THRUSTERMOBILE_H
