// One compilation unit (0x4fba10 - 0x4fc030): the constraint list used by the force classes. It
// opens with the maths.h initialiser (0x4fba10 jmp -> 0x4fba20, copy at 0x6f99ac, pi at 0x5371f8);
// the cForceSpring / cForceUniJoint factory objects are built by the initialisers at 0x4fbfd0 /
// 0x4fc000 (jmp thunks to 0x4fbfe0 / 0x4fc010). A second unit with its own maths.h initialiser
// (0x4fc030) follows.
#include "speedconv.h"
#include "maths.h"
#include "forcespring.h"
#include "collisiongrid.h"

#include <math.h>

#define AT(T, p, off) (*(T*) ((char*) (p) + (off)))

// FUNCTION: LEGORACERS2 0x4fba30
int cForceContact::PreparePhysics()
{
	if (ForceObjectIsSleeping()) {
		return 0;
	}

	cMaterialPoint* end = m_ends;
	int n = 2;
	do {
		end->CacheWorldRelPos();
		end->CacheAccelVec();
		end++;
		n--;
	} while (n);

	CacheMassMatrix(0);
	m_unk0xbc = 1;
	m_force = Vector(0, 0, 0);
	return 0;
}

// Squared length of three components passed by value (the original loads all three onto the FPU first).
inline float FUN_inline_FsLengthSq(float p_x, float p_y, float p_z)
{
	return ((p_x * p_x) + (p_y * p_y)) + (p_z * p_z);
}

// FUNCTION: LEGORACERS2 0x4fbab0
int cForceContact::UpdatePhysics()
{
	float scale;
	if (ForceObjectIsSleeping()) {
		return 0;
	}

	if (m_unk0xbc == 0) {
		ApplyForce(1);
	}

	m_unk0xbc = 0;

	Vector* dir;
	{
		// own scope: the original reuses this vector's stack slot for `normal` below
		Vector sep;
		GetWorldPositionDiff(sep);
		dir = &m_unk0xc0;
		// rt6: the chains below are written with the original's grouping (race culprit)
		scale = ((sep.m_y * dir->m_y) + (sep.m_z * dir->m_z)) + (sep.m_x * dir->m_x);
	}
	if (scale < 0.0f) {
		return 0;
	}

	Vector rel;
	GetWorldVelocityDiff(rel);

	Vector push(0.0f, 0.0f, 0.0f);
	// UNSURE-REF: reference local reproduces original order; author intent unverified. Reading the normal through
	// its own reference gives this sum fresh address temps (SUMWALK, op53): the original's z, y, x term order.
	const Vector& normalDir = m_unk0xc0;
	float v = (rel.m_x * normalDir.m_x) + (rel.m_y * normalDir.m_y) + (rel.m_z * normalDir.m_z);
	Vector normal;
	normal = normalDir;
	normal *= v;
	rel -= normal;

	if (v < cPassiveForceObject::m_MaxContactNormalSpeed) {
		Vector accel;
		GetWorldAccelDiff(accel);
		float along = (accel.m_y * dir->m_y + accel.m_z * dir->m_z) + accel.m_x * dir->m_x;
		if (along < 0.0f) {
			push = *dir;
			push *= -along;
		}
	}

	float limit = cPassiveForceObject::m_MaxContactNormalSpeed;
	float half = cPassiveForceObject::m_MaxContactDepth * 0.5f;
	float k = (half - scale) * -16.0f;
	Vector spring;
	spring = *dir;
	spring *= k;
	push += spring;
	Vector damp;
	if (v < limit) {
		damp = normal;
		damp *= -7.0f;
	}
	else {
		v = limit * -7.0f;
		damp = *dir;
		damp *= v;
	}
	push += damp;
	Vector* impulse = &m_force;
	GetWorldForceToProduceAccelerationInDirection(*impulse, push, *dir);

	float mass = ((float*) m_ends[1].m_body)[0x14];
	float mass0 = ((float*) m_ends[0].m_body)[0x14];
	if (mass < mass0) {
		mass0 = mass;
	}

	float lengthSq = (rel.m_z * rel.m_z + rel.m_y * rel.m_y) + rel.m_x * rel.m_x;
	if (lengthSq >= 0.001f) {
		// FP-A1: scale is defined inside its first use (fld st(0); fmul [rel.x])
		rel.m_x *= (scale = sqrtf(FUN_inline_FsLengthSq(impulse->m_x, impulse->m_y, impulse->m_z) / lengthSq) * mass0);
		rel.m_y *= scale;
		rel.m_z *= scale;
		*impulse -= rel;
	}
	ApplyForce(0);
	return 0;
}

// FUNCTION: LEGORACERS2 0x4fbe50
void cContactForceController::ClearAll()
{
	m_count = 0;
}

// FUNCTION: LEGORACERS2 0x4fbe60
void cContactForceController::AddContacts(sContact* p_contacts, int p_count)
{
	int i;
	sContact* contact;
	for (i = 0, contact = p_contacts; i < p_count; i++, contact++) {
		if (!(contact->m_unk0x48 & 0x40)) {
			cForceShapeView* shapeA = (cForceShapeView*)contact->m_shapeA;
			cForceShapeView* shapeB = (cForceShapeView*)contact->m_shapeB;
			if (contact->m_unk0x48 & 0x20) {
				shapeA->StoreSpecialContact(contact);
				shapeB->StoreSpecialContact(contact);
			}
			else if (contact->m_unk0x48 & 2) {
				if (m_count >= 0x80) {
					return;
				}

				cForceContact* constraint = &m_constraints[m_count++];
				constraint->SetupContactPoints((sUnk0x4cdb00Desc*)contact);
				constraint->m_unk0xc0 = contact->m_unk0x0c;
				constraint->m_force = Vector(0, 0, 0);
			}
		}
	}
}

// FUNCTION: LEGORACERS2 0x4fbf50
int cContactForceController::PreparePhysics()
{
	int i = 0;
	if (m_count > 0) {
		cForceContact* constraint = m_constraints;
		do {
			constraint->PreparePhysics();
			i++;
			constraint++;
		} while (i < m_count);
	}

	return 0;
}

// FUNCTION: LEGORACERS2 0x4fbf90
int cContactForceController::UpdatePhysics()
{
	int i = 0;
	if (m_count > 0) {
		cForceContact* constraint = m_constraints;
		do {
			constraint->UpdatePhysics();
			i++;
			constraint++;
		} while (i < m_count);
	}

	return 0;
}

// GLOBAL: LEGORACERS2 0x6f99b0
cRegisterForceSpring g_forceSpringFactory = cRegisterForceSpring("cForceSpring");

// GLOBAL: LEGORACERS2 0x6f9990
cRegisterForceUniJoint g_forceUniJointFactory = cRegisterForceUniJoint("cForceUniJoint");

// SYNTHETIC: LEGORACERS2 0x4e6740
// cContactForceController::`scalar deleting destructor'
