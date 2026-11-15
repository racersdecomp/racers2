#ifndef FACTORYREFS_H
#define FACTORYREFS_H

#include "secondaryfxmanager.h"

// Global object at 0x5543f8 (also used by cLR2App's settings code, 0x40a7d0). Not decompiled.
class cUnk0x496120;
class cUnk0x48;
class cMobileBody;

class cUnk0x5543f8 {
public:
	cUnk0x496120* FUN_00496120(); // 0x496120: returns m_unk0xa4 (bonuspickup.h)
	void FUN_004086e0();
	void FUN_00409e50();
	void FUN_0040a290(int p_a, int p_b);
	void FUN_0040a3b0();
	void FUN_0045e960(cUnk0x48* p_model);                     // used by the car (legocar.cpp)
	void FUN_0045edf0(int p_a, cMobileBody* p_b, int p_c);
	void FUN_0045ee30(int p_a);
	void FUN_0045e9b0(cUnk0x48* p_model, float p_a);
	void FUN_0045e930(cUnk0x48* p_model, int p_a);

	// Empty: 0x479030, the shared bare ret the original link folded many empty functions into.
	// It is annotated as cSecondaryFXManager::FUN_004aa790, so call that copy.
	void FUN_00479030() { ((cSecondaryFXManager*) this)->cSecondaryFXManager::FUN_004aa790(); }

	char m_unk0x00[0xa4];    // 0x00
	cUnk0x496120* m_unk0xa4; // 0xa4
};

extern cUnk0x5543f8 g_unk0x5543f8;

#endif // FACTORYREFS_H
