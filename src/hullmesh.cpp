#include "hullmodel.h"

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
	m_tris = 0;
	m_verts = 0;
	m_numTris = 0;
	m_numVerts = 0;
}

// FUNCTION: LEGORACERS2 0x4fb050
void scMesh::FUN_004fb050()
{
	if (m_verts) {
		delete m_verts;
	}

	if (m_tris) {
		delete m_tris;
	}

	Reset();
}

// FUNCTION: LEGORACERS2 0x4fb080
void scMesh::FUN_004fb080(int p_numVerts, int p_numTris)
{
	FUN_004fb050();
	m_tris = new scTriangle[p_numTris];
	m_verts = new sHullVertex[p_numVerts];
}

// FUNCTION: LEGORACERS2 0x4fb180
int scMesh::FUN_004fb180(float* p_sphere, sTriCell* p_cell, int p_collisions)
{
	pTrianglesArray = m_tris;
	int hit = 0;
	unsigned short* node = (unsigned short*) (p_cell->m_pool + p_cell->m_first);
	if (node != p_cell->m_end) {
		do {
			scTriangle* tri = &m_tris[node[0]];
			float dist = tri->m_normal.m_z * p_sphere[2] + tri->m_normal.m_y * p_sphere[1] +
					  tri->m_normal.m_x * p_sphere[0] - tri->m_d;
			float absDist = dist;
			unsigned int bits = *(unsigned int*) &absDist;
			bits &= 0x7fffffff;
			absDist = *(float*) &bits;
			if (absDist < p_sphere[3] && tri->FUN_0050b4a0(*(scSphere*) p_sphere, dist, *(scColl*) p_collisions)) {
				hit = 1;
			}

			node = (unsigned short*) (node[1] + p_cell->m_pool);
		} while (node != p_cell->m_end);
	}

	return hit;
}

// FUNCTION: LEGORACERS2 0x4fb240
int scMesh::FUN_004fb240(void* p_shape, sTriCell* p_cell, int p_collisions)
{
	pTrianglesArray = m_tris;
	int hit = 0;
	unsigned short* node = (unsigned short*) (p_cell->m_pool + p_cell->m_first);
	while (node != p_cell->m_end) {
		int triIndex = node[0];
		if (m_tris[triIndex].FUN_0050c410(*(scOBox*) p_shape, *(scColl*) p_collisions)) {
			hit = 1;
		}

		node = (unsigned short*) (node[1] + p_cell->m_pool);
	}

	return hit;
}

// FUNCTION: LEGORACERS2 0x4fb2c0
int scMesh::FUN_004fb2c0(float* p_sphere, int p_collisions)
{
	if (!m_numTris) {
		return 0;
	}

	pTrianglesArray = m_tris;
	scTriangle* tri = m_tris;
	int hit = 0;
	scTriangle* end = tri + m_numTris;
	if (tri != end) {
		float* plane = &tri->m_normal.m_y;
		do {
			float nz = plane[1];
			float dist = nz * p_sphere[2] + plane[-1] * p_sphere[0] + plane[0] * p_sphere[1] - plane[2];
			float absDist = dist;
			unsigned int bits = *(unsigned int*) &absDist;
			bits &= 0x7fffffff;
			absDist = *(float*) &bits;
			if (absDist < p_sphere[3] && tri->FUN_0050b4a0(*(scSphere*) p_sphere, dist, *(scColl*) p_collisions)) {
				hit = 1;
			}

			tri++;
			plane += 7;
		} while (tri != end);
	}

	return hit;
}

// FUNCTION: LEGORACERS2 0x4fb380
int scMesh::FUN_004fb380(void* p_shape, int p_collisions)
{
	if (!m_numTris) {
		return 0;
	}

	pTrianglesArray = m_tris;
	int hit = 0;
	scTriangle* end = m_tris + m_numTris;
	for (scTriangle* tri = m_tris; tri != end; tri++) {
		if (tri->FUN_0050c410(*(scOBox*) p_shape, *(scColl*) p_collisions)) {
			hit = 1;
		}
	}

	return hit;
}

// FUNCTION: LEGORACERS2 0x4fb3e0
int scMesh::RayIntersect(void* p_origin, void* p_dir, void* p_out, sTriCell* p_cell)
{
	int hit = 0;
	pTrianglesArray = m_tris;
	unsigned short* node = (unsigned short*) (p_cell->m_pool + p_cell->m_first);
	while (node != p_cell->m_end) {
		int i = node[0];
		if (m_tris[i].RayIntersect(*(const Vector*) p_origin, *(const Vector*) p_dir, *(sContact*) p_out)) {
			hit = 1;
		}

		node = (unsigned short*) (node[1] + p_cell->m_pool);
	}

	return hit;
}

// FUNCTION: LEGORACERS2 0x4fb460
int scMesh::FUN_004fb460(void* p_start, void* p_dir, void* p_hit)
{
	if (!m_numTris) {
		return 0;
	}

	pTrianglesArray = m_tris;
	int hit = 0;
	scTriangle* end = m_tris + m_numTris;
	for (scTriangle* tri = m_tris; tri != end; tri++) {
		if (tri->RayIntersect(*(const Vector*) p_start, *(const Vector*) p_dir, *(sContact*) p_hit)) {
			hit = 1;
		}
	}

	return hit;
}
