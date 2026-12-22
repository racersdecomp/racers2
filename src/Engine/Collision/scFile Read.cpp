#include "Engine/Collision/Hull Model.h"

#include "Engine/Core/maths.h"

// Compilation unit 0x4fa8d0 - 0x4faae0: unpacking of one node of the collision geometry tree.
// Starts with the compiler-generated initialiser of this unit's TWOPI (0x6f996c) at 0x4fa8d0 /
// 0x4fa8e0.

// FUNCTION: LEGORACERS2 0x4fa8f0
char* cCollisionShell::Read(char* p_base)
{
	((cCollisionShell*) p_base)->m_pUserData = 0;
	if (m_Type != 0x82) {
		return 0;
	}

	char* end = m_Shape.Read(p_base + sizeof(cCollisionShell));
	return m_Childs.Read(end);
}

// FUNCTION: LEGORACERS2 0x4fa930
char* scShape::Read(char* p_base)
{
	if (m_pTree) {
		m_pTree = (scAABBtree*) p_base;
		p_base += 0x100;
	}

	if (m_pTerrain) {
		m_pTerrain = (scTerrain*) p_base;
		p_base += 0x14;
	}

	m_pSpheres = (scSphere*) (m_numSpheres ? p_base : 0);
	char* next = p_base + m_numSpheres * 0x14;
	m_pBoxes = (scOBox*) (m_numBoxes ? next : 0);
	char* end = next + m_numBoxes * 0x3c;
	if (m_pTree) {
		end = m_pTree->Read(end);
	}

	if (m_pTerrain) {
		end = m_pTerrain->Read(end);
	}

	return end;
}

// FUNCTION: LEGORACERS2 0x4fa9a0
char* scAABBtree::Read(char* p_base)
{
	m_pNodes = (unsigned short*) (m_numNodeWords ? p_base : 0);
	char* end = m_Mesh.Read(p_base + m_numNodeWords * 2);
	GetSubdivisionInfo();
	return end;
}

// FUNCTION: LEGORACERS2 0x4fa9e0
void scTriangle::ResetIndices(scVertex* p_new, scVertex* p_old)
{
	m_Verts[0] = p_new + (m_Verts[0] - p_old);
	m_Verts[1] = p_new + (m_Verts[1] - p_old);
	m_Verts[2] = p_new + (m_Verts[2] - p_old);
}

// FUNCTION: LEGORACERS2 0x4faa50
void scMesh::ResetTriangleIndices(scVertex* p_old)
{
	for (int i = 0; i < m_numTris; i++) {
		m_pTris[i].ResetIndices(m_pVerts, p_old);
	}
}

// FUNCTION: LEGORACERS2 0x4faa90
char* scMesh::Read(char* p_base)
{
	m_pTris = (scTriangle*) (m_numTris ? p_base : 0);
	char* next = p_base + m_numTris * 0x1c;
	scVertex* old = m_pVerts;
	m_pVerts = (scVertex*) (m_numVerts ? next : 0);
	int size = m_numVerts * 0x18;
	ResetTriangleIndices(old);
	return size + next;
}
