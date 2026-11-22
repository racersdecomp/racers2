#ifndef THEPITS_H
#define THEPITS_H

#include "collisiongrid.h"
#include "eventnames.h"
#include "generalstatic.h"

// Pit stop scenery ("cThePits"), 0xb4 bytes: a cGeneralStatic with no extra data.
// VTABLE: LEGORACERS2 0x531cf0 cObject
// VTABLE: LEGORACERS2 0x531ca0 cUnk0x54
class cThePits : public cGeneralStatic {
public:
	cThePits(sObjectDesc* p_desc);
	~cThePits();
	virtual void InitialiseObject();
	virtual void ShutDownObject();
	virtual int VTable0x50(); // size of the object
	virtual int VTable0x34(sContact* p_contact);
};

#endif // THEPITS_H
