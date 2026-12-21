#ifndef LEGOTERRAIN_H
#define LEGOTERRAIN_H

#include "Engine/Terrain/Terrain.h"
#include "Engine/Terrain/Terrain Generic.h"

// Terrain object, 0x4af0 bytes. Derives from the engine's terrain class and adds no data.
// VTABLE: LEGORACERS2 0x5319c0 cObject
// VTABLE: LEGORACERS2 0x531970 cAtomPhysics
class cLegoTerrain : public cTerrain {
public:
	cLegoTerrain(sInitTerrain2* p_desc); // the cTerrain2 description (PS2 pair unknown)
	virtual int ReInitialisable() { return 1; } // PS2 overrides it here with cObject's own answer; slot 5: 0x403920
	virtual void InitialiseObject();
	virtual void ShutDownObject();
public: // PS2-DECL block: PS2 method names; return types unknown (void placeholder), all UNSURE-SIG
};

class cObjectFactory;
extern cObjectFactory* pRegisterLegoTerrain;

#endif // LEGOTERRAIN_H
