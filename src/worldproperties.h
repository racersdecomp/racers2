#ifndef WORLDPROPERTIES_H
#define WORLDPROPERTIES_H

#include "objectlist.h"

// Object description of a cWorldProperties record in a .WRL file (0x38 bytes: the common
// sObjectDesc header followed by the gravity, -19.0 in every shipped world).
struct sWorldPropertiesDesc {
	unsigned int m_flags; // 0x00
	String24 m_name;       // 0x04
	String24 m_parentName; // 0x1c
	float m_gravity;      // 0x34
};

// Per-world settings object, 0x58 bytes (a bare cObject). Its only job is to pass the world's
// gravity to the physics code when it is created.
// VTABLE: LEGORACERS2 0x5353ec
class cWorldProperties : public cObject {
public:
	cWorldProperties(sObjectDesc* p_desc);
};

// Sets the gravity used by the physics code (0x4a6020, physics unit below; it stores the value
// and value / 3.6).
void FUN_004a6020(float p_gravity);

#endif // WORLDPROPERTIES_H
