#include "hullmodel.h"

#include "asmmem.h"
#include "maths.h"

// Compilation unit 0x4faae0 - 0x4fae00: writing a node of the collision geometry tree out as a
// packed block (the inverse of hullnode.cpp). Starts with the compiler-generated initialiser of
// this unit's DOUBLE_PI (0x6f9970) at 0x4faae0 / 0x4faaf0.

// FUNCTION: LEGORACERS2 0x4fab00
char* cUnk0x4fa8f0::Write(char* p_dst, int& p_size, int p_arg)
{
	void* dst;
	int count;

	p_size = 0;
	dst = p_dst;
	count = 0x50;
	COPY_VARS(dst, this, count, copy);
	((cCollisionShell*) p_dst)->m_unk0x4c = 0;
	p_size += 0x50;
	char* next = m_unk0x04.Write(p_dst + sizeof(cCollisionShell), p_size, p_arg);
	return m_unk0x38.FUN_004fa670(next, p_size, p_arg);
}

// FUNCTION: LEGORACERS2 0x4fab80
char* scShape::Write(char* p_dst, int& p_size, int p_arg)
{
	char* dst = p_dst;
	int count;
	const void* src;

	if (m_unk0x00) {
		const void* src0;
		count = 0x100; src0 = m_unk0x00;
		COPY_VARS(dst, src0, count, copy0);
		dst += 0x100;
		p_size += 0x100;
	}

	if (m_unk0x04) {
		count = 0x14; src = m_unk0x04;
		COPY_VARS(dst, src, count, copy1);
		dst += 0x14;
		p_size += 0x14;
	}

	count = m_unk0x10 * 0x14;
	src = m_unk0x08;
	COPY_VARS(dst, src, count, copy2);
	dst += count;
	p_size += count;

	count = m_unk0x14 * 0x3c;
	src = m_unk0x0c;
	COPY_VARS(dst, src, count, copy3);
	dst += count;
	p_size += count;

	if (m_unk0x00) {
		dst = m_unk0x00->Write(dst, p_size, p_arg);
	}

	if (m_unk0x04) {
		dst = m_unk0x04->FUN_004fade0(dst, p_size, p_arg);
	}

	return dst;
}

// FUNCTION: LEGORACERS2 0x4facd0
char* scAABBtree::Write(char* p_dst, int& p_size, int p_arg)
{
	char* dst = p_dst;
	int count = m_unk0x04 * 2;
	COPY_ASM(dst, m_unk0x00, count, copy);
	p_size += count;
	return m_mesh.Write(p_dst + count, p_size, p_arg);
}

// FUNCTION: LEGORACERS2 0x4fad30
char* scTerrain::FUN_004fad30(char* p_base)
{
	return m_mesh.Read(p_base);
}

// FUNCTION: LEGORACERS2 0x4fad40
char* scMesh::Write(char* p_dst, int& p_size, int p_arg)
{
	char* dst = p_dst;
	int count = m_numTris * 0x1c;
	const void* src = m_tris;
	COPY_VARS(dst, src, count, copy0);
	dst += count;
	p_size += count;

	count = m_numVerts * 0x18;
	p_dst = (char*) m_verts;
	COPY_VARS(dst, p_dst, count, copy1);
	p_size += count;
	return dst + count;
}

// FUNCTION: LEGORACERS2 0x4fade0
char* scTerrain::FUN_004fade0(char* p_dst, int& p_size, int p_arg)
{
	return m_mesh.Write(p_dst, p_size, p_arg);
}
