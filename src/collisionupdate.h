#ifndef COLLISIONUPDATE_H
#define COLLISIONUPDATE_H

#include "collision.h"
#include "objectlist.h"

// Object movement / collision update (0x4e6690 - 0x4e705f). Only part of the unit is decompiled.

// Flags 2 / 0x10 of cObject::m_flags, as tested here and in 0x4e67c0 (an inline cObject accessor
// in the original, judging by the address arithmetic).
inline unsigned int FUN_inline_ObjectFrozen(const unsigned int* p_flags)
{
	return ((*p_flags >> 3) & 2) | (*p_flags & 2);
}

// How this unit uses cObject::m_unk0x54 (cUnk0x54 in stubs.h declares these slots as void and
// m_unk0x08 as int).
class cUnk0x54CollisionView {
public:
	virtual int VTable0x00(int p_a);
	virtual int VTable0x04();
	virtual void VTable0x08();
	virtual void VTable0x0c();
	virtual void VTable0x10();
	virtual int VTable0x14();
	virtual int VTable0x18();

	cObject* m_owner;           // 0x04
	cUnk0x4d7eb0* m_body;       // 0x08
	sUnk0x54Flags m_unk0x0c;    // 0x0c
};

void FUN_004e6aa0(); // update the collision bodies of the collidable objects

#endif // COLLISIONUPDATE_H
