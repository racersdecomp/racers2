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


// GLOBAL: LEGORACERS2 0x67dd40
cContactForceController g_forceList;

// FUNCTION: LEGORACERS2 0x4e67c0
void cObjectList::MoveAllObjects(float p_time)
{
	if (m_unk0x04) {
		return;
	}

	gTheReplayChecker.DoMobileReplayCheck(FUN_inline_GetLoopTimeController()->m_Ticks, 10);
	cAtomPhysics::UniqueFrameID++;
	// The step goes through a local: the original loads and stores it on the x87 stack.
	float step = p_time;
	cMobilePhysics::DeltaTime = step;
	PassPositionInfoToCollisionSystem();
	{
		// Its own block: the original keeps `contacts` in the dead parameter's stack slot.
		cCollisionInfo* contacts;
		int count = RespondToCollisions(contacts);
		g_forceList.ClearAll();
		g_forceList.AddContacts(contacts, count);
	}

	int i;
	for (i = 0; i < NumPhysicalObjects; i++) {
		cObject* object = ppMainpPhysicalList[i];
		if (!FUN_inline_ObjectFrozen(&object->GetControl())) {
			cMobilePhysics* body = (cMobilePhysics*) object->pPhysicsObject;
			if (body && body->IsMobile(0)) {
				if (body->DelayedSleep) {
					cObjectControl* flags = &body->pOwner->GetControl();
					flags->SetPhysicsSleep(1);
					body->DelayedSleep = 0;
				}
				if (FUN_inline_ObjectFrozen(&object->GetControl())) {
					continue;
				}
				if (body->DelayedWakeup) {
					cObjectControl* flags = &body->pOwner->GetControl();
					flags->SetPhysicsSleep(0);
					body->DelayedWakeup = 0;
				}
			}
			object->PreparePhysics();
		}
	}

	for (i = NumPhysicalObjects - 1; i >= 0; i--) {
		cObject* object = ppMainpPhysicalList[i];
		if (object->GetSpecialType() == 1) {
			break;
		}
		if (!FUN_inline_ObjectFrozen(&object->GetControl())) {
			object->UpdatePhysics();
		}
	}

	int saved = i;
	int pass = 4;
	do {
		for (i = saved; i >= 0; i--) {
			cObject* object = ppMainpPhysicalList[i];
			if (object->GetSpecialType() != 1) {
				break;
			}
			if (!FUN_inline_ObjectFrozen(&object->GetControl())) {
				object->UpdatePhysics();
			}
		}
		pass--;
	} while (pass);

	for (; i >= 0; i--) {
		cObject* object = ppMainpPhysicalList[i];
		if (!FUN_inline_ObjectFrozen(&object->GetControl())) {
			object->UpdatePhysics();
		}
	}

	gTheReplayChecker.DoMobileReplayCheck(FUN_inline_GetLoopTimeController()->m_Ticks, 0x14);
}

// Fills a body record for the impulse solver.
// FUNCTION: LEGORACERS2 0x4e6a00
void cObjectList::StoreOldPQ()
{
	unsigned int count = NumPhysicalObjects;
	cObject** list = ppMainpPhysicalList;

	for (unsigned int i = 0; i < count; i++, list++) {
		if ((*list)->pPhysicsObject) {
			(*list)->pPhysicsObject->StoreOldPQ();
		}
	}
}

// FUNCTION: LEGORACERS2 0x4e6a30
void cObject::UpdateCollObjectPosition()
{
	cAtomPhysics* body = pPhysicsObject;
	int handle;

	if (body->PathedMobile) {
		handle = tPhysicsGroupPathed;
	}
	else if (body->IsMobile(0) && FUN_inline_ObjectFrozen(&body->pOwner->GetControl())) {
		handle = tPhysicsGroupFrozen;
	}
	else {
		handle = body->GetPhysicsGroup();
	}

	body->pCollObject->Update(*body->GetPos(), *body->GetMatrix(), handle);
}

// FUNCTION: LEGORACERS2 0x4e6aa0
void cObjectList::PassPositionInfoToCollisionSystem()
{
	cObject** end = ppMainpCollidableList + NumCollidableObjects;

	for (cObject** it = ppMainpCollidableList; it != end; it++) {
		(*it)->UpdateCollObjectPosition();
	}
}

inline void SetBodyRecord(cPhysicsCollInfo* p_r, Vector* p_lin, Vector* p_ang, float p_invMass, Matrix* p_inertia, float p_coR)
{
	p_r->m_pLinearMomentum = p_lin;
	p_r->m_pAngularMomentum = p_ang;
	p_r->m_invMass = p_invMass;
	p_r->m_pInvInertia = p_inertia;
	p_r->m_CoR = p_coR;
}


