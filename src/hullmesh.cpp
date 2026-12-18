#include "hullmodel.h"
#include "collisiongrid.h" // cCollisionInfo
#include "sphere.h"
// LIB-PULL-PAD (op203, track LIB-LINK; temporary scaffolding): the original pulls unk511ff0.obj from the engine library at
// this point of the undefined-symbol walk (original order codebook.c, unk511ff0, mapping0.c), so one of this unit's ORIGINAL references (discarded by /OPT:REF) named a
// symbol of it. Which one is not recoverable yet; this directive stands in for it. Delete it when the real reference lands.
#pragma comment(linker, "/include:?Unk511ff0LinkAnchor@@YAXXZ")

#include "maths.h"
#include "memmanager.h"

// Compilation unit 0x4fb020 - 0x4fb4d0: the triangle mesh of a collision hull. Starts with the
// compiler-generated initialiser of this unit's DOUBLE_PI (0x6f9978) at 0x4fb020 / 0x4fb030.

// The triangle array most recently walked by this unit; read by the triangle code (0x50b4a0 ...).
// GLOBAL: LEGORACERS2 0x6ff018
scTriangle* pTrianglesArray;

// FUNCTION: LEGORACERS2 0x4fb040
void scMesh::Reset()
{
	m_pTris = 0;
	m_pVerts = 0;
	m_numTris = 0;
	m_numVerts = 0;
}

// FUNCTION: LEGORACERS2 0x4fb050
void scMesh::Delete()
{
	if (m_pVerts) {
		delete m_pVerts;
	}

	if (m_pTris) {
		delete m_pTris;
	}

	Reset();
}

// FUNCTION: LEGORACERS2 0x4fb080
void scMesh::Allocate(int p_numVerts, int p_numTris)
{
	Delete();
	m_pTris = new scTriangle[p_numTris];
	m_pVerts = new scVertex[p_numVerts];
}

// FUNCTION: LEGORACERS2 0x4fb180
int scMesh::Intersect(scSphere& p_sphere, const scList16& p_cell, scColl& p_coll)
{
	pTrianglesArray = m_pTris;
	int hit = 0;
	unsigned short* node = (unsigned short*) (p_cell.m_pPool + p_cell.m_First);
	if (node != p_cell.m_pEnd) {
		do {
			scTriangle* tri = &m_pTris[node[0]];
			float dist = tri->m_Normal.m_z * p_sphere.m_Centre.m_z + tri->m_Normal.m_y * p_sphere.m_Centre.m_y +
					  tri->m_Normal.m_x * p_sphere.m_Centre.m_x - tri->m_D;
			float absDist = dist;
			unsigned int bits = *(unsigned int*) &absDist;
			bits &= 0x7fffffff;
			absDist = *(float*) &bits;
			if (absDist < p_sphere.m_Radius && tri->Intersect(p_sphere, dist, p_coll)) {
				hit = 1;
			}

			node = (unsigned short*) (node[1] + p_cell.m_pPool);
		} while (node != p_cell.m_pEnd);
	}

	return hit;
}

// FUNCTION: LEGORACERS2 0x4fb240
int scMesh::Intersect(scOBox& p_box, const scList16& p_cell, scColl& p_coll)
{
	pTrianglesArray = m_pTris;
	int hit = 0;
	unsigned short* node = (unsigned short*) (p_cell.m_pPool + p_cell.m_First);
	while (node != p_cell.m_pEnd) {
		int triIndex = node[0];
		if (m_pTris[triIndex].Intersect(p_box, p_coll)) {
			hit = 1;
		}

		node = (unsigned short*) (node[1] + p_cell.m_pPool);
	}

	return hit;
}

// FUNCTION: LEGORACERS2 0x4fb2c0
int scMesh::Intersect(scSphere& p_sphere, scColl& p_coll)
{
	if (!m_numTris) {
		return 0;
	}

	pTrianglesArray = m_pTris;
	scTriangle* tri = m_pTris;
	int hit = 0;
	scTriangle* end = tri + m_numTris;
	if (tri != end) {
		float* plane = &tri->m_Normal.m_y;
		do {
			float nz = plane[1];
			float dist = nz * p_sphere.m_Centre.m_z + plane[-1] * p_sphere.m_Centre.m_x + plane[0] * p_sphere.m_Centre.m_y - plane[2];
			float absDist = dist;
			unsigned int bits = *(unsigned int*) &absDist;
			bits &= 0x7fffffff;
			absDist = *(float*) &bits;
			if (absDist < p_sphere.m_Radius && tri->Intersect(p_sphere, dist, p_coll)) {
				hit = 1;
			}

			tri++;
			plane += 7;
		} while (tri != end);
	}

	return hit;
}

// FUNCTION: LEGORACERS2 0x4fb380
int scMesh::Intersect(scOBox& p_box, scColl& p_coll)
{
	if (!m_numTris) {
		return 0;
	}

	pTrianglesArray = m_pTris;
	int hit = 0;
	scTriangle* end = m_pTris + m_numTris;
	for (scTriangle* tri = m_pTris; tri != end; tri++) {
		if (tri->Intersect(p_box, p_coll)) {
			hit = 1;
		}
	}

	return hit;
}

// FUNCTION: LEGORACERS2 0x4fb3e0
int scMesh::RayIntersect(const Vector& p_origin, const Vector& p_dir, cCollisionInfo& p_out, const scList16& p_cell)
{
	int hit = 0;
	pTrianglesArray = m_pTris;
	unsigned short* node = (unsigned short*) (p_cell.m_pPool + p_cell.m_First);
	while (node != p_cell.m_pEnd) {
		int i = node[0];
		if (m_pTris[i].RayIntersect(p_origin, p_dir, p_out)) {
			hit = 1;
		}

		node = (unsigned short*) (node[1] + p_cell.m_pPool);
	}

	return hit;
}

// FUNCTION: LEGORACERS2 0x4fb460
int scMesh::RayIntersect(const Vector& p_start, const Vector& p_dir, cCollisionInfo& p_hit)
{
	if (!m_numTris) {
		return 0;
	}

	pTrianglesArray = m_pTris;
	int hit = 0;
	scTriangle* end = m_pTris + m_numTris;
	for (scTriangle* tri = m_pTris; tri != end; tri++) {
		if (tri->RayIntersect(p_start, p_dir, p_hit)) {
			hit = 1;
		}
	}

	return hit;
}
