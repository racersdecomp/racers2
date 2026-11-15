// Part of the compilation unit 0x4e6690 - 0x4e705f: the maths.h 2 pi initialiser (0x4e6690 /
// 0x4e66a0, compiler-generated), the global constraint list g_forceList (vtable 0x536c50, 0x665c
// bytes, 0x80 0xcc-byte entries; its dynamic initialiser 0x4e66b0 / 0x4e66c0, size function
// 0x4e6730, scalar deleting destructor 0x4e6740 and atexit destructor 0x4e6780 / 0x4e6790), the
// per-frame movement update 0x4e67c0 and the contact resolution 0x4e6ad0.
#include "collisionupdate.h"

#include "maths.h"

#include "aisupervisor.h"
#include "contactresponse.h"
#include "forcespring.h"
#include "generalmobile.h"
#include "mobilebody.h"

extern int g_collidableCount;
extern int g_physicalCount;
extern cObject** g_physicalList;
extern cObject** g_collidableList;
extern cUnk0x67a090 g_unk0x67a090;
// GLOBAL: LEGORACERS2 0x549bb8
unsigned int g_unk0x549bb8 = 0x40000000; // frame counter
extern float g_unk0x5790d4;        // frame time step
extern const float g_unk0x5368dc;  // 0.3 (wheel.cpp)

// GLOBAL: LEGORACERS2 0x67dd40
cForceList g_forceList;

// FUNCTION: LEGORACERS2 0x4e66c0
cForceList::cForceList()
	: cObject(14, 0, 0)
{
	m_count = 0;
}

// FUNCTION: LEGORACERS2 0x4e6730
int cForceList::VTable0x50()
{
	return sizeof(cForceList);
}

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

// FUNCTION: LEGORACERS2 0x4e67c0
void cObjectList::FUN_004e67c0(float p_time)
{
	if (m_unk0x04) {
		return;
	}

	((cAIManager*) &g_unk0x67a090)->FUN_00489970((void*) FUN_inline_GetFrameTimer()->m_ticks, 10);
	g_unk0x549bb8++;
	g_unk0x5790d4 = p_time;
	FUN_004e6aa0();
	int count = FUN_004e6ad0((cContactBuffer**) &p_time);
	g_forceList.FUN_004fbe50();
	g_forceList.FUN_004fbe60((sContact*) *(int*) &p_time, count);

	int i;
	int n = g_physicalCount;
	for (i = 0; i < n; i++) {
		cObject* object = g_physicalList[i];
		if (!FUN_inline_ObjectFrozen(&object->m_flags)) {
			cMobileBody* body = (cMobileBody*) object->m_unk0x54;
			if (body && body->VTable0x00(0)) {
				if (body->m_unk0xa1) {
					unsigned int* flags = &body->m_owner->m_flags;
					if ((*flags & 2) != 2) {
						*flags |= 2;
					}
					body->m_unk0xa1 = 0;
				}
				if (FUN_inline_ObjectFrozen(&object->m_flags)) {
					n = g_physicalCount;
					continue;
				}
				if (body->m_unk0xa0) {
					unsigned int* flags = &body->m_owner->m_flags;
					if (*flags & 2) {
						*flags &= ~2;
					}
					body->m_unk0xa0 = 0;
				}
			}
			object->VTable0x24();
		}
		n = g_physicalCount;
	}

	for (i = n - 1; i >= 0; i--) {
		cObject* object = g_physicalList[i];
		if (object->VTable0x38() == 1) {
			break;
		}
		if (!FUN_inline_ObjectFrozen(&object->m_flags)) {
			object->VTable0x20();
		}
	}

	int saved = i;
	int pass = 4;
	do {
		for (i = saved; i >= 0; i--) {
			cObject* object = g_physicalList[i];
			if (object->VTable0x38() != 1) {
				break;
			}
			if (!FUN_inline_ObjectFrozen(&object->m_flags)) {
				object->VTable0x20();
			}
		}
		pass--;
	} while (pass);

	for (; i >= 0; i--) {
		cObject* object = g_physicalList[i];
		if (!FUN_inline_ObjectFrozen(&object->m_flags)) {
			object->VTable0x20();
		}
	}

	((cAIManager*) &g_unk0x67a090)->FUN_00489970((void*) FUN_inline_GetFrameTimer()->m_ticks, 0x14);
}

