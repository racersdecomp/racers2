#ifndef PICKUP_H
#define PICKUP_H

#include "stubs_g6.h"

// Unit 0x481020 - 0x4815a0: the base of the pickups (cGeneralMobile subclass), and the two default
// descriptions of pickup objects built by the static initialisers 0x481050 and 0x481210. The class
// name is a guess from the model strings ("game data\common\pickups\pickup.md2").

// Manager the pickup tells about its state changes (pointer at 0x5544a4). The name is a guess.
class cPickupManager {
public:
	void FUN_00490170(cObject* p_pickup, int p_a);
	void FUN_004901b0(cObject* p_pickup, int p_a);
	void FUN_00490210(cObject* p_pickup, int p_a);
	void FUN_00490250(cObject* p_pickup, int p_a);
};

extern cPickupManager* g_unk0x5544a4;

// Description of a pickup object as the static initialisers build it.
// SIZE 0xf0
struct sPickupDesc : public sGeneralMobileDesc {
	sPickupDesc(unsigned int p_flags, const char* p_model, unsigned int p_mobileFlags);
};

// States: 0 = waiting, 1 = taken, 2 = counting down, 3 = ready.
// SIZE 0x194
// VTABLE: LEGORACERS2 0x5334ec cObject
// VTABLE: LEGORACERS2 0x53349c cMobileBody
class cPickup : public cGeneralMobile {
public:
	cPickup(sGeneralMobileDesc* p_desc);
	virtual ~cPickup();

	void FUN_004a2f10();
	virtual void FUN_004a2fe0();
	int VTable0x18(int p_dt); // the argument is a float
	virtual int VTable0x50();
	virtual void VTable0x54();
	virtual void VTable0x58(int p_a);
	virtual void VTable0x5c(int p_a) {}
	virtual void VTable0x60();
	virtual int VTable0x64(int p_a) { return 0; }

	void FUN_00481450();
	void FUN_00481460();
	void FUN_004814f0();
	int FUN_00481540();
	void FUN_00481570(int p_a);

	int m_unk0x180;   // 0x180
	int m_state;      // 0x184
	int m_unk0x188;   // 0x188
	float m_timer;    // 0x18c
	int m_unk0x190;   // 0x190
};

#endif // PICKUP_H
