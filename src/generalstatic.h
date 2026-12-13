#ifndef GENERALSTATIC_H
#define GENERALSTATIC_H

#include "objectlist.h"

// Static scenery object, 0xb4 bytes.
// VTABLE: LEGORACERS2 0x5352ec cObject
// VTABLE: LEGORACERS2 0x53529c cAtomPhysics
class cGeneralStatic : public cObject, public cAtomPhysics {
public:
	cGeneralStatic(cTypeId p_type, sObjectDesc* p_desc);
	~cGeneralStatic();
	void InitialiseObject();
	void ShutDownObject(); // 0x4bcef0 in the original vtable, not in this file
};

class cObjectFactory;
extern cObjectFactory* g_unk0x549a74;
extern cObjectFactory* g_unk0x549a78;

#endif // GENERALSTATIC_H
