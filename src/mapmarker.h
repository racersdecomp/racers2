#ifndef MAPMARKER_H
#define MAPMARKER_H

#include "posobject.h"

#include "hud.h"
#include "objectfactory.h"

// Parameters of a cMapMarker in its description (overlaying sPlacementDesc::m_rot).
struct sMapMarkerParams {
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
		: cPositionalObj(p_desc), m_unk0x64(((sMapMarkerParams*) &p_desc->m_placement.m_rot)->m_unk0x40),
		  m_index(((sMapMarkerParams*) &p_desc->m_placement.m_rot)->m_index)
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
		if ((((sObjectDesc*) p_desc)->m_flags & 4) != 4) {
			((sObjectDesc*) p_desc)->m_flags |= 4;
		}

		return new cMapMarker((sObjectDesc*) p_desc);
	}
};

#endif // MAPMARKER_H
