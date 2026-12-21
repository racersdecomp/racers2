#ifndef POSOBJECT_H
#define POSOBJECT_H

#include "Engine/Objects/Object Control.h"

// Game object that only has a position (base of cRaceStartPos, cFoyerStartPos, cFoyerHotSpot and the
// class registered at 0x42d1c0). Everything is inline: the constructor is inlined into each
// subclass's factory create function (0x40ecb0, 0x42d1e0, 0x43a200, 0x43c280), and the vtable at
// 0x52f848 is the copy the linker kept. The name is a guess.
// SIZE 0x64
// VTABLE: LEGORACERS2 0x52f848
class cPositionalObj : public cObject {
public:
	// The head plus the position from the subclass's own description (UNSURE-SIG: PS2 inlines this ctor; op169).
	cPositionalObj(sInitCObject* p_desc, const Vector& p_pos) : cObject(tGeneral, p_desc, 0), m_Pos(p_pos) {}

	// Returns sizeof(*this); every subclass overrides it (0x40ed40 here).
	// FUNCTION: LEGORACERS2 0x40ed40
	virtual int GetObjectSize() { return sizeof(*this); }

	Vector m_Pos; // 0x58
};

#endif // POSOBJECT_H
