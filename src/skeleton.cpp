// This unit's pi (maths.h's g_pi is made an alias of it: one copy in .rdata, rule D3).
// GLOBAL: LEGORACERS2 0x5364f4
static const float g_skeletonPi = 3.1415927f;
#define LR2_UNIT_PI g_skeletonPi

#include "skeleton.h"
#include "unk5370a4.h"
#include "animmaster.h"
#include "engineconsts.h"
#include "file.h"
#include "memmanager.h"

#include <math.h>

#ifndef FUN_INLINE_QUAT4
#define FUN_INLINE_QUAT4 // also in sharedchars.h / unk447190.h
inline sQuat FUN_inline_Quat(float p_x, float p_y, float p_z, float p_w)
{
	sQuat q;
	q.m_x = p_x;
	q.m_y = p_y;
	q.m_z = p_z;
	q.m_w = p_w;
	return q;
}
#endif

// A rotation from a vector part and w (file-local; 0x4c1f50 builds the identity with it: the vector
// temporary's x, y, z are copied through, w goes through the quaternion temporary).
inline sQuat FUN_inline_QuatVW(const sVec3& p_v, float p_w)
{
	sQuat q;
	q.m_x = p_v.m_x;
	q.m_y = p_v.m_y;
	q.m_z = p_v.m_z;
	q.m_w = p_w;
	return q;
}

struct sVec3F : public sVec3 {
	sVec3F(float p_x, float p_y, float p_z)
	{
		m_x = p_x;
		m_y = p_y;
		m_z = p_z;
	}
};

// Static initialisers: 0x4c1d80/0x4c1d90 (2 pi, from maths.h); 0x4c2d60/0x4c2d70 build the factory.
// 0x4c1ee0 is the constructor, called (not inlined) from the factory's create function 0x4c2d90.


// GLOBAL: LEGORACERS2 0x67a3f8
cSkeletonFactory g_skeletonFactory = cSkeletonFactory("cSkeleton");

// GLOBAL: LEGORACERS2 0x54a620
cObjectFactory* g_unk0x54a620 = &g_skeletonFactory;

// FUNCTION: LEGORACERS2 0x4c1da0
int cSkeleton::VTable0x18(float p_time)
{
	if ((m_unk0x18c & 1) == 0) {
		return 0;
	}

	FUN_004c22c0();
	if (m_unk0x1b4 == 1) {
		FUN_004c2790(p_time);
	}

	m_unk0x18c |= 2;
	if (m_unk0x284) {
		m_unk0x284->m_unk0x14 = 1;
		m_unk0x18c |= 0x2000;
	}

	return 1;
}

// FUNCTION: LEGORACERS2 0x4c1e10
void cSkeleton::FUN_004c1e10(int p_on)
{
	if (p_on) {
		if ((m_flags & 8) != 8) {
			m_flags |= 8;
			if (!(m_flags & 8)) {
				m_flags |= 0x2000000;
			}
		}
		m_unk0x18c |= 4;
	}
	else {
		if (m_flags & 8) {
			m_flags &= ~8;
			if (!(m_flags & 8)) {
				m_flags |= 0x2000000;
			}
		}
		m_unk0x18c &= ~4;
	}
}

// FUNCTION: LEGORACERS2 0x4c1e70
void cSkeleton::VTable0x2c()
{
	unsigned int flags = (m_unk0x18c |= 0x4000);
	if ((flags & 0x2000) && (flags & 0x1000) && (flags & 4) != 1) {
		if (m_unk0x284) {
			if (!FUN_004f5d60()->VTable0x04((cUnk0x4e7f10*) m_unk0x284)) {
				m_unk0x284->FUN_004e8090();
				m_unk0x284->FUN_004e82b0();
			}
		}
		m_unk0x18c &= ~0x2000;
	}
}

// FUNCTION: LEGORACERS2 0x4c1ee0
cSkeleton::cSkeleton(sSkeletonDesc* p_desc)
	: cUnk0x5308d0(9, p_desc), m_unk0x1e4(0), m_params(*p_desc->FUN_inline_Params())
{
	m_unk0x18c = 0;
}

// FUNCTION: LEGORACERS2 0x4c1f40
int cSkeleton::VTable0x50()
{
	return sizeof(cSkeleton);
}

