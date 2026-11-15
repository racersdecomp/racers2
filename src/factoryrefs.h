#ifndef FACTORYREFS_H
#define FACTORYREFS_H

#include "secondaryfxmanager.h"

// Global object at 0x5543f8 (also used by cLR2App's settings code, 0x40a7d0). Not decompiled.
class cUnk0x5543f8 {
public:
	// Empty: 0x479030, the shared bare ret the original link folded many empty functions into.
	// It is annotated as cSecondaryFXManager::FUN_004aa790, so call that copy.
	void FUN_00479030() { ((cSecondaryFXManager*) this)->cSecondaryFXManager::FUN_004aa790(); }
};

extern cUnk0x5543f8 g_unk0x5543f8;

#endif // FACTORYREFS_H
