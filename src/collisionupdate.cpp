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
#include "objflags.h"

extern cUnk0x67a090 gTheReplayChecker;

// GLOBAL: LEGORACERS2 0x67dd40
cContactForceController g_forceList;

// FUNCTION: LEGORACERS2 0x4e67c0
void cObjectList::MoveAllObjects(float p_time)
{
	if (m_unk0x04) {
		return;
	}

	gTheReplayChecker.DoMobileReplayCheck(FUN_inline_GetFrameTimer()->m_ticks, 10);
	cAtomPhysics::UniqueFrameID++;
	// The step goes through a local: the original loads and stores it on the x87 stack.
	float step = p_time;
	cMobilePhysics::DeltaTime = step;
	FUN_004e6aa0();
	{
		// Its own block: the original keeps `contacts` in the dead parameter's stack slot.
		scCollisionManager* contacts;
		int count = RespondToCollisions(contacts);
		g_forceList.ClearAll();
		g_forceList.AddContacts((sContact*) contacts, count);
	}

	int i;
	for (i = 0; i < NumPhysicalObjects; i++) {
		cObject* object = MainpPhysicalList[i];
		if (!FUN_inline_ObjectFrozen(&object->m_flags)) {
			cMobilePhysics* body = (cMobilePhysics*) object->m_pPhysicsObject;
			if (body && body->IsMobile(0)) {
				if (body->m_delayedSleep) {
					cObjectControl* flags = &body->m_owner->m_flags;
					if ((flags->FUN_inline_Bits() & 2) != 2) {
						flags->FUN_inline_Or(2);
					}
					body->m_delayedSleep = 0;
				}
				if (FUN_inline_ObjectFrozen(&object->m_flags)) {
					continue;
				}
				if (body->m_delayedWakeup) {
					cObjectControl* flags = &body->m_owner->m_flags;
					if (flags->FUN_inline_Bits() & 2) {
						flags->FUN_inline_SetMask(~2, 0);
					}
					body->m_delayedWakeup = 0;
				}
			}
			object->PreparePhysics();
		}
	}

	for (i = NumPhysicalObjects - 1; i >= 0; i--) {
		cObject* object = MainpPhysicalList[i];
		if (object->GetSpecialType() == 1) {
			break;
		}
		if (!FUN_inline_ObjectFrozen(&object->m_flags)) {
			object->UpdatePhysics();
		}
	}

	int saved = i;
	int pass = 4;
	do {
		for (i = saved; i >= 0; i--) {
			cObject* object = MainpPhysicalList[i];
			if (object->GetSpecialType() != 1) {
				break;
			}
			if (!FUN_inline_ObjectFrozen(&object->m_flags)) {
				object->UpdatePhysics();
			}
		}
		pass--;
	} while (pass);

	for (; i >= 0; i--) {
		cObject* object = MainpPhysicalList[i];
		if (!FUN_inline_ObjectFrozen(&object->m_flags)) {
			object->UpdatePhysics();
		}
	}

	gTheReplayChecker.DoMobileReplayCheck(FUN_inline_GetFrameTimer()->m_ticks, 0x14);
}

// Fills a body record for the impulse solver.
// FUNCTION: LEGORACERS2 0x4e6a00
void cObjectList::StoreOldPQ()
{
	unsigned int count = NumPhysicalObjects;
	cObject** list = MainpPhysicalList;

	for (unsigned int i = 0; i < count; i++, list++) {
		if ((*list)->m_pPhysicsObject) {
			(*list)->m_pPhysicsObject->StoreOldPQ();
		}
	}
}

// FUNCTION: LEGORACERS2 0x4e6a30
void cObject::UpdateCollObjectPosition()
{
	cUnk0x54CollisionView* unk = (cUnk0x54CollisionView*) m_pPhysicsObject;
	int handle;

	if (unk->m_unk0x0c.m_bit0) {
		handle = -2;
	}
	else if (unk->IsMobile(0) && FUN_inline_ObjectFrozen(&unk->m_owner->m_flags)) {
		handle = -1;
	}
	else {
		handle = unk->GetPhysicsGroup();
	}

	unk->m_body->Update(*(const Vector*) unk->GetPos(), *(const Matrix*) unk->GetMatrix(), handle);
}

