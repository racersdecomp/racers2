// Code of other units that the v3 units (wheel.cpp, collisionupdate.cpp) need.
#include "collisiongrid.h"
#include "mobilebody.h"

// STUB: LEGORACERS2 0x4b96f0
// Reverses a contact: the contact point moves along the normal by the penetration depth, both
// normals are negated, the two bodies are swapped, and the offset between the bodies' positions
// (p_offset, or computed from the bodies) is added to the point.
void sContact::FUN_004b96f0(const sVec3* p_offset, cMobileBody* p_a, cMobileBody* p_b)
{
	sVec3 offset;
	if (!p_offset) {
		offset = *p_a->GetPos();
		const sVec3* pb = p_b->GetPos();
		offset.m_x = offset.m_x - pb->m_x;
		offset.m_y = offset.m_y - pb->m_y;
		offset.m_z = offset.m_z - pb->m_z;
	}
	else {
		offset = *p_offset;
	}

	float depth = m_unk0x24;
	m_unk0x00.m_x = depth * m_unk0x18.m_x + m_unk0x00.m_x;
	m_unk0x00.m_y = depth * m_unk0x18.m_y + m_unk0x00.m_y;
	m_unk0x00.m_z = depth * m_unk0x18.m_z + m_unk0x00.m_z;
	m_unk0x18.m_x = m_unk0x18.m_x * -1.0f;
	m_unk0x18.m_y = m_unk0x18.m_y * -1.0f;
	m_unk0x18.m_z = m_unk0x18.m_z * -1.0f;
	m_unk0x0c.m_x = m_unk0x0c.m_x * -1.0f;
	m_unk0x0c.m_y = m_unk0x0c.m_y * -1.0f;
	m_unk0x0c.m_z = m_unk0x0c.m_z * -1.0f;
	sCollisionShape* shape = m_shapeA;
	m_shapeA = m_shapeB;
	m_shapeB = shape;
	m_unk0x00.m_x = offset.m_x + m_unk0x00.m_x;
	m_unk0x00.m_y = offset.m_y + m_unk0x00.m_y;
	m_unk0x00.m_z = offset.m_z + m_unk0x00.m_z;
}
