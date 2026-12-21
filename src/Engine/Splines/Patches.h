#ifndef PATCH_H
#define PATCH_H

#include "Engine/Objects/GenStatic.h"
#include "Engine/Core/ClassRegister.h"

// Unit 0x4c2e00 - 0x4c2fc0: the "cPatch" object factory. A patch is a plain cGeneralStatic; the
// factory only differs from the cGeneralStatic one in not touching the description's flags.
// The unit also defines a default object description head ("NoName") and a default placement
// that game code copies when it creates patches.

// VTABLE: LEGORACERS2 0x5365c0
class cRegisterPatch : public cObjectFactory {
public:
	cRegisterPatch() : cObjectFactory("cPatch") {}

	// FUNCTION: LEGORACERS2 0x4c2f80
	cObject* MakeGameObj(int p_unused, void* p_desc) { return new cGeneralStatic(9, (sInitGeneralStatic*) p_desc); }
};

extern sInitCObject g_patchDesc;
struct sInitAtomPhysics; // stubs.h
typedef sInitAtomPhysics sPlacementDesc;
extern sPlacementDesc g_patchPlacement;

#endif // PATCH_H
