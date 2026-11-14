// Part of the compilation unit 0x4e6690 - 0x4e705f: the maths.h 2 pi initialiser (0x4e6690 /
// 0x4e66a0, compiler-generated), a global object of category 14 (vtable 0x536c50, 0x665c bytes,
// 0x80 0xcc-byte entries; its dynamic initialiser 0x4e66b0 / 0x4e66c0, size function 0x4e6730,
// scalar deleting destructor 0x4e6740 and atexit destructor 0x4e6780 / 0x4e6790), the
// per-frame movement update 0x4e67c0 and the contact resolution 0x4e6ad0. Not decompiled yet:
// 0x4e66b0 - 0x4e67c0 and 0x4e6ad0 (stubs).
#include "collisionupdate.h"

#include "maths.h"

extern int g_collidableCount;
extern int g_physicalCount;
extern cObject** g_physicalList;
extern cObject** g_collidableList;

// FUNCTION: LEGORACERS2 0x4e6a00
void cObjectList::FUN_004e6a00()
{
	unsigned int count = g_physicalCount;
	cObject** list = g_physicalList;

	for (unsigned int i = 0; i < count; i++, list++) {
		if ((*list)->m_unk0x54) {
			(*list)->m_unk0x54->VTable0x40();
		}
	}
}

// FUNCTION: LEGORACERS2 0x4e6a30
void cObject::FUN_004e6a30()
{
	cUnk0x54CollisionView* unk = (cUnk0x54CollisionView*) m_unk0x54;
	int handle;

	if (unk->m_unk0x0c.m_bit0) {
		handle = -2;
	}
	else if (unk->VTable0x00(0) && FUN_inline_ObjectFrozen(&unk->m_owner->m_flags)) {
		handle = -1;
	}
	else {
		handle = unk->VTable0x04();
	}

	unk->m_body->FUN_004d7ff0((const sVec3*) unk->VTable0x14(), (const sMatrix33*) unk->VTable0x18(), &handle);
}

// FUNCTION: LEGORACERS2 0x4e6aa0
void FUN_004e6aa0()
{
	cObject** end = g_collidableList + g_collidableCount;

	for (cObject** it = g_collidableList; it != end; it++) {
		(*it)->FUN_004e6a30();
	}
}
