// Part of the compilation unit 0x4e6690 - 0x4e705f: the maths.h 2 pi initialiser (0x4e6690 /
// 0x4e66a0, compiler-generated), the global constraint list g_forceList (vtable 0x536c50, 0x665c
// bytes, 0x80 0xcc-byte entries; its dynamic initialiser 0x4e66b0 / 0x4e66c0, size function
// 0x4e6730, scalar deleting destructor 0x4e6740 and atexit destructor 0x4e6780 / 0x4e6790), the
// per-frame movement update 0x4e67c0 and the contact resolution 0x4e6ad0.
#include "speedconv.h"
#include "collisionupdate.h"
#include "mathmacros.h"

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
cContactForceController g_forceList;

// FUNCTION: LEGORACERS2 0x4e67c0
void cObjectList::MoveAllObjects(float p_time)
{
	if (m_unk0x04) {
		return;
	}

	((cAIManager*) &g_unk0x67a090)->FUN_00489970((void*) FUN_inline_GetFrameTimer()->m_ticks, 10);
	g_unk0x549bb8++;
	float t = p_time; // match-only: the original copies the time step through the FPU (fld / fstp)
	g_unk0x5790d4 = t;
	FUN_004e6aa0();
	int count = RespondToCollisions((scCollisionManager**) &p_time);
	g_forceList.ClearAll();
	g_forceList.AddContacts((sContact*) *(int*) &p_time, count);

	int i;
	for (i = 0; i < g_physicalCount; i++) {
		cObject* object = g_physicalList[i];
		if (!FUN_inline_ObjectFrozen(&object->m_flags)) {
			cMobilePhysics* body = (cMobilePhysics*) object->m_unk0x54;
			if (body && body->VTable0x00(0)) {
				if (body->m_unk0xa1) {
					unsigned int* flags = &body->m_owner->m_flags;
					if ((*flags & 2) != 2) {
						*flags |= 2;
					}
					body->m_unk0xa1 = 0;
				}
				if (FUN_inline_ObjectFrozen(&object->m_flags)) {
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
	}

	for (i = g_physicalCount - 1; i >= 0; i--) {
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

// Fills a body record for the impulse solver.
// FUNCTION: LEGORACERS2 0x4e6a00
void cObjectList::StoreOldPQ()
{
	unsigned int count = g_physicalCount;
	cObject** list = g_physicalList;

	for (unsigned int i = 0; i < count; i++, list++) {
		if ((*list)->m_unk0x54) {
			(*list)->m_unk0x54->FUN_0042f190();
		}
	}
}

// FUNCTION: LEGORACERS2 0x4e6a30
void cObject::UpdateCollObjectPosition()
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

	unk->m_body->FUN_004d7ff0((const Vector*) unk->VTable0x14(), (const Matrix*) unk->VTable0x18(), &handle);
}

// FUNCTION: LEGORACERS2 0x4e6aa0
void cObjectList::FUN_004e6aa0()
{
	cObject** end = g_collidableList + g_collidableCount;

	for (cObject** it = g_collidableList; it != end; it++) {
		(*it)->UpdateCollObjectPosition();
	}
}

inline void FUN_inline_BodyRecord(sUnk0x4fc050Body* p_r, Vector* p_lin, Vector* p_ang, float p_invMass, Matrix* p_inertia, float p_k)
{
	p_r->m_unk0x00 = (int) p_lin;
	p_r->m_unk0x04 = (int) p_ang;
	p_r->m_unk0x08 = p_invMass;
	p_r->m_unk0x0c = p_inertia;
	p_r->m_unk0x10 = p_k;
}

// add-scaled triple: p_v += p_n * p_s
static inline void FUN_inline_AddScaled(Vector& p_v, const Vector& p_n, float p_s)
{
	p_v.m_x = p_s * p_n.m_x + p_v.m_x;
	p_v.m_y = p_s * p_n.m_y + p_v.m_y;
	p_v.m_z = p_s * p_n.m_z + p_v.m_z;
}

static inline void FUN_inline_ClearBit2(unsigned int& p_flags)
{
	if (p_flags & 2) {
		p_flags &= ~2;
	}
}

// FUNCTION: LEGORACERS2 0x4e6ad0
int cObjectList::RespondToCollisions(scCollisionManager** p_out)
{
	ciCollisionSystem* sys = pCollisionSystem;
	if (!sys) {
		return 0;
	}

	int count = sys->FindCollision(p_out);
	sContact* contacts = (sContact*) *p_out;
	int i;
	sContact* c;
	// match-only X16 user-id pad (X87-DOT-AFTER-CROSS family, x16a): five dead locals = +5 user ids for every
	// later symbol (no temps, no code). The first Cross expansion's p_a becomes id&7 = 7, so a.x (key field 7)
	// leads b.z / b.y (temp field 6) in its y/z products as in the original. Missing habit: about 5 more (or 3
	// fewer, mod 8) user symbols between `contacts` and the first Cross in the original's text.
	int pad0 = 0, pad1 = 0, pad2 = 0, pad3 = 0, pad4 = 0;

	if (count > 0) {
		for (i = count; i != 0; i--, contacts++) {
			c = contacts;
			cMobilePhysics* a = (cMobilePhysics*) c->m_shapeA;
			cMobilePhysics* b = (cMobilePhysics*) c->m_shapeB;
			if (!a->VTable0x00(1)) {
				c->SwapObjects(0, a, b);
				b = a;
				a = (cMobilePhysics*) c->m_shapeA;
			}
			c->m_unk0x3c = *a->GetPos();
			Vector* pos = b->GetPos();
			// rt6: three separate stages as in the original (the plain statements were forwarded into one
			// regrouped sum: race culprit, 1-ulp player rotation at race frame 30)
			c->m_unk0x3c -= *pos;
			c->m_unk0x3c += c->m_unk0x00;
			FUN_inline_AddScaled(c->m_unk0x3c, c->m_unk0x0c, c->m_unk0x24);
		}
	}

	unsigned int pass;
	for (pass = 0; pass < 2; pass++) {
		int changed = 0;
		contacts = (sContact*) *p_out;
		if (count <= 0) {
			break;
		}

		for (i = count; i != 0; i--, contacts++) {
			c = contacts;
			cMobilePhysics* a = (cMobilePhysics*) c->m_shapeA;
			cMobilePhysics* b = (cMobilePhysics*) c->m_shapeB;

			// velocity of the contact point on a, minus that on b
			// match-only X16 temp-id lever (x16a): `contacts->` (not `c->`) in the +=, the second Cross argument
			// and the three subtractions. Each spelling adds a value-numbering temp in the walk and removes one
			// late (strength-reduced) temp, which moves the second Cross's a.y / a.z temps to key fields 0 / 6
			// and keeps the late c-based group at 6: both Cross product orders and the dot order then match.
			c->m_unk0x30.FUN_inline_Cross(a->m_unk0xcc, c->m_unk0x00);
			contacts->m_unk0x30 += a->m_unk0xc0;
			if (b->VTable0x00(0)) {
				Vector vb;
				vb.FUN_inline_Cross(b->m_unk0xcc, contacts->m_unk0x3c);
				vb.m_x = vb.m_x + b->m_unk0xc0.m_x;
				vb.m_y = vb.m_y + b->m_unk0xc0.m_y;
				vb.m_z = vb.m_z + b->m_unk0xc0.m_z;
				contacts->m_unk0x30.m_x = contacts->m_unk0x30.m_x - vb.m_x;
				contacts->m_unk0x30.m_y = contacts->m_unk0x30.m_y - vb.m_y;
				contacts->m_unk0x30.m_z = contacts->m_unk0x30.m_z - vb.m_z;
			}

			float approach = (c->m_unk0x0c.m_x * c->m_unk0x30.m_x + c->m_unk0x0c.m_y * c->m_unk0x30.m_y)
				+ c->m_unk0x0c.m_z * c->m_unk0x30.m_z;
			if (approach <= g_unk0x5368dc * -0.5f) {
				c->m_unk0x48 = 1;
				a->m_unk0x0c &= ~2;
				b->m_unk0x0c &= ~2;
			}
			else if (approach >= g_unk0x5368dc) {
				c->m_unk0x48 = 0x10;
			}
			else {
				c->m_unk0x48 = 2;
			}

			int veto = 0;
			if (a->VTable0x34(c)) {
				veto = 1;
			}
			if (b->VTable0x34(c)) {
				veto = 1;
			}
			if (veto) {
				c->m_unk0x48 &= 0x40;
			}
			else {
				a->CollisionEffectCallBack((int) c);
				b->CollisionEffectCallBack((int) c);
				if (c->m_unk0x48 == 1) {
					sUnk0x4fc050Body bodyA;
					sUnk0x4fc050Body bodyB;
					sUnk0x4fc050Body bodyC;
					changed = 1;
					FUN_inline_BodyRecord(&bodyA, &a->m_unk0xa8, &a->m_unk0xb4, a->m_unk0x124, &a->m_unk0xd8, a->m_unk0x54);
					if (b->VTable0x00(0)) {
						if (b->VTable0x00(1)) {
							FUN_004fc580((cUnk0x4fc580Body*) a, (cUnk0x4fc580Body*) b, (sUnk0x4fc580Contact*) c);
							FUN_inline_BodyRecord(&bodyB, &b->m_unk0xa8, &b->m_unk0xb4, b->m_unk0x124, &b->m_unk0xd8, b->m_unk0x54);
							FUN_004fc1f0(&bodyA, &bodyB, (sUnk0x4fc050Contact*) c);
							a->Body0x3c((int) c, (int) &bodyA);
							b->Body0x3c((int) c, (int) &bodyB);
							b->m_unk0xa8 += bodyB.m_unk0x14;
							b->m_unk0xb4.m_x = bodyB.m_unk0x20.m_x + b->m_unk0xb4.m_x;
							b->m_unk0xb4.m_y = bodyB.m_unk0x20.m_y + b->m_unk0xb4.m_y;
							b->m_unk0xb4.m_z = bodyB.m_unk0x20.m_z + b->m_unk0xb4.m_z;
							b->UpdateVelAndw();
						}
						else {
							FUN_004fc680((cUnk0x4fc580Body*) a, (sUnk0x4fc580Contact*) c);
							FUN_inline_BodyRecord(&bodyC, &b->m_unk0xa8, &b->m_unk0xb4, b->m_unk0x124, &b->m_unk0xd8, b->m_unk0x54);
							FUN_004fc1f0(&bodyA, &bodyC, (sUnk0x4fc050Contact*) c);
							a->Body0x3c((int) c, (int) &bodyA);
							b->Body0x3c((int) c, (int) &bodyC);
						}
					}
					else {
						FUN_004fc680((cUnk0x4fc580Body*) a, (sUnk0x4fc580Contact*) c);
						// match-only DOUBLE-PAREN: macro guess (FSCALE_ASSIGN: parenthesized factor, dp1 98.04 -> 98.53;
						// plain `*=` / `k * x` 98.04, two layers 96.58)
						FSCALE_ASSIGN(bodyA.m_unk0x10, b->m_unk0x54);
						FUN_004fc050(&bodyA, (sUnk0x4fc050Contact*) c);
						a->Body0x3c((int) c, (int) &bodyA);
					}

					a->m_unk0xa8.m_x = bodyA.m_unk0x14.m_x + a->m_unk0xa8.m_x;
					a->m_unk0xa8.m_y = bodyA.m_unk0x14.m_y + a->m_unk0xa8.m_y;
					a->m_unk0xa8.m_z = bodyA.m_unk0x14.m_z + a->m_unk0xa8.m_z;
					a->m_unk0xb4.m_x = bodyA.m_unk0x20.m_x + a->m_unk0xb4.m_x;
					a->m_unk0xb4.m_y = bodyA.m_unk0x20.m_y + a->m_unk0xb4.m_y;
					a->m_unk0xb4.m_z = bodyA.m_unk0x20.m_z + a->m_unk0xb4.m_z;
					a->UpdateVelAndw();

					FUN_inline_ClearBit2(a->m_owner->m_flags);
					FUN_inline_ClearBit2(b->m_owner->m_flags);
				}
			}
		}

		if (!changed) {
			break;
		}
	}

	return count;
}
