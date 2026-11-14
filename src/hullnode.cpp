#include "hullmodel.h"

#include "maths.h"

// Compilation unit 0x4fa8d0 - 0x4faae0: unpacking of one node of the collision geometry tree.
// Starts with the compiler-generated initialiser of this unit's g_twoPi (0x6f996c) at 0x4fa8d0 /
// 0x4fa8e0.

// FUNCTION: LEGORACERS2 0x4fa8f0
int cUnk0x4fa8f0::FUN_004fa8f0(int p_base)
{
	*(int*) (p_base + 0x4c) = 0;
	if (m_unk0x00 != 0x82) {
		return 0;
	}

	int end = m_unk0x04.FUN_004fa930(p_base + 0x50);
	return m_unk0x38.FUN_004fa790(end);
}

// FUNCTION: LEGORACERS2 0x4fa930
int cUnk0x4f9100::FUN_004fa930(int p_base)
{
	if (m_unk0x00) {
		m_unk0x00 = (cUnk0x4fa9a0*) p_base;
		p_base += 0x100;
	}

	if (m_unk0x04) {
		m_unk0x04 = (cUnk0x4faef0*) p_base;
		p_base += 0x14;
	}

	m_unk0x08 = (sUnk0x14*) (m_unk0x10 ? p_base : 0);
	int next = p_base + m_unk0x10 * 0x14;
	m_unk0x0c = (cUnk0x505300*) (m_unk0x14 ? next : 0);
	int end = next + m_unk0x14 * 0x3c;
	if (m_unk0x00) {
		end = m_unk0x00->FUN_004fa9a0(end);
	}

	if (m_unk0x04) {
		end = m_unk0x04->FUN_004fad30(end);
	}

	return end;
}

// FUNCTION: LEGORACERS2 0x4fa9a0
int cUnk0x4fa9a0::FUN_004fa9a0(int p_base)
{
	m_unk0x00 = (unsigned short*) (m_unk0x04 ? p_base : 0);
	int end = m_mesh.FUN_004faa90(p_base + m_unk0x04 * 2);
	FUN_00508ee0();
	return end;
}

// FUNCTION: LEGORACERS2 0x4fa9e0
void sHullTriangle::FUN_004fa9e0(sHullVertex* p_new, sHullVertex* p_old)
{
	m_verts[0] = p_new + (m_verts[0] - p_old);
	m_verts[1] = p_new + (m_verts[1] - p_old);
	m_verts[2] = p_new + (m_verts[2] - p_old);
}

// FUNCTION: LEGORACERS2 0x4faa50
void cUnk0x4fb040::FUN_004faa50(sHullVertex* p_old)
{
	for (int i = 0; i < m_numTris; i++) {
		m_tris[i].FUN_004fa9e0(m_verts, p_old);
	}
}

// FUNCTION: LEGORACERS2 0x4faa90
int cUnk0x4fb040::FUN_004faa90(int p_base)
{
	m_tris = (sHullTriangle*) (m_numTris ? p_base : 0);
	int next = p_base + m_numTris * 0x1c;
	sHullVertex* old = m_verts;
	m_verts = (sHullVertex*) (m_numVerts ? next : 0);
	int size = m_numVerts * 0x18;
	FUN_004faa50(old);
	return size + next;
}
