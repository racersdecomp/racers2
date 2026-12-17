#ifndef MAPMARKER_H
#define MAPMARKER_H

#include "posobject.h"

#include "objectfactory.h"

// A cMapMarker's description: the common head, the position, then its two numbers. UNSURE-NAME (no PS2 layout).
struct sInitMapMarker : public sInitCObject {
	Vector m_pos;   // 0x34
	int m_unk0x40;  // 0x40 compared with the game state's field 0x10
	int m_index;    // 0x44 marker number
};

// Position marker used by the HUD map ("cMapMarker1" ... "cMapMarker4": the first three give the
// corners of the map).
// SIZE 0x6c
// VTABLE: LEGORACERS2 0x5306c4
class cMapMarker : public cPositionalObj {
public:
	cMapMarker(sObjectDesc* p_desc)
		: cPositionalObj(p_desc), m_unk0x64(((sInitMapMarker*) p_desc)->m_unk0x40),
		  m_index(((sInitMapMarker*) p_desc)->m_index)
	{
	}

	// FUNCTION: LEGORACERS2 0x42d260 FOLDED
	int GetObjectSize() { return sizeof(*this); }

	int m_unk0x64; // 0x64
	int m_index;   // 0x68
};

// VTABLE: LEGORACERS2 0x5306b4
class cRegisterMapMarker : public cObjectFactory {
public:
	cRegisterMapMarker(const char* p_name) : cObjectFactory(p_name) {}

	// FUNCTION: LEGORACERS2 0x42d1e0
	cObject* MakeGameObj(int p_unused, void* p_desc)
	{
		((sObjectDesc*) p_desc)->m_flags.SetUpdateSleep(1);

		return new cMapMarker((sObjectDesc*) p_desc);
	}
};

extern cObjectFactory* g_unk0x53fb90;

#endif // MAPMARKER_H
