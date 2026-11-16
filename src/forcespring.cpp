// One compilation unit (0x4fba10 - 0x4fc030): the constraint list used by the force classes. It
// opens with the maths.h initialiser (0x4fba10 jmp -> 0x4fba20, copy at 0x6f99ac, pi at 0x5371f8);
// the cForceSpring / cForceUniJoint factory objects are built by the initialisers at 0x4fbfd0 /
// 0x4fc000 (jmp thunks to 0x4fbfe0 / 0x4fc010). A second unit with its own maths.h initialiser
// (0x4fc030) follows.
#include "maths.h"
#include "forcespring.h"

#include <math.h>

#define AT(T, p, off) (*(T*) ((char*) (p) + (off)))

// GLOBAL: LEGORACERS2 0x6f99b0
cForceSpringFactory g_forceSpringFactory = cForceSpringFactory("cForceSpring");

// GLOBAL: LEGORACERS2 0x6f9990
cForceUniJointFactory g_forceUniJointFactory = cForceUniJointFactory("cForceUniJoint");

// FUNCTION: LEGORACERS2 0x4fba30
int cForceConstraint::FUN_004fba30()
{
	if (FUN_004cd820()) {
		return 0;
	}

	sUnk0x4cdd70* end = m_ends;
	int n = 2;
	do {
		end->FUN_004cdec0();
		end->FUN_004cdff0();
		end++;
		n--;
	} while (n);

	FUN_004cdd00(0);
	m_unk0xbc = 1;
	m_unk0x5c = sVec3Init(0, 0, 0);
	return 0;
}

// 0.3 (wheel.cpp)
extern const float g_unk0x5368dc;
// 0.03 (wheel.cpp)
extern const float g_unk0x5368d8;

// match-only: the original loads the impulse's z, y, x onto the FPU before squaring them (three by-value float
// arguments of an inlined helper; what that helper was is not known).
inline float FUN_inline_LengthSq3(float p_x, float p_y, float p_z)
{
	return (p_x * p_x + p_y * p_y) + p_z * p_z;
}

// FUNCTION: LEGORACERS2 0x4fbab0
int cForceConstraint::FUN_004fbab0()
{
	if (FUN_004cd820()) {
		return 0;
	}

	if (m_unk0xbc == 0) {
		FUN_004cd910(1);
	}

	m_unk0xbc = 0;

	// The float chains below are maths.h's FUN_inline_Dot / operators: VC6 picks their grouping per site and the
	// generated code has the original's (rt6: race culprit) - re-check with tools/fporder.py after any edit here.
	float dist;
	{
		// match-only scope: the original keeps this vector and the scaled direction below in one slot, as two
		// variables (F7 / F9 frame order; one reused variable numbers its fields too early, X16).
		sVec3 sep;
		FUN_004cd870(&sep);
		dist = m_unk0xc0.FUN_inline_Dot(sep);
	}
	sVec3* dir = &m_unk0xc0;
	if (dist < 0.0f) {
		return 0;
	}

	sVec3 rel;
	FUN_004cd8c0(&rel);

	sVec3 push;
	push.FUN_inline_Set(0.0f, 0.0f, 0.0f); // match-only form: plain member stores number the fields early (X16)
	float v = rel.FUN_inline_Dot(*dir);
	sVec3 sep = *dir;
	sep.m_x = sep.m_x * v;
	sep.m_y = sep.m_y * v;
	sep.m_z = sep.m_z * v;
	rel -= sep;

	if (v < g_unk0x5368dc) {
		sVec3 accel;
		FUN_004cdc10(&accel);
		float along = accel.FUN_inline_Dot(*dir);
		if (along < 0.0f) {
			along = -along;
			push = *dir;
			push.m_x = push.m_x * along;
			push.m_y = push.m_y * along;
			push.m_z = push.m_z * along;
		}
	}

	float limit = g_unk0x5368dc;
	float k = (g_unk0x5368d8 * 0.5f - dist) * -16.0f;
	sVec3 a = *dir;
	a.m_x = a.m_x * k;
	a.m_y = a.m_y * k;
	a.m_z = a.m_z * k;
	push += a;
	sVec3 t;
	if (v < limit) {
		t = sep;
		t *= -7.0f;
	}
	else {
		v = limit * -7.0f; // the original stores this product in v's slot
		t = *dir;
		t *= v;
	}
	push += t;
	sVec3* impulse = &m_unk0x5c;
	FUN_004cdc60(impulse, &push, dir);

	float mass = AT(float, m_ends[1].m_body, 0x50);
	float mass0 = AT(float, m_ends[0].m_body, 0x50);
	if (mass < mass0) {
		mass0 = mass;
	}

	float lengthSq = rel.FUN_inline_LengthSq();
	if (lengthSq >= 0.001f) {
		rel *= (float) sqrt(FUN_inline_LengthSq3(impulse->m_x, impulse->m_y, impulse->m_z) / lengthSq) * mass0;
		*impulse -= rel;
	}
	FUN_004cd910(0);
	return 0;
}

// FUNCTION: LEGORACERS2 0x4fbe50
void cForceList::FUN_004fbe50()
{
	m_count = 0;
}

// FUNCTION: LEGORACERS2 0x4fbe60
void cForceList::FUN_004fbe60(sContact* p_contacts, int p_count)
{
	int i;
	sContact* contact;
	for (i = 0, contact = p_contacts; i < p_count; i++, contact++) {
		if (!(contact->m_unk0x48 & 0x40)) {
			cForceShapeView* shapeA = (cForceShapeView*)contact->m_shapeA;
			cForceShapeView* shapeB = (cForceShapeView*)contact->m_shapeB;
			if (contact->m_unk0x48 & 0x20) {
				shapeA->VTable0x38(contact);
				shapeB->VTable0x38(contact);
			}
			else if (contact->m_unk0x48 & 2) {
				if (m_count >= 0x80) {
					return;
				}

				cForceConstraint* constraint = &m_constraints[m_count++];
				constraint->FUN_004cdb00((const sUnk0x4cdb00Desc*)contact);
				constraint->m_unk0xc0 = contact->m_unk0x0c;
				constraint->m_unk0x5c = sVec3Init(0, 0, 0);
			}
		}
	}
}

// FUNCTION: LEGORACERS2 0x4fbf50
int cForceList::VTable0x24()
{
	int i = 0;
	if (m_count > 0) {
		cForceConstraint* constraint = m_constraints;
		do {
			constraint->FUN_004fba30();
			i++;
			constraint++;
		} while (i < m_count);
	}

	return 0;
}

// FUNCTION: LEGORACERS2 0x4fbf90
int cForceList::VTable0x20()
{
	int i = 0;
	if (m_count > 0) {
		cForceConstraint* constraint = m_constraints;
		do {
			constraint->FUN_004fbab0();
			i++;
			constraint++;
		} while (i < m_count);
	}

	return 0;
}