// FUNCTION: LEGORACERS2 0x4e6ad0
int cObjectList::FUN_004e6ad0(cContactBuffer** p_out)
{
	if (!g_unk0x679e34) {
		return 0;
	}

	int count = g_unk0x679e34->VTable0x04(p_out);
	sContact* contacts = (sContact*) *p_out;
	int i;
	sContact* c;

	if (count > 0) {
		c = contacts;
		for (i = count; i != 0; i--, c++) {
			cMobileBody* a = (cMobileBody*) c->m_shapeA;
			cMobileBody* b = (cMobileBody*) c->m_shapeB;
			if (!a->VTable0x00(1)) {
				c->FUN_004b96f0(0, a, b);
				b = a;
				a = (cMobileBody*) c->m_shapeA;
			}
			sVec3* pos = a->GetPos();
			c->m_unk0x3c.m_x = pos->m_x;
			c->m_unk0x3c.m_y = pos->m_y;
			c->m_unk0x3c.m_z = pos->m_z;
			pos = b->GetPos();
			c->m_unk0x3c.m_x = c->m_unk0x3c.m_x - pos->m_x;
			c->m_unk0x3c.m_y = c->m_unk0x3c.m_y - pos->m_y;
			c->m_unk0x3c.m_z = c->m_unk0x3c.m_z - pos->m_z;
			c->m_unk0x3c.m_x = c->m_unk0x00.m_x + c->m_unk0x3c.m_x;
			c->m_unk0x3c.m_y = c->m_unk0x00.m_y + c->m_unk0x3c.m_y;
			c->m_unk0x3c.m_z = c->m_unk0x00.m_z + c->m_unk0x3c.m_z;
			float depth = c->m_unk0x24;
			c->m_unk0x3c.m_x = depth * c->m_unk0x0c.m_x + c->m_unk0x3c.m_x;
			c->m_unk0x3c.m_y = depth * c->m_unk0x0c.m_y + c->m_unk0x3c.m_y;
			c->m_unk0x3c.m_z = depth * c->m_unk0x0c.m_z + c->m_unk0x3c.m_z;
		}
	}

	int pass = 0;
	do {
		int changed = 0;
		contacts = (sContact*) *p_out;
		if (count <= 0) {
			return count;
		}

		c = contacts;
		for (i = count; i != 0; i--, c++) {
			cMobileBody* a = (cMobileBody*) c->m_shapeA;
			cMobileBody* b = (cMobileBody*) c->m_shapeB;

			// velocity of the contact point on a, minus that on b
			c->m_unk0x30.FUN_inline_Cross(a->m_unk0xcc, c->m_unk0x00);
			c->m_unk0x30.m_x = c->m_unk0x30.m_x + a->m_unk0xc0.m_x;
			c->m_unk0x30.m_y = c->m_unk0x30.m_y + a->m_unk0xc0.m_y;
			c->m_unk0x30.m_z = c->m_unk0x30.m_z + a->m_unk0xc0.m_z;
			if (b->VTable0x00(0)) {
				sVec3 vb;
				vb.FUN_inline_Cross(b->m_unk0xcc, c->m_unk0x3c);
				vb.m_x = vb.m_x + b->m_unk0xc0.m_x;
				vb.m_y = vb.m_y + b->m_unk0xc0.m_y;
				vb.m_z = vb.m_z + b->m_unk0xc0.m_z;
				c->m_unk0x30.m_x = c->m_unk0x30.m_x - vb.m_x;
				c->m_unk0x30.m_y = c->m_unk0x30.m_y - vb.m_y;
				c->m_unk0x30.m_z = c->m_unk0x30.m_z - vb.m_z;
			}

			float approach = c->m_unk0x0c.m_x * c->m_unk0x30.m_x + c->m_unk0x0c.m_y * c->m_unk0x30.m_y
				+ c->m_unk0x0c.m_z * c->m_unk0x30.m_z;
			if (g_unk0x5368dc * -0.5f < approach) {
				if (approach < g_unk0x5368dc) {
					c->m_unk0x48 = 2;
				}
				else {
					c->m_unk0x48 = 0x10;
				}
			}
			else {
				c->m_unk0x48 = 1;
				a->m_unk0x0c &= ~2;
				b->m_unk0x0c &= ~2;
			}

			int veto = 0;
			if (a->VTable0x34(c)) {
				veto = 1;
			}
			if (b->VTable0x34(c) || veto) {
				c->m_unk0x48 &= 0x40;
			}
			else {
				a->VTable0x10((int) c);
				b->VTable0x10((int) c);
				if (c->m_unk0x48 == 1) {
					sUnk0x4fc050Body bodyA;
					sUnk0x4fc050Body bodyB;
					changed = 1;
					bodyA.m_unk0x00 = (int) &a->m_unk0xa8;
					bodyA.m_unk0x04 = (int) &a->m_unk0xb4;
					bodyA.m_unk0x08 = a->m_unk0x124;
					bodyA.m_unk0x0c = &a->m_unk0xd8;
					bodyA.m_unk0x10 = a->m_unk0x54;
					if (!b->VTable0x00(0)) {
						FUN_004fc680((cUnk0x4fc580Body*) a, (sUnk0x4fc580Contact*) c);
						bodyA.m_unk0x10 = b->m_unk0x54 * bodyA.m_unk0x10;
						FUN_004fc050(&bodyA, (sUnk0x4fc050Contact*) c);
						a->Body0x3c((int) c, (int) &bodyA);
					}
					else {
						bodyB.m_unk0x00 = (int) &b->m_unk0xa8;
						bodyB.m_unk0x04 = (int) &b->m_unk0xb4;
						bodyB.m_unk0x08 = b->m_unk0x124;
						bodyB.m_unk0x0c = &b->m_unk0xd8;
						bodyB.m_unk0x10 = b->m_unk0x54;
						if (b->VTable0x00(1)) {
							FUN_004fc580((cUnk0x4fc580Body*) a, (cUnk0x4fc580Body*) b, (sUnk0x4fc580Contact*) c);
							FUN_004fc1f0(&bodyA, &bodyB, (sUnk0x4fc050Contact*) c);
							a->Body0x3c((int) c, (int) &bodyA);
							b->Body0x3c((int) c, (int) &bodyB);
							b->m_unk0xa8.m_x = bodyB.m_unk0x14.m_x + b->m_unk0xa8.m_x;
							b->m_unk0xa8.m_y = bodyB.m_unk0x14.m_y + b->m_unk0xa8.m_y;
							b->m_unk0xa8.m_z = bodyB.m_unk0x14.m_z + b->m_unk0xa8.m_z;
							b->m_unk0xb4.m_x = bodyB.m_unk0x20.m_x + b->m_unk0xb4.m_x;
							b->m_unk0xb4.m_y = bodyB.m_unk0x20.m_y + b->m_unk0xb4.m_y;
							b->m_unk0xb4.m_z = bodyB.m_unk0x20.m_z + b->m_unk0xb4.m_z;
							b->FUN_004a64c0();
						}
						else {
							FUN_004fc680((cUnk0x4fc580Body*) a, (sUnk0x4fc580Contact*) c);
							FUN_004fc1f0(&bodyA, &bodyB, (sUnk0x4fc050Contact*) c);
							a->Body0x3c((int) c, (int) &bodyA);
							b->Body0x3c((int) c, (int) &bodyB);
						}
					}

					a->m_unk0xa8.m_x = bodyA.m_unk0x14.m_x + a->m_unk0xa8.m_x;
					a->m_unk0xa8.m_y = bodyA.m_unk0x14.m_y + a->m_unk0xa8.m_y;
					a->m_unk0xa8.m_z = bodyA.m_unk0x14.m_z + a->m_unk0xa8.m_z;
					a->m_unk0xb4.m_x = bodyA.m_unk0x20.m_x + a->m_unk0xb4.m_x;
					a->m_unk0xb4.m_y = bodyA.m_unk0x20.m_y + a->m_unk0xb4.m_y;
					a->m_unk0xb4.m_z = bodyA.m_unk0x20.m_z + a->m_unk0xb4.m_z;
					a->FUN_004a64c0();

					unsigned int* flags = &a->m_owner->m_flags;
					if (*flags & 2) {
						*flags &= ~2;
					}
					flags = &b->m_owner->m_flags;
					if (*flags & 2) {
						*flags &= ~2;
					}
				}
			}
		}

		if (!changed) {
			return count;
		}
		pass++;
	} while (pass < 2);

	return count;
}