// FUNCTION: LEGORACERS2 0x4c1f50
void cSkeleton::FUN_004a2f10()
{
	sSkelBone* bones;

	if ((m_flags & 0x800000) == 0) {
		cFile file((const char*) &m_params, 0, 0);
		int size = file.FUN_004a22c0();
		sSkelFileHeader* header = (sSkelFileHeader*) cMemManager::GetInstance()->FUN_004a40d0(size, "skeleton buffer space");
		file.FUN_004a2290(header, size, 1);

		m_unk0x190 = header->m_numBones;
		m_unk0x198 = header->m_root;
		bones = new sSkelBone[m_unk0x190];
		m_unk0x194 = bones;

		const short* entry = (const short*) ((char*) header + header->m_boneOffset);
		for (int i = m_unk0x190; i > 0; i--) {
			bones->FUN_004f60f0(entry, this);
			bones++;
			entry += 0x10;
		}

		m_unk0x1e4 = new cAnimMaster((sAnimOwner*) this, header);
		m_unk0x1e4->FUN_004a2f10();
		m_unk0x1e4->m_flags |= 0x400000;

		cMemManager::GetInstance()->Free(header);
	}

	cGeneralMobile::FUN_004a2f10();
	m_unk0x18c &= ~1;
	m_unk0x1ec = FUN_inline_Vec3(0, 0, 0);
	m_unk0x1f8 = FUN_inline_Vec3(0, 0, 0);
	FUN_004c22c0();

	m_unk0x284 = (cUnk0x284*) m_unk0x48->m_unk0x08->m_unk0x18;
	if (m_unk0x284) {
		m_unk0x284->m_unk0x00 = (int) this;
		m_unk0x284->m_unk0x14 = 1;
		m_unk0x18c |= 0x1000;
	}

	if (m_unk0x198 > 0) {
		sSkelBone* root = &m_unk0x194[m_unk0x198];
		sMatrix33 matrix;
		matrix.FUN_004a4d30(&root->m_worldRot);
		sVec3F axis(matrix.m_m[0][0], matrix.m_m[1][0], matrix.m_m[2][0]);

		sQuat parentInv = root->m_parent->m_worldRot;
		parentInv.m_x = -parentInv.m_x;
		parentInv.m_y = -parentInv.m_y;
		parentInv.m_z = -parentInv.m_z;
		sMatrix33 parentMatrix;
		parentMatrix.FUN_004a4d30(&parentInv);
		axis.FUN_004a4e00(parentMatrix);

		m_unk0x1a8 = axis;
		m_unk0x1cc = 0.0f;
		m_unk0x1b8 = 0.0f;
		m_unk0x1b4 = 0;
		m_unk0x1d0 = 0;
		m_unk0x19c = FUN_inline_Vec3(0, 0, 0);
		m_unk0x1bc = FUN_inline_QuatVW(FUN_inline_Vec3(0, 0, 0), 1.0f);
	}
}

// FUNCTION: LEGORACERS2 0x4c2280
void cSkeleton::FUN_004a2fe0()
{
	cGeneralMobile::FUN_004a2fe0();
	m_unk0x1e4->FUN_004a2fe0();
	delete m_unk0x1e4;
	delete m_unk0x194;
}

// FUNCTION: LEGORACERS2 0x4c22c0
void cSkeleton::FUN_004c22c0()
{
	sSkelBone* bones = m_unk0x194;
	sVec3 offset = bones[0].m_offset;
	sQuat rot = bones[0].m_rot;
	offset.m_x += m_unk0x1ec.m_x;
	offset.m_y += m_unk0x1ec.m_y;
	offset.m_z += m_unk0x1ec.m_z;
	bones[0].m_worldRot = rot;
	bones[0].m_worldPos = offset;
	sVec3 pos = offset;

	int i = 1;
	if (m_unk0x190 > i) {
		sSkelBone* bone = bones;
		do {
			bone++;
			offset = bone->m_offset;
			if (bone->m_parentIndex != i - 1) {
				sSkelBone* parent = &m_unk0x194[bone->m_parentIndex];
				rot = parent->m_worldRot;
				pos = parent->m_worldPos;
			}
			sMatrix33 matrix;
			matrix.FUN_004a4d30(&rot);
			offset.FUN_004a4e00(matrix);
			offset.m_x = pos.m_x + offset.m_x;
			offset.m_y = pos.m_y + offset.m_y;
			offset.m_z = pos.m_z + offset.m_z;
			rot.FUN_004a5500(bone->m_rot);
			i++;
			bone->m_worldRot = rot;
			bone->m_worldPos = offset;
			pos = offset;
		} while (i < m_unk0x190);
	}
}

