#include "speedconv.h"
#include "legoterrain.h"

#include "maths.h"


// Unit 0x44b0d0 - 0x44b250. Static initialisers in order: 2 pi (0x44b0d0/0x44b0e0), g_unk0x56ec78
// (0x44b0f0/0x44b100), g_unk0x56ec6c (0x44b110/0x44b120), g_unk0x56ec70 (0x44b140/0x44b150) and the
// factory (0x44b1f0/0x44b200).

// GLOBAL: LEGORACERS2 0x542edc
const float g_unk0x542edc = 0.5f;
// GLOBAL: LEGORACERS2 0x53196c
const float g_unk0x53196c = 0.25f;

// GLOBAL: LEGORACERS2 0x56ec78
String24 g_unk0x56ec78 = String24("noname");

// GLOBAL: LEGORACERS2 0x56ec6c
float g_unk0x56ec6c = 1.0f / g_unk0x542edc;

// GLOBAL: LEGORACERS2 0x56ec70
float g_unk0x56ec70 = 1.0f / g_unk0x53196c;

// FUNCTION: LEGORACERS2 0x44b170
cLegoTerrain::cLegoTerrain(sObjectDesc* p_desc)
	: cTerrain(p_desc)
{
}

// FUNCTION: LEGORACERS2 0x44b1b0
void cLegoTerrain::InitialiseObject()
{
	cTerrain::InitialiseObject();
	gpRaceData->m_unk0x48 = this;
}

// FUNCTION: LEGORACERS2 0x44b1d0
void cLegoTerrain::ShutDownObject()
{
	cTerrain::ShutDownObject();
	gpRaceData->m_unk0x48 = 0;
}

// VTABLE: LEGORACERS2 0x531a14
class cRegisterLegoTerrain : public cObjectFactory {
public:
	cRegisterLegoTerrain() : cObjectFactory("cLegoTerrain") {}
	virtual cObject* MakeGameObj(int p_unused, sObjectDesc* p_desc);
};

// GLOBAL: LEGORACERS2 0x56ec50
cRegisterLegoTerrain g_legoTerrainFactory;

// GLOBAL: LEGORACERS2 0x542ee0
cObjectFactory* g_unk0x542ee0 = &g_legoTerrainFactory;

// FUNCTION: LEGORACERS2 0x44b220
cObject* cRegisterLegoTerrain::MakeGameObj(int p_unused, sObjectDesc* p_desc)
{
	return new cLegoTerrain(p_desc);
}

// SYNTHETIC: LEGORACERS2 0x44b190
// cLegoTerrain::`scalar deleting destructor'
