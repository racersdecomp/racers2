#ifndef WORLDPROPERTIES_H
#define WORLDPROPERTIES_H

#include "Engine/Objects/Object Control.h"

// Object description of a cWorldProperties record in a .WRL file (0x38 bytes: the common
// sInitCObject head followed by the gravity, -19.0 in every shipped world). UNSURE-NAME (no PS2 ctor or layout;
// op169: was sWorldPropertiesDesc, a copy of the head fields instead of the base).
struct sInitWorldProperties : public sInitCObject {
	float m_Gravity; // 0x34
};

// Per-world settings object, 0x58 bytes (a bare cObject). Its only job is to pass the world's
// gravity to the physics code when it is created.
// VTABLE: LEGORACERS2 0x5353ec
class cWorldProperties : public cObject {
public:
	cWorldProperties(sInitWorldProperties* p_desc);
};

// Sets the gravity used by the physics code (0x4a6020, physics unit below; it stores the value
// and value / 3.6).

#endif // WORLDPROPERTIES_H
