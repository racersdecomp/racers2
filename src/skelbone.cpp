#include "speedconv.h"
#include "skeleton.h"

// The skeleton bone (cBone, skeleton.h): initialisation from a file entry and the world
// transform. Unit 0x4f60d0 - 0x4f6300; its constructor (0x460680) is shared and out of line.

// Constant temporaries: a vector, and a quaternion from a vector part and w (file-local; the
// original builds the identity as a vector temporary copied into the quaternion).
struct sSkelVec3 : public Vector {
	sSkelVec3(float p_x, float p_y, float p_z)
	{
		m_x = p_x;
		m_y = p_y;
		m_z = p_z;
	}
};
struct sSkelQuat : public Quaternion {
	sSkelQuat(const Vector& p_v, float p_w)
	{
		*(Vector*) this = p_v;
		m_w = p_w;
	}
};

// FUNCTION: LEGORACERS2 0x4f60f0
void cBone::FUN_004f60f0(const short* p_entry, cSkeleton* p_owner)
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
	m_offset = *(Vector*) (p_entry + 10);
	m_rot = *(Quaternion*) (p_entry + 2);
	m_worldRot = sSkelQuat(sSkelVec3(0.0f, 0.0f, 0.0f), 1.0f);
}

// World rotation = parent's world rotation * local rotation; world position = the local offset
// rotated by the parent (or, for the root, offset by the owner's position and rotated by its
// body rotation) plus the parent's position.
// FUNCTION: LEGORACERS2 0x4f61a0
void cBone::CalcBonePos()
{
	if (m_parentIndex >= 0) {
		m_worldRot = m_parent->m_worldRot;
	}
	else {
		m_worldRot = sSkelQuat(sSkelVec3(0.0f, 0.0f, 0.0f), 1.0f);
	}
	m_worldRot.FUN_004a5500(m_rot);

	Vector pos = m_offset;
	Matrix matrix;
	if (m_parentIndex >= 0) {
		matrix.FUN_004a4d30(&m_parent->m_worldRot);
		pos.FUN_004a4e00(matrix);
		pos += m_parent->m_worldPos;
	}
	else {
		pos += m_owner->m_unk0x1ec;
		matrix.FUN_004a4d30(((cMobilePhysics*) ((char*) m_owner + 0x58))->GetRot());
		pos.FUN_004a4e00(matrix);
	}
	m_worldPos = pos;
}
