#include "skeleton.h"

// The skeleton bone (sSkelBone, skeleton.h): initialisation from a file entry and the world
// transform. Unit 0x4f60d0 - 0x4f6300; its constructor (0x460680) is shared and out of line.

// FUNCTION: LEGORACERS2 0x4f60f0
void sSkelBone::FUN_004f60f0(const short* p_entry, cSkeleton* p_owner)
{
	m_owner = p_owner;
	m_index = p_entry[0];
	m_parentIndex = p_entry[1];
	if (m_parentIndex >= 0) {
		m_parent = this + (m_parentIndex - m_index);
	}
	else {
		m_parent = 0;
	}
	m_offset = *(sVec3*) (p_entry + 10);
	m_rot = *(sQuat*) (p_entry + 2);
	sQuat identity;
	identity.m_x = 0;
	identity.m_y = 0;
	identity.m_z = 0;
	identity.m_w = 1.0f;
	m_worldRot = identity;
}

// A quaternion built from its four components (the identity temporary of FUN_004f61a0).
struct sSkelQuat : public sQuat {
	sSkelQuat(float p_x, float p_y, float p_z, float p_w)
	{
		m_x = p_x;
		m_y = p_y;
		m_z = p_z;
		m_w = p_w;
	}
};

// World rotation = parent's world rotation * local rotation; world position = the local offset
// rotated by the parent (or, for the root, offset by the owner's position and rotated by its
// body rotation) plus the parent's position.
// FUNCTION: LEGORACERS2 0x4f61a0
void sSkelBone::FUN_004f61a0()
{
	if (m_parentIndex >= 0) {
		m_worldRot = m_parent->m_worldRot;
	}
	else {
		m_worldRot = sSkelQuat(0.0f, 0.0f, 0.0f, 1.0f);
	}
	m_worldRot.FUN_004a5500(m_rot);

	sVec3 pos = m_offset;
	sMatrix33 matrix;
	if (m_parentIndex >= 0) {
		matrix.FUN_004a4d30(&m_parent->m_worldRot);
		pos.FUN_004a4e00(matrix);
		pos += m_parent->m_worldPos;
	}
	else {
		pos += m_owner->m_unk0x1ec;
		matrix.FUN_004a4d30(((cMobileBody*) ((char*) m_owner + 0x58))->GetRot());
		pos.FUN_004a4e00(matrix);
	}
	m_worldPos = pos;
}
