#ifndef FOYERHOTSPOT_H
#define FOYERHOTSPOT_H


#include "posobject.h"
#include "objectfactory.h"

class cFoyerHotSpot;

// The owner of the hot spots (gTheGameManager.m_pFoyerManager) is foyer.h's cFoyerManager.


// Spherical trigger area in the foyer. The description's rotation fields hold the radius and
// the hot spot index.
// SIZE 0x6c
// VTABLE: LEGORACERS2 0x530fc4
class cFoyerHotSpot : public cPositionalObj {
public:
	cFoyerHotSpot(sObjectDesc* p_desc)
		: cPositionalObj(p_desc, p_desc->m_placement.m_pos), m_radiusSq(FUN_inline_Square(p_desc->m_placement.m_rot.V.m_x)),
		  m_index(*(int*) &p_desc->m_placement.m_rot.V.m_y)
	{
	}

	static float FUN_inline_Square(float p_x) { return p_x * p_x; }

	void InitialiseObject();
	// FUNCTION: LEGORACERS2 0x403910 FOLDED
	int ReInitialisable() { return 0; } // VTable0x14
	void ShutDownObject();
	// FUNCTION: LEGORACERS2 0x42d260 FOLDED
	int GetObjectSize() { return sizeof(*this); } // 0x42d260 (shared with another 0x6c-byte class)

	int CheckObjectActivation(const Vector& p_pos) const;

	float m_radiusSq; // 0x64
	int m_index;      // 0x68
};

// VTABLE: LEGORACERS2 0x530fb4
class cRegisterFoyerHotSpot : public cObjectFactory {
public:
	cRegisterFoyerHotSpot(const char* p_name) : cObjectFactory(p_name) {}

	// FUNCTION: LEGORACERS2 0x43c280
	cObject* MakeGameObj(int p_unused, void* p_desc) { return new cFoyerHotSpot((sObjectDesc*) p_desc); }
};

#endif // FOYERHOTSPOT_H
