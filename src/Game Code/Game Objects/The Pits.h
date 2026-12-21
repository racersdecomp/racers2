#ifndef THEPITS_H
#define THEPITS_H

#include "Engine/Objects/GenStatic.h"

struct cCollisionInfo;

// Pit stop scenery ("cThePits"), 0xb4 bytes: a cGeneralStatic with no extra data.
// VTABLE: LEGORACERS2 0x531cf0 cObject
// VTABLE: LEGORACERS2 0x531ca0 cAtomPhysics
class cThePits : public cGeneralStatic {
public:
	cThePits(sInitGeneralStatic* p_desc);
	~cThePits();
	virtual void InitialiseObject();
	virtual void ShutDownObject();
	// FUNCTION: LEGORACERS2 0x451b60
	virtual int GetObjectSize() { return sizeof(*this); } // VTable0x50: size of the object
	virtual int PreventCollisionImpulse(cCollisionInfo* p_contact);
};

class cObjectFactory;
extern cObjectFactory* pRegisterThePits;

#endif // THEPITS_H
