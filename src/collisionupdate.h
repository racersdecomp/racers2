#ifndef COLLISIONUPDATE_H
#define COLLISIONUPDATE_H

#include "collision.h"
#include "objectlist.h"

// Object movement / collision update (0x4e6690 - 0x4e705f). Only part of the unit is decompiled.

// Flags 2 / 0x10 of cObject::m_flags, as tested here and in 0x4e67c0 (an inline cObject accessor
// in the original, judging by the address arithmetic).
inline unsigned int FUN_inline_ObjectFrozen(const cObjectControl* p_flags)
{
	return ((p_flags->FUN_inline_Bits() >> 3) & 2) | (p_flags->FUN_inline_Bits() & 2);
}

// How this unit uses cObject::m_unk0x54 (cAtomPhysics in stubs.h declares these slots as void and
// m_unk0x08 as int).
class cUnk0x54CollisionView {
public:
	virtual int IsMobile(int p_a);
	virtual int GetPhysicsGroup();
	virtual void CanBePutToSleep();
	virtual void GetSurfacePropsAtPos();
	virtual void CollisionEffectCallBack();
	virtual int GetPos();
	virtual int GetMatrix();

	cObject* m_owner;           // 0x04
	cCollisionObject* m_body;       // 0x08
	sUnk0x54Flags m_unk0x0c;    // 0x0c
};


#endif // COLLISIONUPDATE_H
