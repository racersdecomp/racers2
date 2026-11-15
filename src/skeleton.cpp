#include "skeleton.h"
#include "unk5370a4.h"

#include <math.h>

// Static initialisers: 0x4c1d80/0x4c1d90 (2 pi, from maths.h); 0x4c2d60/0x4c2d70 build the factory.
// 0x4c1ee0 is the constructor, called (not inlined) from the factory's create function 0x4c2d90.

// GLOBAL: LEGORACERS2 0x5364f4
const float g_skeletonPi = 3.1415927f;

// GLOBAL: LEGORACERS2 0x67a3f8
cSkeletonFactory g_skeletonFactory("cSkeleton");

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
			if (!FUN_004f5d60()->VTable0x04((int) m_unk0x284)) {
				m_unk0x284->FUN_004e8090();
				m_unk0x284->FUN_004e82b0();
			}
		}
		m_unk0x18c &= ~0x2000;
	}
}

// FUNCTION: LEGORACERS2 0x4c1ee0
cSkeleton::cSkeleton(sSkeletonDesc* p_desc)
	: cUnk0x5308d0(9, p_desc)
{
	m_unk0x1e4 = 0;
	m_params = *p_desc->FUN_inline_Params();
	m_unk0x18c = 0;
}

// FUNCTION: LEGORACERS2 0x4c1f40
int cSkeleton::VTable0x50()
{
	return sizeof(cSkeleton);
}

// STUB: LEGORACERS2 0x4c1f50
void cSkeleton::FUN_004a2f10()
{
	// 806 bytes: load the skeleton, allocate the buffer at 0x194 and the object at 0x1e4
}

// FUNCTION: LEGORACERS2 0x4c2280
void cSkeleton::FUN_004a2fe0()
{
	cGeneralMobile::FUN_004a2fe0();
	m_unk0x1e4->VTable0x1c();
	delete m_unk0x1e4;
	delete m_unk0x194;
}

// STUB: LEGORACERS2 0x4c22c0
void cSkeleton::FUN_004c22c0()
{
	// 484 bytes
}

// FUNCTION: LEGORACERS2 0x4c24b0
void cSkeleton::FUN_004c24b0(const sVec3* p_vec)
{
	m_unk0x288 = *p_vec;
	m_unk0x18c |= 0x20000;
}

// STUB: LEGORACERS2 0x4c24e0
int cSkeleton::VTable0x20()
{
	return 0; // 470 bytes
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
	m_unk0x1b8 = (float) cos((g_skeletonPi * p_angle) * g_unk0x530c58);
}

// STUB: LEGORACERS2 0x4c2790
void cSkeleton::FUN_004c2790(float p_time)
{
	// 971 bytes
}

// FUNCTION: LEGORACERS2 0x4c2d90
cObject* cSkeletonFactory::FUN_004a3e60(int p_unused, sObjectDesc* p_desc)
{
	return new cSkeleton((sSkeletonDesc*) p_desc);
}

// FUNCTION: LEGORACERS2 0x4c2dc0
int cSkeletonFactory::VTable0x0c(int p_a, int p_b, int p_c, int p_d)
{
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
