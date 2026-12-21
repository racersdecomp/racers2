#ifndef MAPMARKER_H
#define MAPMARKER_H

#include "Engine/Objects/Positional Object.h"

#include "Engine/Core/ClassRegister.h"

// A cMapMarker's description: the common head, the position, the track and the marker number. UNSURE-NAME
struct sInitMapMarker : public sInitCObject {
	Vector m_Pos;   // 0x34
	int m_TrackID;  // 0x40 track the marker belongs to. UNSURE-NAME
	int m_Index;    // 0x44 marker number
};

// Position marker used by the HUD map ("cMapMarker1" ... "cMapMarker4": the first three give the
// corners of the map).
// SIZE 0x6c
// VTABLE: LEGORACERS2 0x5306c4
class cMapMarker : public cPositionalObj {
public:
	cMapMarker(sInitMapMarker* p_desc) : cPositionalObj(p_desc, p_desc->m_Pos), m_TrackID(p_desc->m_TrackID), m_Index(p_desc->m_Index)
	{
	}

	// FUNCTION: LEGORACERS2 0x42d260 FOLDED
	int GetObjectSize() { return sizeof(*this); }

	int m_TrackID; // 0x64 UNSURE-NAME
	int m_Index;   // 0x68
};

// VTABLE: LEGORACERS2 0x5306b4
class cRegisterMapMarker : public cObjectFactory {
public:
	cRegisterMapMarker(const char* p_name) : cObjectFactory(p_name) {}

	// FUNCTION: LEGORACERS2 0x42d1e0
	cObject* MakeGameObj(int p_unused, void* p_desc)
	{
		((sInitMapMarker*) p_desc)->State.SetUpdateSleep(1);

		return new cMapMarker((sInitMapMarker*) p_desc);
	}
};

extern cObjectFactory* pRegisterMapMarker;

#endif // MAPMARKER_H
