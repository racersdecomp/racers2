#include "hullmodel.h"

#include "maths.h"
#include "memmanager.h"

// Compilation unit 0x4fb020 - 0x4fb4d0: the triangle mesh of a collision hull. Starts with the
// compiler-generated initialiser of this unit's g_twoPi (0x6f9978) at 0x4fb020 / 0x4fb030.

// The triangle array most recently walked by this unit; read by the triangle code (0x50b4a0 ...).
// GLOBAL: LEGORACERS2 0x6ff018
sHullTriangle* pTrianglesArray;

// FUNCTION: LEGORACERS2 0x4fb040
void cUnk0x4fb040::FUN_004fb040()
{
	m_tris = 0;
	m_verts = 0;
	m_numTris = 0;
	m_numVerts = 0;
}

// FUNCTION: LEGORACERS2 0x4fb050
void cUnk0x4fb040::FUN_004fb050()
{
	if (m_verts) {
		delete m_verts;
	}

	if (m_tris) {
		delete m_tris;
	}

	FUN_004fb040();
}

// FUNCTION: LEGORACERS2 0x4fb080
void cUnk0x4fb040::FUN_004fb080(int p_numVerts, int p_numTris)
{
	FUN_004fb050();
	m_tris = new sHullTriangle[p_numTris];
	m_verts = new sHullVertex[p_numVerts];
}

// FUNCTION: LEGORACERS2 0x4fb180
int cUnk0x4fb040::FUN_004fb180(float* p_sphere, sTriCell* p_cell, int p_arg)
{
	pTrianglesArray = m_tris;
	int hit = 0;
	unsigned short* node = (unsigned short*) (p_cell->m_pool + p_cell->m_first);
	if (node != p_cell->m_end) {
		do {
			sHullTriangle* tri = &m_tris[node[0]];
			float d = tri->m_normal.m_z * p_sphere[2] + tri->m_normal.m_y * p_sphere[1] +
					  tri->m_normal.m_x * p_sphere[0] - tri->m_d;
			float a = d;
			unsigned int bits = *(unsigned int*) &a;
			bits &= 0x7fffffff;
			a = *(float*) &bits;
			if (a < p_sphere[3] && tri->FUN_0050b4a0(p_sphere, d, p_arg)) {
				hit = 1;
			}

			node = (unsigned short*) (node[1] + p_cell->m_pool);
		} while (node != p_cell->m_end);
	}

	return hit;
}

// FUNCTION: LEGORACERS2 0x4fb240
int cUnk0x4fb040::FUN_004fb240(void* p_a, sTriCell* p_cell, int p_arg)
{
	pTrianglesArray = m_tris;
	int hit = 0;
	unsigned short* node = (unsigned short*) (p_cell->m_pool + p_cell->m_first);
	while (node != p_cell->m_end) {
		int i = node[0];
		if (m_tris[i].FUN_0050c410(p_a, p_arg)) {
			hit = 1;
		}

		node = (unsigned short*) (node[1] + p_cell->m_pool);
	}

	return hit;
}

// FUNCTION: LEGORACERS2 0x4fb2c0
int cUnk0x4fb040::FUN_004fb2c0(float* p_sphere, int p_arg)
{
	if (!m_numTris) {
		return 0;
	}

	pTrianglesArray = m_tris;
	sHullTriangle* tri = m_tris;
	int hit = 0;
	sHullTriangle* end = tri + m_numTris;
	if (tri != end) {
		float* plane = &tri->m_normal.m_y;
		do {
			float nz = plane[1];
			float d = nz * p_sphere[2] + plane[-1] * p_sphere[0] + plane[0] * p_sphere[1] - plane[2];
			float a = d;
			unsigned int bits = *(unsigned int*) &a;
			bits &= 0x7fffffff;
			a = *(float*) &bits;
			if (a < p_sphere[3] && tri->FUN_0050b4a0(p_sphere, d, p_arg)) {
				hit = 1;
			}

			tri++;
			plane += 7;
		} while (tri != end);
	}

	return hit;
}

// FUNCTION: LEGORACERS2 0x4fb380
int cUnk0x4fb040::FUN_004fb380(void* p_a, int p_arg)
{
	if (!m_numTris) {
		return 0;
	}

	pTrianglesArray = m_tris;
	int hit = 0;
	sHullTriangle* end = m_tris + m_numTris;
	for (sHullTriangle* tri = m_tris; tri != end; tri++) {
		if (tri->FUN_0050c410(p_a, p_arg)) {
			hit = 1;
		}
	}

	return hit;
}

// FUNCTION: LEGORACERS2 0x4fb3e0
int cUnk0x4fb040::FUN_004fb3e0(void* p_a, void* p_b, void* p_c, sTriCell* p_cell)
{
	int hit = 0;
	pTrianglesArray = m_tris;
	unsigned short* node = (unsigned short*) (p_cell->m_pool + p_cell->m_first);
	while (node != p_cell->m_end) {
		int i = node[0];
		if (m_tris[i].FUN_0050bfd0(*(const sVec3*) p_a, *(const sVec3*) p_b, *(sContact*) p_c)) {
			hit = 1;
		}

		node = (unsigned short*) (node[1] + p_cell->m_pool);
	}

	return hit;
}

// FUNCTION: LEGORACERS2 0x4fb460
int cUnk0x4fb040::FUN_004fb460(void* p_a, void* p_b, void* p_c)
{
	if (!m_numTris) {
		return 0;
	}

	pTrianglesArray = m_tris;
	int hit = 0;
	sHullTriangle* end = m_tris + m_numTris;
	for (sHullTriangle* tri = m_tris; tri != end; tri++) {
		if (tri->FUN_0050bfd0(*(const sVec3*) p_a, *(const sVec3*) p_b, *(sContact*) p_c)) {
			hit = 1;
		}
	}

	return hit;
}
