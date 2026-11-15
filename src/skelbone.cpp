#include "skeleton.h"

// The skeleton bone (sSkelBone, skeleton.h): initialisation from a file entry and the world
// transform. Unit 0x4f60d0 - 0x4f6300; its constructor (0x460680) is shared and out of line.

// FUNCTION: LEGORACERS2 0x4f60f0
void sSkelBone::FUN_004f60f0(const short* p_entry, cSkeleton* p_owner)
{
	m_owner = p_owner;
	m_index = p_entry[0];
	m_parentIndex = p_entry[1];
	if (m_parentIndex < 0) {
		m_parent = 0;
	}
	else {
		m_parent = this + (m_parentIndex - m_index);
	}
	m_offset.m_x = *(float*) (p_entry + 10);
	m_offset.m_y = *(float*) (p_entry + 12);
	m_offset.m_z = *(float*) (p_entry + 14);
	m_rot.m_x = *(float*) (p_entry + 2);
	m_rot.m_y = *(float*) (p_entry + 4);
	m_rot.m_z = *(float*) (p_entry + 6);
	m_rot.m_w = *(float*) (p_entry + 8);
	m_worldRot.m_x = 0;
	m_worldRot.m_y = 0;
	m_worldRot.m_z = 0;
	m_worldRot.m_w = 1.0f;
}

// World rotation = parent's world rotation * local rotation; world position = the local offset
// rotated by the parent (or, for the root, offset by the owner's position and rotated by its
// body rotation) plus the parent's position.
// FUNCTION: LEGORACERS2 0x4f61a0
void sSkelBone::FUN_004f61a0()
{
	if (m_parentIndex < 0) {
		m_worldRot.m_x = 0;
		m_worldRot.m_y = 0;
		m_worldRot.m_z = 0;
		m_worldRot.m_w = 1.0f;
	}
	else {
		m_worldRot = m_parent->m_worldRot;
	}
	m_worldRot.FUN_004a5500(m_rot);

	sVec3 pos;
	pos.m_x = m_offset.m_x;
	pos.m_y = m_offset.m_y;
	pos.m_z = m_offset.m_z;
	sMatrix33 matrix;
	if (m_parentIndex < 0) {
		pos.m_x = pos.m_x + m_owner->m_unk0x1ec.m_x;
		pos.m_y = pos.m_y + m_owner->m_unk0x1ec.m_y;
		pos.m_z = pos.m_z + m_owner->m_unk0x1ec.m_z;
		matrix.FUN_004a4d30(((cMobileBody*) m_owner)->GetRot());
		pos.FUN_004a4e00(matrix);
	}
	else {
		matrix.FUN_004a4d30(&m_parent->m_worldRot);
		pos.FUN_004a4e00(matrix);
		pos.m_x = pos.m_x + m_parent->m_worldPos.m_x;
		pos.m_y = pos.m_y + m_parent->m_worldPos.m_y;
		pos.m_z = pos.m_z + m_parent->m_worldPos.m_z;
	}
	m_worldPos.m_x = pos.m_x;
	m_worldPos.m_y = pos.m_y;
	m_worldPos.m_z = pos.m_z;
}
