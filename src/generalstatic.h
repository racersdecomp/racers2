#ifndef GENERALSTATIC_H
#define GENERALSTATIC_H

#include "objectlist.h"

// Static scenery object, 0xb4 bytes.
// VTABLE: LEGORACERS2 0x5352ec cObject
// VTABLE: LEGORACERS2 0x53529c cUnk0x54
class cGeneralStatic : public cObject, public cUnk0x54 {
public:
	cGeneralStatic(cTypeId p_type, sObjectDesc* p_desc);
	~cGeneralStatic();
	void InitialiseObject();
	void ShutDownObject(); // 0x4bcef0 in the original vtable, not in this file
};

#endif // GENERALSTATIC_H