// FUNCTION: LEGORACERS2 0x4e6ad0
int cObjectList::RespondToCollisions(cCollisionInfo*& p_out)
{
	if (!pCollisionSystem) {
		return 0;
	}

	int count = pCollisionSystem->FindCollision(p_out);
	cCollisionInfo* contacts = p_out;
	int i;
	if (count > 0) {
		for (i = count; i != 0; i--, contacts++) {
			cCollisionInfo* c = contacts;
			cMobilePhysics* a = (cMobilePhysics*) c->m_Objects[0];
			cMobilePhysics* b = (cMobilePhysics*) c->m_Objects[1];
			if (!a->IsMobile(1)) {
				c->SwapObjects(0, a, b);
				b = a;
				a = (cMobilePhysics*) c->m_Objects[0];
			}
			c->m_PointB = *a->GetPos();
			Vector* pos = b->GetPos();
			// rt6: three separate stages as in the original (the plain statements were forwarded into one
			// regrouped sum: race culprit, 1-ulp player rotation at race frame 30)
			c->m_PointB -= *pos;
			c->m_PointB += c->m_PointA;
			c->m_PointB.AddScaled(c->m_Normal, c->m_Depth);
		}
	}

	unsigned int pass;
	for (pass = 0; pass < 2; pass++) {
		int changed = 0;
		contacts = p_out;
		if (count <= 0) {
			break;
		}

		for (i = count; i != 0; i--, contacts++) {
			cCollisionInfo* c = contacts;
			cMobilePhysics* a = (cMobilePhysics*) c->m_Objects[0];
			cMobilePhysics* b = (cMobilePhysics*) c->m_Objects[1];

			// velocity of the contact point on a, minus that on b
			c->m_RelVel.Cross(a->w, c->m_PointA);
			c->m_RelVel += a->GetVel();
			if (b->IsMobile(0)) {
				Vector vb;
				vb.Cross(b->w, c->m_PointB);
				vb += b->GetVel();
				c->m_RelVel -= vb;
			}

			float approach = c->m_RelVel.Dot(c->m_Normal);
			if (approach <= cPassiveForceObject::m_MaxContactNormalSpeed * -0.5f) {
				c->m_Flags = 1;
				a->FoundContact = 0;
				b->FoundContact = 0;
			}
			else if (approach >= cPassiveForceObject::m_MaxContactNormalSpeed) {
				c->m_Flags = 0x10;
			}
			else {
				c->m_Flags = 2;
			}

			int veto = 0;
			if (a->PreventCollisionImpulse(c)) {
				veto = 1;
			}
			if (b->PreventCollisionImpulse(c)) {
				veto = 1;
			}
			if (veto) {
				c->m_Flags &= 0x40;
			}
			else {
				a->CollisionEffectCallBack(c);
				b->CollisionEffectCallBack(c);
				if (c->m_Flags == 1) {
					cPhysicsCollInfo bodyA;
					cPhysicsCollInfo bodyB;
					cPhysicsCollInfo bodyC;
					changed = 1;
					SetBodyRecord(&bodyA, &a->P, &a->L, a->InvMass, &a->InvI, a->CoR);
					if (b->IsMobile(0)) {
						if (b->IsMobile(1)) {
							cCollisionPhysics::MoveEmbeddedMobiles(a, b, *c);
							SetBodyRecord(&bodyB, &b->P, &b->L, b->InvMass, &b->InvI, b->CoR);
							cCollisionPhysics::ObjectCollisionImpulse(bodyA, bodyB, *c);
							a->CollisionCallBack(c, bodyA);
							b->CollisionCallBack(c, bodyB);
							b->P += bodyB.m_LinearImpulse;
							b->L.m_x = bodyB.m_AngularImpulse.m_x + b->L.m_x;
							b->L.m_y = bodyB.m_AngularImpulse.m_y + b->L.m_y;
							b->L.m_z = bodyB.m_AngularImpulse.m_z + b->L.m_z;
							b->UpdateVelAndw();
						}
						else {
							cCollisionPhysics::MoveEmbeddedObject(a, *c);
							SetBodyRecord(&bodyC, &b->P, &b->L, b->InvMass, &b->InvI, b->CoR);
							cCollisionPhysics::ObjectCollisionImpulse(bodyA, bodyC, *c);
							a->CollisionCallBack(c, bodyA);
							b->CollisionCallBack(c, bodyC);
						}
					}
					else {
						cCollisionPhysics::MoveEmbeddedObject(a, *c);
						float coR = b->CoR;
						bodyA.m_CoR *= coR;
						cCollisionPhysics::TrackCollisionImpulse(bodyA, *c);
						a->CollisionCallBack(c, bodyA);
					}

					a->P.m_x = bodyA.m_LinearImpulse.m_x + a->P.m_x;
					a->P.m_y = bodyA.m_LinearImpulse.m_y + a->P.m_y;
					a->P.m_z = bodyA.m_LinearImpulse.m_z + a->P.m_z;
					a->L.m_x = bodyA.m_AngularImpulse.m_x + a->L.m_x;
					a->L.m_y = bodyA.m_AngularImpulse.m_y + a->L.m_y;
					a->L.m_z = bodyA.m_AngularImpulse.m_z + a->L.m_z;
					a->UpdateVelAndw();

					a->pOwner->GetControl().SetPhysicsSleep(0);
					b->pOwner->GetControl().SetPhysicsSleep(0);
				}
			}
		}

		if (!changed) {
			break;
		}
	}

	return count;
}
