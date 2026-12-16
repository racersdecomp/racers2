#include "hullmodel.h"

#include "maths.h"

// Compilation unit 0x4fa8d0 - 0x4faae0: unpacking of one node of the collision geometry tree.
// Starts with the compiler-generated initialiser of this unit's DOUBLE_PI (0x6f996c) at 0x4fa8d0 /
// 0x4fa8e0.

// FUNCTION: LEGORACERS2 0x4fa8f0
char* cUnk0x4fa8f0::Read(char* p_base)
{
	((cCollisionShell*) p_base)->m_unk0x4c = 0;
	if (m_unk0x00 != 0x82) {
		return 0;
	}

	char* end = m_unk0x04.Read(p_base + sizeof(cCollisionShell));
	return m_unk0x38.Read(end);
}

// FUNCTION: LEGORACERS2 0x4fa930
char* scShape::Read(char* p_base)
{
	if (m_unk0x00) {
		m_unk0x00 = (scAABBtree*) p_base;
		p_base += 0x100;
	}

	if (m_unk0x04) {
		m_unk0x04 = (scTerrain*) p_base;
		p_base += 0x14;
	}

	m_unk0x08 = (scSphere*) (m_unk0x10 ? p_base : 0);
	char* next = p_base + m_unk0x10 * 0x14;
	m_unk0x0c = (scOBox*) (m_unk0x14 ? next : 0);
	char* end = next + m_unk0x14 * 0x3c;
	if (m_unk0x00) {
		end = m_unk0x00->Read(end);
	}

	if (m_unk0x04) {
		end = m_unk0x04->FUN_004fad30(end);
	}

	return end;
}

// FUNCTION: LEGORACERS2 0x4fa9a0
char* scAABBtree::Read(char* p_base)
{
	m_unk0x00 = (unsigned short*) (m_unk0x04 ? p_base : 0);
	char* end = m_mesh.Read(p_base + m_unk0x04 * 2);
	GetSubdivisionInfo();
	return end;
}

// FUNCTION: LEGORACERS2 0x4fa9e0
void scTriangle::ResetIndices(sHullVertex* p_new, sHullVertex* p_old)
{
	m_verts[0] = p_new + (m_verts[0] - p_old);
	m_verts[1] = p_new + (m_verts[1] - p_old);
	m_verts[2] = p_new + (m_verts[2] - p_old);
}

// FUNCTION: LEGORACERS2 0x4faa50
void scMesh::ResetTriangleIndices(sHullVertex* p_old)
{
	for (int i = 0; i < m_numTris; i++) {
		m_tris[i].ResetIndices(m_verts, p_old);
	}
}

// FUNCTION: LEGORACERS2 0x4faa90
char* scMesh::Read(char* p_base)
{
	m_tris = (scTriangle*) (m_numTris ? p_base : 0);
	char* next = p_base + m_numTris * 0x1c;
	sHullVertex* old = m_verts;
	m_verts = (sHullVertex*) (m_numVerts ? next : 0);
	int size = m_numVerts * 0x18;
	ResetTriangleIndices(old);
	return size + next;
}
