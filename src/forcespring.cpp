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

	sVec3 sep;
	FUN_004cd870(&sep);
	sVec3* dir = &m_unk0xc0;
	// rt6: the chains below are written with the original's grouping (race culprit)
	float dist = ((sep.m_y * dir->m_y) + (sep.m_z * dir->m_z)) + (sep.m_x * dir->m_x);
	if (0.0f <= dist) {
		sVec3 rel;
		FUN_004cd8c0(&rel);

		sVec3 push;
		push.m_x = 0.0f;
		push.m_y = 0.0f;
		push.m_z = 0.0f;
		float v = ((rel.m_z * dir->m_z) + (rel.m_y * dir->m_y)) + (rel.m_x * dir->m_x);
		sep.m_x = dir->m_x * v;
		sep.m_y = dir->m_y * v;
		sep.m_z = dir->m_z * v;
		rel.m_x = rel.m_x - sep.m_x;
		rel.m_y = rel.m_y - sep.m_y;
		rel.m_z = rel.m_z - sep.m_z;

		if (v < g_unk0x5368dc) {
			sVec3 accel;
			FUN_004cdc10(&accel);
			float along = (accel.m_y * dir->m_y + accel.m_z * dir->m_z) + accel.m_x * dir->m_x;
			if (along < 0.0f) {
				along = -along;
				push.m_x = dir->m_x * along;
				push.m_y = dir->m_y * along;
				push.m_z = dir->m_z * along;
			}
		}

		float k = (0.03f * 0.5f - dist) * -16.0f;
		float px;
		float py;
		float pz;
		if (g_unk0x5368dc <= v) {
			float c = g_unk0x5368dc * -7.0f;
			px = dir->m_x * c;
			py = dir->m_y * c;
			pz = dir->m_z * c;
		}
		else {
			px = sep.m_x * -7.0f;
			py = sep.m_y * -7.0f;
			pz = sep.m_z * -7.0f;
		}

		push.m_x = px + ((dir->m_x * k) + push.m_x);
		push.m_y = (push.m_y + (dir->m_y * k)) + py;
		push.m_z = ((k * dir->m_z) + push.m_z) + pz;
		FUN_004cdc60(&m_unk0x5c, &push, dir);

		float mass = AT(float, m_ends[1].m_body, 0x50);
		float mass0 = AT(float, m_ends[0].m_body, 0x50);
		if (mass < mass0) {
			mass0 = mass;
		}

		float lengthSq = (rel.m_z * rel.m_z + rel.m_y * rel.m_y) + rel.m_x * rel.m_x;
		if (lengthSq < 0.001f) {
			FUN_004cd910(0);
			return 0;
		}

		float scale = (float) sqrt((((m_unk0x5c.m_x * m_unk0x5c.m_x) + (m_unk0x5c.m_y * m_unk0x5c.m_y)) + (m_unk0x5c.m_z * m_unk0x5c.m_z)) / lengthSq) * mass0;
		rel.m_x = scale * rel.m_x;
		rel.m_y = rel.m_y * scale;
		rel.m_z = rel.m_z * scale;
		m_unk0x5c.m_x = m_unk0x5c.m_x - rel.m_x;
		m_unk0x5c.m_y = m_unk0x5c.m_y - rel.m_y;
		m_unk0x5c.m_z = m_unk0x5c.m_z - rel.m_z;
		FUN_004cd910(0);
		return 0;
	}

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
