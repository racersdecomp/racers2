#include "collisionworld.h"

#include "asmmem.h"

#include "maths.h"

// Compilation unit 0x4fb4d0 - 0x4fb7d0: broad-phase grid items. Starts with the compiler-generated
// initialiser of this unit's DOUBLE_PI (0x6f997c) at 0x4fb4d0 / 0x4fb4e0. 0x4fb680 is a jmp thunk to
// 0x4fb690 that three other units call (not reproduced).

// FUNCTION: LEGORACERS2 0x4fb4f0
scPartitionerInfo::scPartitionerInfo(cCollisionObject* p_owner)
{
	FILL_MEMORY(this, 0, 0x34, fill);
	m_index = -1;
	m_body = p_owner;
}

// FUNCTION: LEGORACERS2 0x4fb550
scPartitionerInfo::scPartitionerInfo(const Vector* p_a, const Vector* p_b)
{
	FILL_MEMORY(this, 0, 0x34, fill);
	m_minX = p_a->m_x < p_b->m_x ? p_a->m_x : p_b->m_x;
	m_minZ = p_a->m_z < p_b->m_z ? p_a->m_z : p_b->m_z;
	m_maxX = p_a->m_x > p_b->m_x ? p_a->m_x : p_b->m_x;
	m_maxZ = p_a->m_z > p_b->m_z ? p_a->m_z : p_b->m_z;
}

// FUNCTION: LEGORACERS2 0x4fb610
scPartitionerInfo::scPartitionerInfo(const Vector* p_centre, float p_radius)
{
	FILL_MEMORY(this, 0, 0x34, fill);
	m_minX = p_centre->m_x - p_radius;
	m_minX = p_centre->m_z - p_radius;
	m_maxX = p_radius + p_centre->m_x;
	m_maxZ = p_radius + p_centre->m_z;
}

// The destructor removes the entry from the collision world: 0x4fb680 is `jmp 0x4fb690`. It was an empty
// generated stub, so a destroyed body stayed in the world's list (crash at the first race, rt2).
// FUNCTION: LEGORACERS2 0x4fb680
scPartitionerInfo::~scPartitionerInfo()
{
	FUN_004fb690();
}

// FUNCTION: LEGORACERS2 0x4fb690
void scPartitionerInfo::FUN_004fb690()
{
	if (m_index != -1) {
		int handle;
		if (m_type != 0) {
			handle = pPartitioner->FUN_004f52f0(this);
		} else {
			handle = pPartitioner->FUN_004f52d0(this);
		}

		m_cellX0 = 0;
		m_cellX1 = 0;
		m_cellZ0 = 0;
		m_cellZ1 = 0;
		m_minX = 0;
		m_minZ = 0;
		m_maxX = 0;
		m_maxZ = 0;
		m_nodeX = 0;
		m_nodeZ = 0;
		m_index = handle;
	}
}

// match-only: an inline accessor makes the radius the first operand of the subtractions
static inline float FUN_inline_BodyRadius(cCollisionObject* p_body)
{
	return p_body->m_model->m_bounds.m_radius;
}

// FUNCTION: LEGORACERS2 0x4fb6e0
void scPartitionerInfo::CalculateBoundingSquare()
{
	cCollisionObject* o = m_body;
	m_minX = o->m_placement.m_pos.m_x - FUN_inline_BodyRadius(o);
	m_minZ = o->m_placement.m_pos.m_z - FUN_inline_BodyRadius(o);
	m_maxX = o->m_model->m_bounds.m_radius + o->m_placement.m_pos.m_x;
	m_maxZ = o->m_model->m_bounds.m_radius + o->m_placement.m_pos.m_z;
}

// FUNCTION: LEGORACERS2 0x4fb710
void scPartitionerInfo::FUN_004fb710()
{
	if (m_index == -1) {
		CalculateBoundingSquare();
		if (m_type) {
			m_index = pPartitioner->AddMobile(this);
		} else {
			m_index = pPartitioner->FUN_004f5260(this);
		}
	}
}

// FUNCTION: LEGORACERS2 0x4fb740
void scPartitionerInfo::FUN_004fb740(int* p_flag)
{
	if (m_index != -1) {
		if ((*p_flag == 0) ^ (m_type == 0)) {
			FUN_004fb690();
			m_type = *p_flag;
			FUN_004fb710();
		}
	}
	m_type = *p_flag;
}

// FUNCTION: LEGORACERS2 0x4fb7a0
void scPartitionerInfo::FUN_004fb7a0()
{
	if (m_index != -1) {
		CalculateBoundingSquare();
		if (m_type) {
			pPartitioner->FUN_004f5340(this);
		} else {
			pPartitioner->FUN_004f5330(this);
		}
	}
}
