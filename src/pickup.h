#ifndef PICKUP_H
#define PICKUP_H

// PROVISIONAL copy of the cPickup declaration that worker g6 is decompiling (unit 0x481020 -
// 0x4815a0, branch w/g6, src/pickup.h); on integration use that file instead. Only what the
// subclasses need; the bodies are placeholders in stubs_g14.cpp.

#include "generalmobile.h"

// States: 0 = waiting, 1 = taken, 2 = counting down, 3 = ready.
// SIZE 0x194
// VTABLE: LEGORACERS2 0x5334ec cObject
// VTABLE: LEGORACERS2 0x53349c cMobileBody
class cPickup : public cGeneralMobile {
public:
	cPickup(sGeneralMobileDesc* p_desc); // 0x4813c0
	virtual ~cPickup();

	void FUN_004a2f10();                  // 0x481410
	virtual void FUN_004a2fe0();
	int VTable0x18(float p_dt);           // 0x481470
	virtual int VTable0x50();             // 0x481400: size
	virtual void VTable0x54();
	virtual void VTable0x58(int p_a);     // 0x4814b0
	virtual void VTable0x5c(int p_a) {}
	virtual void VTable0x60();            // 0x481500
	virtual int VTable0x64(int p_a) { return 0; }

	int m_unk0x180;   // 0x180
	int m_state;      // 0x184
	int m_unk0x188;   // 0x188
	float m_timer;    // 0x18c
	int m_unk0x190;   // 0x190
};

#endif // PICKUP_H
