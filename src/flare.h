#ifndef FLARE_H
#define FLARE_H

#include "gmglobals.h"

#include "effectsmanager.h"
#include "flarelist.h"
#include "objectlist.h"

#include <math.h>
#include <string.h>

// sFlareDesc and the flare list cEffectFlares: flarelist.h. The owner of the flare list (pointer at
// 0x55449c) is the effects manager (effectsmanager.h).
typedef cEffectsManager cUnk0x55449c;


// FUN_inline_FloatToInt: maths.h.

// Single flare; the description's rotation fields hold the size, the colour and one more value.
// SIZE 0x5c
// VTABLE: LEGORACERS2 0x531054
class cFlare : public cObject {
public:
	cFlare(sObjectDesc* p_desc) : cObject(9, p_desc, 0), m_handle(-1) {}

	void InitialiseObject();
	void ShutDownObject();

	int m_handle; // 0x58
};

// Ring of flares.
// SIZE 0x25c
// VTABLE: LEGORACERS2 0x5310b4
class cFlareCircle : public cObject {
public:
	cFlareCircle(sObjectDesc* p_desc) : cObject(9, p_desc, 0) 
	{
		for (int i = 0; i < 0x80; i++) {
			m_handles[i] = -1;
		}
	}

	void InitialiseObject();
	void ShutDownObject();

	int m_count;          // 0x58
	int m_handles[0x80];  // 0x5c
};

// VTABLE: LEGORACERS2 0x531044
class cRegisterFlare : public cObjectFactory {
public:
	cRegisterFlare(const char* p_name) : cObjectFactory(p_name) {}

	// FUNCTION: LEGORACERS2 0x43c600
	cObject* MakeGameObj(int p_unused, sObjectDesc* p_desc) { return new cFlare(p_desc); }
};

// VTABLE: LEGORACERS2 0x5310a4
class cRegisterFlareCircle : public cObjectFactory {
public:
	cRegisterFlareCircle(const char* p_name) : cObjectFactory(p_name) {}

	// FUNCTION: LEGORACERS2 0x43c750
	cObject* MakeGameObj(int p_unused, sObjectDesc* p_desc) { return new cFlareCircle(p_desc); }
};

#endif // FLARE_H
