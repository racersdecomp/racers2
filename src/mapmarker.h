#ifndef MAPMARKER_H
#define MAPMARKER_H

#include "posobject.h"

#include "objectfactory.h"

// A cMapMarker's description: the common head, the position, the track and the marker number. UNSURE-NAME
struct sInitMapMarker : public sInitCObject {
	Vector m_pos;   // 0x34
	int m_trackID;  // 0x40 track the marker belongs to. UNSURE-NAME
	int m_index;    // 0x44 marker number
};

// Position marker used by the HUD map ("cMapMarker1" ... "cMapMarker4": the first three give the
// corners of the map).
// SIZE 0x6c
// VTABLE: LEGORACERS2 0x5306c4
class cMapMarker : public cPositionalObj {
public:
	cMapMarker(sInitMapMarker* p_desc) : cPositionalObj(p_desc, p_desc->m_pos), m_trackID(p_desc->m_trackID), m_index(p_desc->m_index)
	{
	}

	// FUNCTION: LEGORACERS2 0x42d260 FOLDED
	int GetObjectSize() { return sizeof(*this); }

	int m_trackID; // 0x64 UNSURE-NAME
	int m_index;   // 0x68
};

// VTABLE: LEGORACERS2 0x5306b4
class cRegisterMapMarker : public cObjectFactory {
public:
	cRegisterMapMarker(const char* p_name) : cObjectFactory(p_name) {}

	// FUNCTION: LEGORACERS2 0x42d1e0
	cObject* MakeGameObj(int p_unused, void* p_desc)
	{
		((sInitMapMarker*) p_desc)->m_flags.SetUpdateSleep(1);

		return new cMapMarker((sInitMapMarker*) p_desc);
	}
};

extern cObjectFactory* pRegisterMapMarker;

#endif // MAPMARKER_H