// FUNCTION: LEGORACERS2 0x4c24b0
void cSkeleton::FUN_004c24b0(const sVec3* p_vec)
{
	m_unk0x288 = *p_vec;
	m_unk0x18c |= 0x20000;
}

// The body's +0xfc vector through an accessor (the PS2 build lists an inline cMobilePhysics::GetVel; that it is
// this member is UNVERIFIED). File-local: a cMobileBody member moved ties in hudgraphics 0x4360d0 (G10).
static inline sVec3& FUN_inline_GetVel(cMobileBody* p_body)
{
	return p_body->m_unk0xfc;
}

// The sum of two vectors as a new vector (Vector operator+).
static inline sVec3 FUN_inline_Sum(const sVec3& p_a, const sVec3& p_b)
{
	sVec3 sum = p_a;
	sum += p_b;
	return sum;
}

// FUNCTION: LEGORACERS2 0x4c24e0
int cSkeleton::VTable0x20()
{
	if (!(m_unk0x18c & 0x400)) {
		if (m_unk0x18c & 0x40000) {
			m_unk0x18c &= ~0x40000;
			FUN_inline_GetVel(FUN_inline_MobileBody()) = FUN_inline_Vec3(0, 0, 0);
		}

		if (m_unk0x18c & 0x20000) {
			FUN_inline_GetVel(FUN_inline_MobileBody()) = FUN_inline_Sum(FUN_inline_GetVel(FUN_inline_MobileBody()), m_unk0x288);
			m_unk0x18c &= ~0x20000;
		}

		return cMobileBody::FUN_004a67b0();
	}

	if (!(m_unk0x18c & 0x10000)) {
		m_unk0x18c |= 0x10000;
		sVec3* p = cObject::m_unk0x54->GetPos();
		m_unk0x298 = *p;
		m_unk0x294 = 0;
	}

	cMobileBody* body = FUN_inline_MobileBody();
	sVec3 pos = *body->GetPos();
	sVec3 vel = m_unk0x1f8;
	sMatrix33 matrix;
	matrix.FUN_004a4d30(body->GetRot());
	vel.FUN_004a4e00(matrix);
	vel *= g_unk0x5790d4;
	pos += vel;
	cObject::m_unk0x54->SetPos(&pos);
	return 1;
}

// FUNCTION: LEGORACERS2 0x4c26e0
void cSkeleton::FUN_004c26e0(int p_a)
{
	if (m_unk0x198 >= 0) {
		if (p_a) {
			sQuat q;
			(sVec3&) q = sVec3F(0.0f, 0.0f, 0.0f);
			q.m_w = 1.0f;
			m_unk0x1bc = q;
			m_unk0x1b4 = 1;
			m_unk0x1cc = 1.0f;
			return;
		}
		m_unk0x1b4 = 0;
	}
}

// FUNCTION: LEGORACERS2 0x4c26c0
int cSkeleton::VTable0x24()
{
	if (!(m_unk0x18c & 0x400)) {
		return FUN_004a6620();
	}

	return 0;
}

// FUNCTION: LEGORACERS2 0x4c2770
void cSkeleton::FUN_004c2770(float p_angle)
{
	m_unk0x1b8 = (float) cos((g_skeletonPi * p_angle) * 0.0055555557f);
}

