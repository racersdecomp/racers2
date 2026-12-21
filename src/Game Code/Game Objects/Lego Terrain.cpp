#include "Engine/Core/Speed Conversion.h"
#include "Game Code/Game Objects/Game Statics.h"
#include "Game Code/Game Objects/Lego Terrain.h"

#include "Engine/Core/maths.h"


// Unit 0x44b0d0 - 0x44b250. Static initialisers in order: 2 pi (0x44b0d0/0x44b0e0), NoName
// (0x44b0f0/0x44b100), MF_IntoRunBlend (0x44b110/0x44b120), MF_FromBuilderAnimBlend (0x44b140/0x44b150) and the
// factory (0x44b1f0/0x44b200).

// FUNCTION: LEGORACERS2 0x44b170
cLegoTerrain::cLegoTerrain(sInitTerrain2* p_desc)
	: cTerrain(p_desc)
{
}

// FUNCTION: LEGORACERS2 0x44b1b0
void cLegoTerrain::InitialiseObject()
{
	cTerrain::InitialiseObject();
	gpRaceData->m_pBaseTerrain = this;
}

// FUNCTION: LEGORACERS2 0x44b1d0
void cLegoTerrain::ShutDownObject()
{
	cTerrain::ShutDownObject();
	gpRaceData->m_pBaseTerrain = 0;
}

// VTABLE: LEGORACERS2 0x531a14
class cRegisterLegoTerrain : public cObjectFactory {
public:
	cRegisterLegoTerrain() : cObjectFactory("cLegoTerrain") {}
	// FUNCTION: LEGORACERS2 0x44b220
	virtual cObject* MakeGameObj(int p_unused, void* p_desc) { return new cLegoTerrain((sInitTerrain2*) p_desc); }
};

// GLOBAL: LEGORACERS2 0x56ec50
cRegisterLegoTerrain gRegisterLegoTerrain;

// GLOBAL: LEGORACERS2 0x542ee0
cObjectFactory* pRegisterLegoTerrain = &gRegisterLegoTerrain;

// cLegoTerrain::`scalar deleting destructor' (0x44b190) is an ICF fold group: paired through the fold pin in
// third_party/strmbase/library_folds.txt (tools/foldsyms.py), whichever copy the linker keeps.