// FUNCTION: LEGORACERS2 0x4e6aa0
void cObjectList::FUN_004e6aa0()
{
	cObject** end = MainpCollidableList + NumCollidableObjects;

	for (cObject** it = MainpCollidableList; it != end; it++) {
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


// FUNCTION: LEGORACERS2 0x4e6ad0
int cObjectList::RespondToCollisions(scCollisionManager*& p_out)
{
	if (!pCollisionSystem) {
		return 0;
	}

	int count = pCollisionSystem->FindCollision(p_out);
	sContact* contacts = (sContact*) *&p_out;
	int i;
	if (count > 0) {
		for (i = count; i != 0; i--, contacts++) {
			sContact* c = contacts;
			cMobilePhysics* a = (cMobilePhysics*) c->m_shapeA;
			cMobilePhysics* b = (cMobilePhysics*) c->m_shapeB;
			if (!a->IsMobile(1)) {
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
			c->m_unk0x3c.AddScaled(c->m_unk0x0c, c->m_unk0x24);
		}
	}

	unsigned int pass;
	for (pass = 0; pass < 2; pass++) {
		int changed = 0;
		contacts = (sContact*) *&p_out;
		if (count <= 0) {
			break;
		}

		for (i = count; i != 0; i--, contacts++) {
			sContact* c = contacts;
			cMobilePhysics* a = (cMobilePhysics*) c->m_shapeA;
			cMobilePhysics* b = (cMobilePhysics*) c->m_shapeB;

			// velocity of the contact point on a, minus that on b
			c->m_unk0x30.FUN_inline_Cross(a->m_w, c->m_unk0x00);
			c->m_unk0x30 += a->GetVel();
			if (b->IsMobile(0)) {
				Vector vb;
				vb.FUN_inline_Cross(b->m_w, c->m_unk0x3c);
				vb += b->GetVel();
				c->m_unk0x30 -= vb;
			}

			float approach = c->m_unk0x30.Dot(c->m_unk0x0c);
			if (approach <= cPassiveForceObject::m_MaxContactNormalSpeed * -0.5f) {
				c->m_unk0x48 = 1;
				a->m_unk0x0c &= ~2;
				b->m_unk0x0c &= ~2;
			}
			else if (approach >= cPassiveForceObject::m_MaxContactNormalSpeed) {
				c->m_unk0x48 = 0x10;
			}
			else {
				c->m_unk0x48 = 2;
			}

			int veto = 0;
			if (a->PreventCollisionImpulse(c)) {
				veto = 1;
			}
			if (b->PreventCollisionImpulse(c)) {
				veto = 1;
			}
			if (veto) {
				c->m_unk0x48 &= 0x40;
			}
			else {
				a->CollisionEffectCallBack(c);
				b->CollisionEffectCallBack(c);
				if (c->m_unk0x48 == 1) {
					sUnk0x4fc050Body bodyA;
					sUnk0x4fc050Body bodyB;
					sUnk0x4fc050Body bodyC;
					changed = 1;
					FUN_inline_BodyRecord(&bodyA, &a->m_p, &a->m_l, a->m_invMass, &a->m_invI, a->m_coR);
					if (b->IsMobile(0)) {
						if (b->IsMobile(1)) {
							FUN_004fc580((cUnk0x4fc580Body*) a, (cUnk0x4fc580Body*) b, (sUnk0x4fc580Contact*) c);
							FUN_inline_BodyRecord(&bodyB, &b->m_p, &b->m_l, b->m_invMass, &b->m_invI, b->m_coR);
							FUN_004fc1f0(&bodyA, &bodyB, (sUnk0x4fc050Contact*) c);
							a->CollisionCallBack((cCollisionInfo*) c, *(cPhysicsCollInfo*) &bodyA);
							b->CollisionCallBack((cCollisionInfo*) c, *(cPhysicsCollInfo*) &bodyB);
							b->m_p += bodyB.m_unk0x14;
							b->m_l.m_x = bodyB.m_unk0x20.m_x + b->m_l.m_x;
							b->m_l.m_y = bodyB.m_unk0x20.m_y + b->m_l.m_y;
							b->m_l.m_z = bodyB.m_unk0x20.m_z + b->m_l.m_z;
							b->UpdateVelAndw();
						}
						else {
							FUN_004fc680((cUnk0x4fc580Body*) a, (sUnk0x4fc580Contact*) c);
							FUN_inline_BodyRecord(&bodyC, &b->m_p, &b->m_l, b->m_invMass, &b->m_invI, b->m_coR);
							FUN_004fc1f0(&bodyA, &bodyC, (sUnk0x4fc050Contact*) c);
							a->CollisionCallBack((cCollisionInfo*) c, *(cPhysicsCollInfo*) &bodyA);
							b->CollisionCallBack((cCollisionInfo*) c, *(cPhysicsCollInfo*) &bodyC);
						}
					}
					else {
						FUN_004fc680((cUnk0x4fc580Body*) a, (sUnk0x4fc580Contact*) c);
						float coR = b->m_coR;
						bodyA.m_unk0x10 *= coR;
						FUN_004fc050(&bodyA, (sUnk0x4fc050Contact*) c);
						a->CollisionCallBack((cCollisionInfo*) c, *(cPhysicsCollInfo*) &bodyA);
					}

					a->m_p.m_x = bodyA.m_unk0x14.m_x + a->m_p.m_x;
					a->m_p.m_y = bodyA.m_unk0x14.m_y + a->m_p.m_y;
					a->m_p.m_z = bodyA.m_unk0x14.m_z + a->m_p.m_z;
					a->m_l.m_x = bodyA.m_unk0x20.m_x + a->m_l.m_x;
					a->m_l.m_y = bodyA.m_unk0x20.m_y + a->m_l.m_y;
					a->m_l.m_z = bodyA.m_unk0x20.m_z + a->m_l.m_z;
					a->UpdateVelAndw();

					a->m_owner->m_flags.FUN_inline_ClearFlag(2);
					b->m_owner->m_flags.FUN_inline_ClearFlag(2);
				}
			}
		}

		if (!changed) {
			break;
		}
	}

	return count;
}
