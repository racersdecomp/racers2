#include "hullmodel.h"

#include "asmmem.h"
#include "maths.h"

// Compilation unit 0x4faae0 - 0x4fae00: writing a node of the collision geometry tree out as a
// packed block (the inverse of hullnode.cpp). Starts with the compiler-generated initialiser of
// this unit's g_twoPi (0x6f9970) at 0x4faae0 / 0x4faaf0.

// FUNCTION: LEGORACERS2 0x4fab00
int cUnk0x4fa8f0::FUN_004fab00(int p_dst, int* p_size, int p_arg)
{
	void* dst;
	int count;

	*p_size = 0;
	dst = (void*) p_dst;
	count = 0x50;
	COPY_VARS(dst, this, count, copy);
	*(int*) (p_dst + 0x4c) = 0;
	*p_size += 0x50;
	int next = m_unk0x04.FUN_004fab80(p_dst + 0x50, p_size, p_arg);
	return m_unk0x38.FUN_004fa670(next, p_size, p_arg);
}

// FUNCTION: LEGORACERS2 0x4fab80
int cUnk0x4f9100::FUN_004fab80(int p_dst, int* p_size, int p_arg)
{
	int dst = p_dst;
	int count;
	const void* src;

	if (m_unk0x00) {
		const void* src0;
		count = 0x100; src0 = m_unk0x00;
		COPY_VARS(dst, src0, count, copy0);
		dst += 0x100;
		*p_size += 0x100;
	}

	if (m_unk0x04) {
		count = 0x14; src = m_unk0x04;
		COPY_VARS(dst, src, count, copy1);
		dst += 0x14;
		*p_size += 0x14;
	}

	count = m_unk0x10 * 0x14;
	src = m_unk0x08;
	COPY_VARS(dst, src, count, copy2);
	dst += count;
	*p_size += count;

	count = m_unk0x14 * 0x3c;
	src = m_unk0x0c;
	COPY_VARS(dst, src, count, copy3);
	dst += count;
	*p_size += count;

	if (m_unk0x00) {
		dst = m_unk0x00->FUN_004facd0(dst, p_size, p_arg);
	}

	if (m_unk0x04) {
		dst = m_unk0x04->FUN_004fade0(dst, p_size, p_arg);
	}

	return dst;
}

// FUNCTION: LEGORACERS2 0x4facd0
int cUnk0x4fa9a0::FUN_004facd0(int p_dst, int* p_size, int p_arg)
{
	int dst = p_dst;
	int count = m_unk0x04 * 2;
	COPY_ASM(dst, m_unk0x00, count, copy);
	*p_size += count;
	return m_mesh.FUN_004fad40(p_dst + count, p_size, p_arg);
}

// FUNCTION: LEGORACERS2 0x4fad30
int cUnk0x4faef0::FUN_004fad30(int p_base)
{
	return m_mesh.FUN_004faa90(p_base);
}

// FUNCTION: LEGORACERS2 0x4fad40
int cUnk0x4fb040::FUN_004fad40(int p_dst, int* p_size, int p_arg)
{
	int dst = p_dst;
	int count = m_numTris * 0x1c;
	const void* src = m_tris;
	COPY_VARS(dst, src, count, copy0);
	dst += count;
	*p_size += count;

	count = m_numVerts * 0x18;
	p_dst = (int) m_verts;
	COPY_VARS(dst, p_dst, count, copy1);
	*p_size += count;
	return dst + count;
}

// FUNCTION: LEGORACERS2 0x4fade0
int cUnk0x4faef0::FUN_004fade0(int p_dst, int* p_size, int p_arg)
{
	return m_mesh.FUN_004fad40(p_dst, p_size, p_arg);
}
