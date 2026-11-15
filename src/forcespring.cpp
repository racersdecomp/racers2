// One compilation unit (0x4fba10 - 0x4fc030): the constraint list used by the force classes. It
// opens with the maths.h initialiser (0x4fba10 jmp -> 0x4fba20, copy at 0x6f99ac, pi at 0x5371f8);
// the cForceSpring / cForceUniJoint factory objects are built by the initialisers at 0x4fbfd0 /
// 0x4fc000 (jmp thunks to 0x4fbfe0 / 0x4fc010). A second unit with its own maths.h initialiser
// (0x4fc030) follows.
#include "maths.h"
#include "forcespring.h"

// GLOBAL: LEGORACERS2 0x6f99b0
cForceSpringFactory g_forceSpringFactory("cForceSpring");

// GLOBAL: LEGORACERS2 0x6f9990
cForceUniJointFactory g_forceUniJointFactory("cForceUniJoint");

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

// STUB: LEGORACERS2 0x4fbab0
int cForceConstraint::FUN_004fbab0()
{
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