// FUNCTION: LEGORACERS2 0x4c2790
void cSkeleton::FUN_004c2790(float p_time)
{
	if (m_unk0x198 < 0) {
		return;
	}

	sSkelBone* root = &m_unk0x194[m_unk0x198];
	sSkelBone* parent = &m_unk0x194[root->m_parentIndex];
	cMobileBody* body = (cMobileBody*) ((char*) this + 0x58);

	sVec3 target = m_unk0x19c;
	target -= *body->GetPos();

	sQuat inv = *body->GetRot();
	inv.m_x = -inv.m_x;
	inv.m_y = -inv.m_y;
	inv.m_z = -inv.m_z;
	sMatrix33 matrix;
	matrix.FUN_004a4d30(&inv);
	target.FUN_004a4e00(matrix);

	sQuat result;
	*(sVec3*) &result = FUN_inline_Vec3(0, 0, 0);
	result.m_w = 1.0f;

	sQuat parentInv = parent->m_worldRot;
	parentInv.m_x = -parentInv.m_x;
	parentInv.m_y = -parentInv.m_y;
	parentInv.m_z = -parentInv.m_z;
	matrix.FUN_004a4d30(&parentInv);
	target.FUN_004a4e00(matrix);
	target.FUN_004a4c80();

	result.FUN_004a5850(target, sVec3C(0.0f, 0.0f, 0.0f), m_unk0x1a8, 1);

	sVec3C forward(0.0f, 0.0f, 1.0f);
	matrix.FUN_004a4d30(&parentInv);
	forward.FUN_004a4e00(matrix);

	float dot = target.FUN_inline_Dot(forward);
	if (dot < m_unk0x1b8) {
		if (m_unk0x1d0 & 1) {
			m_unk0x1cc = 0.0f;
			m_unk0x1d0 &= ~1;
		}

		float t = m_unk0x1cc;
		if (t < 1.0f) {
			sQuat from = root->m_rot;
			sQuat last = m_unk0x1bc;
			result.FUN_004a5780(from, last, t);
			m_unk0x1cc = p_time + m_unk0x1cc;
		}
		else {
			result = root->m_rot;
		}
	}
	else if (m_unk0x1cc > 0.0f) {
		m_unk0x1cc = m_unk0x1cc - p_time;
		if (m_unk0x1cc < 0.0f) {
			m_unk0x1cc = 0.0f;
		}
		sQuat last = m_unk0x1bc;
		sQuat current = result;
		result.FUN_004a5780(last, current, m_unk0x1cc);
	}

	root->m_rot = result;
	root->FUN_004f61a0();
	m_unk0x1bc = result;
	m_unk0x1d4 = result;
}

// A matrix column as a vector, and back (file-local: the original copies the columns through vector temporaries).
// A vector built from three floats.
struct sSkelVec3 : public sVec3 {
	sSkelVec3(float p_x, float p_y, float p_z)
	{
		m_x = p_x;
		m_y = p_y;
		m_z = p_z;
	}
};

static inline void FUN_inline_SkelSetColumn(sMatrix33& p_m, int p_c, const sVec3& p_v)
{
	p_m.FUN_inline_SetColumn(p_c, p_v.m_x, p_v.m_y, p_v.m_z);
}

// FUNCTION: LEGORACERS2 0x4c2b60
void cSkeleton::FUN_004c2b60(sVec3* p_pos, sQuat* p_rot)
{
	cMobileBody* body = (cMobileBody*) ((char*) this + 0x58);

	sQuat bodyRot = *body->GetRot();
	sSkelBone* root = &m_unk0x194[m_unk0x198];
	sQuat boneRot = root->m_worldRot;
	sQuat combined = bodyRot;
	combined.FUN_004a5500(boneRot);

	sVec3 offset = root->m_worldPos;
	sMatrix33 matrix;
	matrix.FUN_004a4d30(&bodyRot);
	offset.FUN_004a4e00(matrix);
	sVec3* pos = body->GetPos();
	offset.m_x += pos->m_x;
	offset.m_y += pos->m_y;
	offset.m_z += pos->m_z;

	sMatrix33 m;
	m.FUN_004a4d30(&combined);
	sSkelVec3 c0(m.m_m[0][0], m.m_m[1][0], m.m_m[2][0]);
	sSkelVec3 c1(m.m_m[0][1], m.m_m[1][1], m.m_m[2][1]);
	sSkelVec3 c2(m.m_m[0][2], m.m_m[1][2], m.m_m[2][2]);
	c2 *= -1.0f;
	FUN_inline_SkelSetColumn(m, 0, c1);
	FUN_inline_SkelSetColumn(m, 1, c0);
	FUN_inline_SkelSetColumn(m, 2, c2);
	sQuat q;
	q.FUN_004a55f0(m);

	*p_pos = offset;
	p_rot->FUN_004a55f0(m);
}

// FUNCTION: LEGORACERS2 0x4c2d90
cObject* cSkeletonFactory::FUN_004a3e60(int p_unused, sObjectDesc* p_desc)
{
	return new cSkeleton((sSkeletonDesc*) p_desc);
}

// FUNCTION: LEGORACERS2 0x4c2dc0
int cSkeletonFactory::VTable0x0c(void* p_aV, int* p_bV, int p_c, unsigned int p_dV)
{
	int p_a = (int) p_aV;
	int p_b = (int) p_bV;
	int p_d = (int) p_dV;
	if (p_c == 0) {
		if (*(int*) p_b == 0x1f8) {
			*(int*) p_b = 0x1f0;
			return 1;
		}

		if (*(int*) p_b == 0x1f0) {
			return 1;
		}
	}

	return 0;
}
