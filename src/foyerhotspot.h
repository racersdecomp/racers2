#ifndef FOYERHOTSPOT_H
#define FOYERHOTSPOT_H

#include "gmglobals.h"

#include "posobject.h"

class cFoyerHotSpot;

// Owner of the foyer hot spots (pointer at 0x55447c); its unit is around 0x43a2f0. The hot
// spots register themselves by index. Provisional declaration.
class cUnk0x55447c {
public:
	void FUN_0043a410(cFoyerHotSpot* p_spot); // m_spots[p_spot->m_index] = p_spot
	void FUN_0043a420(cFoyerHotSpot* p_spot); // m_spots[p_spot->m_index] = 0

	void FUN_0043ab40(int p_a, int p_b); // (w/g15)
	void FUN_0043aba0(int p_a);
	void FUN_0043afb0(int p_a);

	char m_unk0x00[0x58];
	int m_state; // 0x58 (pausescreen.cpp)
	char m_unk0x5c[0xe4 - 0x5c];
	int m_unk0xe4; // 0xe4 (w/g15)
	int m_unk0xe8; // 0xe8
};


// Spherical trigger area in the foyer. The description's rotation fields hold the radius and
// the hot spot index.
// SIZE 0x6c
// VTABLE: LEGORACERS2 0x530fc4
class cFoyerHotSpot : public cPosObject {
public:
	cFoyerHotSpot(sObjectDesc* p_desc)
		: cPosObject(p_desc), m_radiusSq(FUN_inline_Square(p_desc->m_placement.m_rot.m_x)),
		  m_index(*(int*) &p_desc->m_placement.m_rot.m_y)
	{
	}

	static float FUN_inline_Square(float p_x) { return p_x * p_x; }

	void FUN_004a2f10();
	int VTable0x14() { return 0; }
	void FUN_004a2fe0();
	int VTable0x50() { return sizeof(*this); } // 0x42d260 (shared with another 0x6c-byte class)

	int FUN_0043c330(const sVec3* p_pos);

	float m_radiusSq; // 0x64
	int m_index;      // 0x68
};

// VTABLE: LEGORACERS2 0x530fb4
class cFoyerHotSpotFactory : public cObjectFactory {
public:
	cFoyerHotSpotFactory(const char* p_name) : cObjectFactory(p_name) {}

	cObject* FUN_004a3e60(int p_unused, sObjectDesc* p_desc);
};

#endif // FOYERHOTSPOT_H
