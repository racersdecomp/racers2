#ifndef THRUSTERMOBILE_H
#define THRUSTERMOBILE_H

#include "generalmobile.h"

// Description of a cThrusterMobile: sInitGeneralMobile plus four dwords.
struct sThrusterMobileDesc : public sInitGeneralMobile {
	unsigned int m_unk0xf0; // 0xf0
	unsigned int m_unk0xf4; // 0xf4
	unsigned int m_unk0xf8; // 0xf8
	unsigned int m_unk0xfc; // 0xfc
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

	int m_unk0x180;          // 0x180 set once the flares exist
	cObject* m_unk0x184;     // 0x184 second thruster flare
	cObject* m_unk0x188;     // 0x188 first thruster flare
	unsigned int m_unk0x18c; // 0x18c
	unsigned int m_unk0x190; // 0x190
	unsigned int m_unk0x194; // 0x194
	unsigned int m_unk0x198; // 0x198
};

class cObjectFactory;
extern cObjectFactory* g_unk0x543518;

#endif // THRUSTERMOBILE_H
