#include "maths.h"
#include "hullhits.h"
#include "sphere.h"

#include <math.h>

// Compilation unit 0x50b480 - 0x50d840: the triangles of a collision hull (sHullTriangle, built in
// hullmesh.cpp) against a sphere, a ray or a box, and the bookkeeping of the contact features the
// search keeps (sHullHits). It opens with the maths.h initialiser (0x50b480 jmp -> 0x50b490, copy at
// 0x6ff01c ...). A found feature is a contact record whose bits 2.. of m_unk0x4a hold the triangle's
// index in the mesh (g_unk0x6ff018 is the mesh's triangle array).

// A float's absolute value by masking the sign bit through an unsigned copy.
inline float FUN_inline_Abs(float p_value)
{
	*(int*) &p_value &= 0x7fffffff;
	return p_value;
}

inline float FUN_inline_AbsBits(float p_x)
{
	unsigned int bits = *(unsigned int*) &p_x & 0x7fffffff;
	return *(float*) &bits;
}

// Cross product helper 0x4d5be0 (this = a x b), defined in occlusion.cpp.
struct sVec3Cross : public sVec3 {
	sVec3Cross* FUN_004d5be0(const sVec3* p_a, const sVec3* p_b);
};

// Marks the record as a feature of the triangle (the shape of all the places that do it).
inline void FUN_inline_SetTriangle(sContact* p_rec, sHullTriangle* p_tri)
{
	p_rec->m_unk0x4a |= 2;
	p_rec->m_unk0x4a = (unsigned short) ((p_tri - g_unk0x6ff018) * 4) | (p_rec->m_unk0x4a & 3);
}

// The sphere against one triangle: p_dist is the distance of the centre from the plane. Adds the
// feature the sphere touches (the face, an edge or a corner) to the hits.
// FUNCTION: LEGORACERS2 0x50b4a0
int sHullTriangle::FUN_0050b4a0(float* p_sphere, float p_dist, int p_arg)
{
	sHullHits* hits = (sHullHits*) p_arg;
	int prev = 2;
	float rem = ((sSphere*) p_sphere)->m_radiusSq - p_dist * p_dist;
	sVec3 rel;
	rel.m_x = p_sphere[0];
	rel.m_y = p_sphere[1];
	rel.m_z = p_sphere[2];
	rel.m_x -= m_verts[2]->m_unk0x00.m_x;
	rel.m_y -= m_verts[2]->m_unk0x00.m_y;
	rel.m_z -= m_verts[2]->m_unk0x00.m_z;
	int i = 0;
	sVec3 edge;
	float cross;

	while (1) {
		sHullVertex* vi = m_verts[i];
		sHullVertex* vp = m_verts[prev];
		edge.m_x = vi->m_unk0x00.m_x - vp->m_unk0x00.m_x;
		edge.m_y = vi->m_unk0x00.m_y - vp->m_unk0x00.m_y;
		edge.m_z = vi->m_unk0x00.m_z - vp->m_unk0x00.m_z;
		cross = (edge.m_y * m_normal.m_z - edge.m_z * m_normal.m_y) * rel.m_x +
				((edge.m_z * m_normal.m_x - edge.m_x * m_normal.m_z) * rel.m_y +
				 (edge.m_x * m_normal.m_y - edge.m_y * m_normal.m_x) * rel.m_z);
		if (cross > 0.0f) {
			break;
		}
		rel.m_x -= edge.m_x;
		rel.m_y -= edge.m_y;
		rel.m_z -= edge.m_z;
		prev = i;
		i++;
		if (i >= 3) {
			return FUN_0050ba00(this, &m_normal, p_sphere[3], p_sphere, p_dist, hits);
		}
	}

	float lenSq = edge.m_z * edge.m_z + edge.m_y * edge.m_y + edge.m_x * edge.m_x;
	float inv = 1.0f / lenSq;
	if (rem < inv * cross * cross) {
		return 0;
	}

	float dot = edge.m_z * rel.m_z + edge.m_y * rel.m_y + edge.m_x * rel.m_x;
	sContact* rec;
	sHullVertex* vertex;
	if (dot < 0.0f) {
		float r2 = rel.m_z * rel.m_z + rel.m_y * rel.m_y + rel.m_x * rel.m_x;
		if (r2 > ((sSphere*) p_sphere)->m_radiusSq) {
			return 0;
		}
		float len = sqrtf(r2);
		vertex = m_verts[prev];
		if (len < 0.0001f) {
			return 0;
		}
		float scale = -1.0f / len;
		rel.m_x *= scale;
		rel.m_y *= scale;
		rel.m_z *= scale;
		rec = hits->FUN_0050b910(vertex);
		if (rec == 0) {
			return 0;
		}
		rec->m_unk0x00 = vertex->m_unk0x00;
	} else {
		float proj = dot * dot * inv;
		if (proj <= lenSq) {
			float r2 = rel.FUN_00431ef0(rel);
			if (r2 - proj > ((sSphere*) p_sphere)->m_radiusSq) {
				return 0;
			}
			float t = dot * inv;
			sVec3 part;
			part.m_x = edge.m_x * t;
			part.m_y = edge.m_y * t;
			part.m_z = edge.m_z * t;
			return FUN_0050bc70(this, p_sphere, m_verts[prev], m_verts[i], (float*) &part, m_verts[prev], t, hits);
		}

		rel.m_x -= edge.m_x;
		rel.m_y -= edge.m_y;
		rel.m_z -= edge.m_z;
		float r2 = rel.FUN_00431ef0(rel);
		if (r2 > ((sSphere*) p_sphere)->m_radiusSq) {
			return 0;
		}
		float len = sqrtf(r2);
		vertex = m_verts[i];
		if (len < 0.0001f) {
			return 0;
		}
		rel *= -1.0f / len;
		rec = hits->FUN_0050b910(vertex);
		if (rec == 0) {
			return 0;
		}
		rec->m_unk0x00 = vertex->m_unk0x00;
	}

	FUN_inline_SetTriangle(rec, this);
	rec->m_unk0x0c = vertex->m_unk0x0c;
	rec->m_unk0x0c *= -1.0f;
	rec->m_unk0x18 = rec->m_unk0x0c;
	rec->m_unk0x24 = ((sSphere*) p_sphere)->FUN_00509920(&rec->m_unk0x00, &rec->m_unk0x18);
	return 1;
}

inline int FUN_inline_FindVert(sHullHits* p_h, sHullVertex* p_v)
{
	sHullVertex** v = p_h->m_verts;
	int n = p_h->m_numB;
	for (; n > 0; n--, v++) {
		if (*v == p_v) {
			return p_h->m_numB - n;
		}
	}
	return -1;
}

inline int FUN_inline_FindEdge(sHullHits* p_h, sHullVertex* p_v)
{
	sUnk0x5071c0* e = p_h->m_edges;
	int n = p_h->m_numC;
	for (; n > 0; n--, e++) {
		if (e->m_a == p_v || e->m_b == p_v) {
			return p_h->m_numC - n;
		}
	}
	return -1;
}

inline int FUN_inline_FindTri(sHullHits* p_h, sHullVertex* p_v)
{
	sHullTriangle** t = p_h->m_tris;
	int n = p_h->m_numA;
	for (; n > 0; n--, t++) {
		sHullTriangle* tri = *t;
		if (tri->m_verts[0] == p_v || tri->m_verts[1] == p_v || tri->m_verts[2] == p_v) {
			return p_h->m_numA - n;
		}
	}
	return -1;
}

inline void FUN_inline_FreeVert(sHullHits* p_h, int p_i)
{
	p_h->m_verts[p_i] = (sHullVertex*) p_h->m_unk0x2c0[1];
	p_h->m_unk0x2c0[1] = p_i;
	p_h->m_numB--;
}

inline void FUN_inline_FreeEdge(sHullHits* p_h, int p_i)
{
	p_h->m_edges[p_i].m_a = (sHullVertex*) p_h->m_unk0x2c0[0];
	p_h->m_edges[p_i].m_b = (sHullVertex*) p_h->m_unk0x2c0[0];
	p_h->m_unk0x2c0[0] = p_i;
	p_h->m_numC--;
}

// A new vertex feature (not already a feature, an edge end or a corner of a feature triangle).
// FUNCTION: LEGORACERS2 0x50b910
sContact* sHullHits::FUN_0050b910(sHullVertex* p_v)
{
	int n = m_numB;
	if (FUN_inline_FindVert(this, p_v) >= 0) {
		return 0;
	}
	if (FUN_inline_FindEdge(this, p_v) >= 0) {
		return 0;
	}
	if (FUN_inline_FindTri(this, p_v) >= 0) {
		return 0;
	}
	if (n >= 0x20) {
		return 0;
	}

	int slot = n;
	int head = m_unk0x2c0[1];
	if (head >= 0) {
		slot = head;
		m_unk0x2c0[1] = (int) m_verts[slot];
	}
	m_numB = n + 1;
	m_verts[slot] = p_v;
	return &m_recsB[slot];
}

// The sphere is in front of the triangle's face: adds the face feature (and drops the corner and
// edge features of its corners, which it covers). p_dist is the sphere's distance from the plane.
// FUNCTION: LEGORACERS2 0x50ba00
int FUN_0050ba00(sHullTriangle* p_tri, sVec3* p_normal, float p_radius, float* p_centre, float p_dist, sHullHits* p_hits)
{
	float depth = p_radius - p_dist;
	if (p_hits->m_numA >= 0x10) {
		return 0;
	}

	int k;
	for (k = 0; k < 3; k++) {
		sHullVertex* v = p_tri->m_verts[k];
		int slot = p_hits->FUN_0050bc00(v);
		if (slot >= 0) {
			p_hits->m_verts[slot] = (sHullVertex*) p_hits->m_unk0x2c0[1];
			p_hits->m_unk0x2c0[1] = slot;
			p_hits->m_numB--;
		}
		int edge = p_hits->FUN_0050bbd0(v);
		if (edge >= 0) {
			p_hits->FUN_0050bc30(edge);
		}
	}

	int n = p_hits->m_numA;
	for (k = 0; k < n; k++) {
		if (p_hits->m_tris[k]->m_normal.FUN_00431ef0(p_tri->m_normal) > 0.99f) {
			return 0;
		}
	}

	int slot = p_hits->m_numA;
	int head = p_hits->m_unk0x2c0[2];
	int idx = slot;
	if (head >= 0) {
		idx = head;
		p_hits->m_unk0x2c0[2] = (int) p_hits->m_tris[idx];
	}
	p_hits->m_numA = slot + 1;
	p_hits->m_tris[idx] = p_tri;
	sContact* rec = &p_hits->m_recsA[idx];
	if (rec == 0) {
		return 0;
	}

	rec->m_unk0x0c = *p_normal;
	rec->m_unk0x0c *= -1.0f;
	rec->m_unk0x18 = rec->m_unk0x0c;
	rec->m_unk0x24 = depth;
	rec->m_unk0x00 = *(sVec3*) p_centre;
	float d = -p_dist;
	rec->m_unk0x00.m_x = d * p_normal->m_x + rec->m_unk0x00.m_x;
	rec->m_unk0x00.m_y = d * p_normal->m_y + rec->m_unk0x00.m_y;
	rec->m_unk0x00.m_z = d * p_normal->m_z + rec->m_unk0x00.m_z;
	FUN_inline_SetTriangle(rec, p_tri);
	return 1;
}

// FUNCTION: LEGORACERS2 0x50bbd0
int sHullHits::FUN_0050bbd0(sHullVertex* p_v)
{
	int n = m_numC;
	sUnk0x5071c0* e = m_edges;
	for (; n > 0; n--, e++) {
		if (e->m_a == p_v || e->m_b == p_v) {
			return m_numC - n;
		}
	}
	return -1;
}

// FUNCTION: LEGORACERS2 0x50bc00
int sHullHits::FUN_0050bc00(sHullVertex* p_v)
{
	sHullVertex** v = m_verts;
	int n = m_numB;
	for (; n > 0; n--, v++) {
		if (*v == p_v) {
			return m_numB - n;
		}
	}
	return -1;
}

// FUNCTION: LEGORACERS2 0x50bc30
void sHullHits::FUN_0050bc30(int p_i)
{
	m_edges[p_i].m_a = (sHullVertex*) m_unk0x2c0[0];
	m_edges[p_i].m_b = (sHullVertex*) m_unk0x2c0[0];
	m_unk0x2c0[0] = p_i;
	m_numC--;
}

// Takes an edge feature slot for the edge a - b and returns its contact record, or 0 when the
// edge is already known, is an edge of a feature triangle or the list is full (the original tests
// the returned address for 0, so this was a function returning the record).
inline sContact* FUN_inline_AddEdge(sHullHits* p_hits, sHullVertex* p_a, sHullVertex* p_b)
{
	if (p_hits->FUN_0050bef0(p_a, p_b) >= 0) {
		return 0;
	}

	if (p_hits->FUN_0050bea0(p_a, p_b) >= 0) {
		return 0;
	}

	int n = p_hits->m_numC;
	if (n >= 0x20) {
		return 0;
	}

	int idx = n;
	if (p_hits->m_unk0x2c0[0] >= 0) {
		idx = p_hits->m_unk0x2c0[0];
		p_hits->m_unk0x2c0[0] = (int) p_hits->m_edges[idx].m_a;
	}

	p_hits->m_numC = n + 1;
	p_hits->m_edges[idx].m_a = p_a;
	p_hits->m_edges[idx].m_b = p_b;
	p_hits->FUN_0050bf30(p_a, p_b);
	return &p_hits->m_recsC[idx];
}

// match-only: sHullVertex::FUN_0050c9b0 (p_out = a * (1 - t) + b * t) as 0x50bc70 expands it.
inline void FUN_inline_Lerp(sHullVertex* p_out, sHullVertex* p_a, sHullVertex* p_b, float p_t)
{
	float m = 1.0f - p_t;
	p_out->m_unk0x00.m_x = p_t * p_b->m_unk0x00.m_x + m * p_a->m_unk0x00.m_x;
	p_out->m_unk0x00.m_y = p_t * p_b->m_unk0x00.m_y + m * p_a->m_unk0x00.m_y;
	p_out->m_unk0x00.m_z = p_t * p_b->m_unk0x00.m_z + m * p_a->m_unk0x00.m_z;
	p_out->m_unk0x0c.m_x = m * p_a->m_unk0x0c.m_x + p_t * p_b->m_unk0x0c.m_x;
	p_out->m_unk0x0c.m_y = p_t * p_b->m_unk0x0c.m_y + m * p_a->m_unk0x0c.m_y;
	p_out->m_unk0x0c.m_z = p_t * p_b->m_unk0x0c.m_z + m * p_a->m_unk0x0c.m_z;
}

// The sphere touches the edge a - b at the fraction p_t along it: adds an edge feature with the
// interpolated normal. Returns 0 when the edge is already known or an edge of a feature triangle.
// FUNCTION: LEGORACERS2 0x50bc70
int FUN_0050bc70(sHullTriangle* p_tri, float* p_sphere, sHullVertex* p_a, sHullVertex* p_b, float* p_unused2, sHullVertex* p_unused3, float p_t, sHullHits* p_hits)
{
	sContact* rec = FUN_inline_AddEdge(p_hits, p_a, p_b);
	if (rec == 0) {
		return 0;
	}

	FUN_inline_SetTriangle(rec, p_tri);

	sHullVertex v;
	FUN_inline_Lerp(&v, p_a, p_b, p_t);
	rec->m_unk0x00 = v.m_unk0x00;
	rec->m_unk0x0c = v.m_unk0x0c;

	float lenSq = rec->m_unk0x0c.FUN_00431ef0(rec->m_unk0x0c);
	if (lenSq < 0.00001f) {
		return 0;
	}

	float len = -sqrtf(lenSq);
	rec->m_unk0x0c *= 1.0f / len;
	rec->m_unk0x18 = rec->m_unk0x0c;
	rec->m_unk0x24 = ((sSphere*) p_sphere)->FUN_00509920(&rec->m_unk0x00, &rec->m_unk0x0c);
	return 1;
}

// The triangle slot that has p_a or p_b as a corner.
// FUNCTION: LEGORACERS2 0x50bea0
int sHullHits::FUN_0050bea0(sHullVertex* p_a, sHullVertex* p_b)
{
	int n = m_numA;
	sHullTriangle** t = m_tris;
	for (; n > 0; n--, t++) {
		sHullVertex** v = (*t)->m_verts;
		int j;
		for (j = 0; j < 3; j++) {
			if (v[j] == p_a || v[j] == p_b) {
				return m_numA - n;
			}
		}
	}
	return -1;
}

// FUNCTION: LEGORACERS2 0x50bef0
int sHullHits::FUN_0050bef0(sHullVertex* p_a, sHullVertex* p_b)
{
	int count = m_numC;
	int left = count;
	sUnk0x5071c0* e = m_edges;
	for (; left > 0; left--, e++) {
		if (e->m_a == p_a && e->m_b == p_b) {
			return count - left;
		}
	}
	return -1;
}

// Frees the vertex features of a and b (an edge covers its end points).
// FUNCTION: LEGORACERS2 0x50bf30
void sHullHits::FUN_0050bf30(sHullVertex* p_a, sHullVertex* p_b)
{
	int i = FUN_inline_FindVert(this, p_a);
	if (i >= 0) {
		m_verts[i] = (sHullVertex*) m_unk0x2c0[1];
		m_unk0x2c0[1] = i;
		m_numB--;
	}
	i = FUN_inline_FindVert(this, p_b);
	if (i >= 0) {
		m_verts[i] = (sHullVertex*) m_unk0x2c0[1];
		m_unk0x2c0[1] = i;
		m_numB--;
	}
}

// match-only: an inline twin of the cross product 0x4d5be0 (this = a x b, stored z, x, y), as the original
// expands it in 0x50bfd0 (the same twin occlusion.cpp's sOccVec has). The original's inliner budget runs out
// there: the first two edge dots are expanded, the third is a call of 0x431ef0 - written by hand below.
struct sHullVec : public sVec3 {
	void FUN_inline_Cross(const sVec3& p_a, const sVec3& p_b)
	{
		m_z = p_b.m_y * p_a.m_x - p_a.m_y * p_b.m_x;
		m_x = p_b.m_z * p_a.m_y - p_b.m_y * p_a.m_z;
		m_y = p_a.m_z * p_b.m_x - p_b.m_z * p_a.m_x;
	}
};

// A ray against the triangle: hits when the ray starts in front of the plane, points into it, the
// hit is nearer than the t in p_c's depth field and lies inside the three edges. Fills the record p_c.
// FUNCTION: LEGORACERS2 0x50bfd0
int sHullTriangle::FUN_0050bfd0(void* p_a, void* p_b, void* p_c)
{
	sVec3* origin = (sVec3*) p_a;
	sVec3* dir = (sVec3*) p_b;
	sContact* out = (sContact*) p_c;
	sVec3* n = &m_normal;
	float denom;

	// every chain is written with the original's grouping (read from its x87 code): dots are (z + y) + x
	float t = m_d - (((n->m_z * origin->m_z) + (n->m_y * origin->m_y)) + (origin->m_x * n->m_x));
	if (t > 0.0000001f) {
		return 0;
	}
	denom = ((n->m_z * dir->m_z) + (n->m_y * dir->m_y)) + (dir->m_x * n->m_x);
	if (denom > -0.0000001f) {
		return 0;
	}
	t = t / denom;
	if (t > out->m_unk0x24 || t < 0.0f) {
		return 0;
	}

	sVec3 h = *origin;
	h.m_x = t * dir->m_x + h.m_x;
	h.m_y = t * dir->m_y + h.m_y;
	h.m_z = t * dir->m_z + h.m_z;

	sHullVertex* v1 = m_verts[1];
	sVec3 e = v1->m_unk0x00;
	sHullVertex* v0 = m_verts[0];
	sVec3 r = v0->m_unk0x00;
	sHullVec c;
	e -= r;
	r -= h;
	c.FUN_inline_Cross(r, e);
	if (((c.m_z * n->m_z) + (c.m_y * n->m_y)) + (c.m_x * n->m_x) < -0.0000001f) {
		return 0;
	}

	e = m_verts[2]->m_unk0x00;
	r = v1->m_unk0x00;
	e -= r;
	r -= h;
	c.FUN_inline_Cross(r, e);
	if (((c.m_z * n->m_z) + (c.m_y * n->m_y)) + (c.m_x * n->m_x) < -0.0000001f) {
		return 0;
	}

	e = v0->m_unk0x00;
	r = m_verts[2]->m_unk0x00;
	e -= r;
	r -= h;
	c.FUN_inline_Cross(r, e);
	// match-only: the third dot as a call (the original's budget cut, see sHullVec)
	if (n->FUN_00431ef0(c) < -0.0000001f) {
		return 0;
	}

	out->m_unk0x24 = t;
	out->m_unk0x0c = *n;
	FUN_inline_SetTriangle(out, this);
	out->m_unk0x00 = h;
	out->m_unk0x18 = *n;
	return 1;
}

// The corner with the smallest dot product with p_dir.
// FUNCTION: LEGORACERS2 0x50c390
sHullVertex* sHullTriangle::FUN_0050c390(float* p_dir)
{
	sHullVertex* best = m_verts[0];
	float d0 = best->m_unk0x00.m_x * p_dir[0] + best->m_unk0x00.m_y * p_dir[1] + best->m_unk0x00.m_z * p_dir[2];
	sHullVertex* v1 = m_verts[1];
	float d1 = v1->m_unk0x00.m_x * p_dir[0] + v1->m_unk0x00.m_y * p_dir[1] + v1->m_unk0x00.m_z * p_dir[2];
	if (d1 < d0) {
		best = v1;
		d0 = d1;
	}
	sHullVertex* v2 = m_verts[2];
	if (d0 <= v2->m_unk0x00.m_x * p_dir[0] + v2->m_unk0x00.m_y * p_dir[1] + v2->m_unk0x00.m_z * p_dir[2]) {
		return best;
	}
	return v2;
}

// this = a * (1 - t) + b * t
// FUNCTION: LEGORACERS2 0x50c9b0
int sHullVertex::FUN_0050c9b0(sHullVertex* p_a, sHullVertex* p_b, float p_t)
{
	float m = 1.0f - p_t;
	m_unk0x00.m_x = p_t * p_b->m_unk0x00.m_x + m * p_a->m_unk0x00.m_x;
	m_unk0x00.m_y = p_t * p_b->m_unk0x00.m_y + m * p_a->m_unk0x00.m_y;
	m_unk0x00.m_z = p_t * p_b->m_unk0x00.m_z + m * p_a->m_unk0x00.m_z;
	m_unk0x0c.m_x = m * p_a->m_unk0x0c.m_x + p_t * p_b->m_unk0x0c.m_x;
	m_unk0x0c.m_y = p_t * p_b->m_unk0x0c.m_y + m * p_a->m_unk0x0c.m_y;
	m_unk0x0c.m_z = p_t * p_b->m_unk0x0c.m_z + m * p_a->m_unk0x0c.m_z;
	return 1;
}

// The triangle slot that has p_v as a corner.
// FUNCTION: LEGORACERS2 0x50ca30
int sHullHits::FUN_0050ca30(sHullVertex* p_v)
{
	sHullTriangle** t = m_tris;
	int n = m_numA;
	for (; n > 0; n--, t++) {
		sHullTriangle* tri = *t;
		if (tri->m_verts[0] == p_v || tri->m_verts[1] == p_v || tri->m_verts[2] == p_v) {
			return m_numA - n;
		}
	}
	return -1;
}

// The triangle slot whose normal is almost p_normal.
// FUNCTION: LEGORACERS2 0x50ca70
int sHullHits::FUN_0050ca70(sVec3* p_normal)
{
	sHullTriangle** t = m_tris;
	int cnt = m_numA;
	for (; cnt > 0; cnt--, t++) {
		sVec3* n = &(*t)->m_normal;
		if (n->m_z * p_normal->m_z + n->m_y * p_normal->m_y + n->m_x * p_normal->m_x > 0.99f) {
			return m_numA - cnt;
		}
	}
	return -1;
}

// Drops the vertex and edge features that touch the triangle's corners.
// FUNCTION: LEGORACERS2 0x50cad0
void sHullHits::FUN_0050cad0(sHullTriangle* p_tri)
{
	int k;
	for (k = 0; k < 3; k++) {
		sHullVertex* v = p_tri->m_verts[k];
		int i = FUN_inline_FindVert(this, v);
		if (i >= 0) {
			FUN_inline_FreeVert(this, i);
		}
		i = FUN_inline_FindEdge(this, v);
		if (i >= 0) {
			FUN_inline_FreeEdge(this, i);
		}
	}
}

// FUNCTION: LEGORACERS2 0x50d740
int sSatAxis::FUN_0050d740()
{
	if (m_radius < m_min || -m_radius > m_max) {
		return 1;
	}
	return 0;
}

// this = the axis a x b; its extents are the projections of p_p and p_q (ordered).
// FUNCTION: LEGORACERS2 0x50d770
int sSatAxis::FUN_0050d770(const sVec3* p_a, const sVec3* p_b, float p_radius, const sVec3* p_p, const sVec3* p_q)
{
	float x = p_b->m_z * p_a->m_y - p_b->m_y * p_a->m_z;
	float y = p_b->m_x * p_a->m_z - p_a->m_x * p_b->m_z;
	m_axis.m_z = p_a->m_x * p_b->m_y - p_b->m_x * p_a->m_y;
	m_axis.m_x = x;
	m_radius = p_radius;
	m_axis.m_y = y;
	float lo = p_p->m_z * m_axis.m_z + y * p_p->m_y + x * p_p->m_x;
	float hi = p_q->m_z * m_axis.m_z + y * p_q->m_y + x * p_q->m_x;
	float sum = hi + lo;
	if ((*(unsigned int*) &hi) & 0x80000000) {
		m_min = sum;
		m_max = lo;
	} else {
		m_max = sum;
		m_min = lo;
	}
	if (p_radius < m_min || -p_radius > m_max) {
		return 1;
	}
	return 0;
}

// A box against the triangle: the separating axis test over the triangle normal, the box's three
// axes and the nine edge cross products. Fills the 13 axis records and returns 1 when no axis
// separates them. The box is read as floats: centre (0), axes (3, 6, 9), half extents (12).
// FUNCTION: LEGORACERS2 0x50cdb0
int sHullTriangle::FUN_0050cdb0(cUnk0x505300* p_box, sSatAxis* p_out)
{
	sVec3* A0 = &p_box->m_axis[0];
	sVec3* A1 = &p_box->m_axis[1];
	float d = m_d;
	float nx = m_normal.m_x;
	float ny = m_normal.m_y;
	float nz = m_normal.m_z;

	// rt6: every chain in this function is written with the original's grouping (read from its x87 code)
	float c0 = FUN_inline_AbsBits(ny * A0->m_y + (nz * A0->m_z + nx * A0->m_x));
	float c1 = FUN_inline_AbsBits(nz * A1->m_z + (ny * A1->m_y + nx * A1->m_x));
	float c2 = FUN_inline_AbsBits(nz * p_box->m_axis[2].m_z + (ny * p_box->m_axis[2].m_y + nx * p_box->m_axis[2].m_x));
	p_out->m_radius = ((p_box->m_half.m_x * c0) + (p_box->m_half.m_z * c2)) + (p_box->m_half.m_y * c1);
	p_out->m_min = d - (nz * p_box->m_centre.m_z + (nx * p_box->m_centre.m_x + ny * p_box->m_centre.m_y));
	if (FUN_inline_AbsBits(p_out->m_min) > p_out->m_radius) {
		return 0;
	}

	p_out->m_axis.m_x = nx;
	p_out->m_axis.m_y = ny;
	p_out->m_axis.m_z = nz;
	p_out->m_max = p_out->m_min;
	p_out++;

	float bx = m_verts[0]->m_unk0x00.m_x;
	float by = m_verts[0]->m_unk0x00.m_y;
	float bz = m_verts[0]->m_unk0x00.m_z;
	sVec3* p1 = &m_verts[1]->m_unk0x00;
	sVec3* p2 = &m_verts[2]->m_unk0x00;
	float e01x = p1->m_x - bx;
	float e01y = p1->m_y - by;
	float e01z = p1->m_z - bz;
	float e02x = p2->m_x - bx;
	float e02y = p2->m_y - by;
	float e02z = p2->m_z - bz;
	sVec3 rel;
	rel.m_x = bx - p_box->m_centre.m_x;
	rel.m_y = by - p_box->m_centre.m_y;
	rel.m_z = bz - p_box->m_centre.m_z;

	float e01a0 = e01z * A0->m_z + (e01x * A0->m_x + e01y * A0->m_y);
	float e02a0 = ((e02x * A0->m_x) + (e02y * A0->m_y)) + (e02z * A0->m_z);

	// Axis 1: the box's axis 0.
	p_out->m_axis = *A0;
	p_out->m_radius = p_box->m_half.m_x;
	{
		float s = ((rel.m_z * p_out->m_axis.m_z) + (rel.m_y * p_out->m_axis.m_y)) + (rel.m_x * p_out->m_axis.m_x);
		float t1 = e01a0 + s;
		float t2 = e02a0 + s;
		float lo;
		float hi;
		if (s <= t1) {
			lo = s;
		} else {
			lo = t1;
		}
		p_out->m_min = lo;
		if (t2 < lo) {
			lo = t2;
		}
		p_out->m_min = lo;
		hi = s;
		if (s <= t1) {
			hi = t1;
		}
		p_out->m_max = hi;
		if (hi <= t2) {
			hi = t2;
		}
		p_out->m_max = hi;
	}
	if (p_out->FUN_0050d740()) {
		return 0;
	}
	p_out++;

	// Axis 2: the box's axis 1.
	float e01a1 = ((e01z * A1->m_z) + (e01y * A1->m_y)) + (e01x * A1->m_x);
	float e02a1 = ((e02z * A1->m_z) + (e02y * A1->m_y)) + (e02x * A1->m_x);
	p_out->m_axis = *A1;
	p_out->m_radius = p_box->m_half.m_y;
	{
		float s = ((rel.m_z * p_out->m_axis.m_z) + (rel.m_y * p_out->m_axis.m_y)) + (rel.m_x * p_out->m_axis.m_x);
		float t1 = e01a1 + s;
		float t2 = e02a1 + s;
		float lo;
		float hi;
		if (s <= t1) {
			lo = s;
		} else {
			lo = t1;
		}
		p_out->m_min = lo;
		if (t2 < lo) {
			lo = t2;
		}
		p_out->m_min = lo;
		hi = s;
		if (s <= t1) {
			hi = t1;
		}
		p_out->m_max = hi;
		if (hi <= t2) {
			hi = t2;
		}
		p_out->m_max = hi;
	}
	if (p_out->FUN_0050d740()) {
		return 0;
	}
	p_out++;

	// Axis 3: the box's axis 2.
	sVec3* A2 = &p_box->m_axis[2];
	float e01a2 = ((e01y * A2->m_y) + (e01x * A2->m_x)) + (e01z * A2->m_z);
	float e02a2 = ((e02y * A2->m_y) + (e02x * A2->m_x)) + (e02z * A2->m_z);
	p_out->m_axis = *A2;
	p_out->m_radius = p_box->m_half.m_z;
	{
		float s = ((rel.m_z * p_out->m_axis.m_z) + (rel.m_y * p_out->m_axis.m_y)) + (rel.m_x * p_out->m_axis.m_x);
		float t1 = e01a2 + s;
		float t2 = e02a2 + s;
		float lo;
		float hi;
		if (s <= t1) {
			lo = s;
		} else {
			lo = t1;
		}
		p_out->m_min = lo;
		if (t2 < lo) {
			lo = t2;
		}
		p_out->m_min = lo;
		hi = s;
		if (s <= t1) {
			hi = t1;
		}
		p_out->m_max = hi;
		if (hi <= t2) {
			hi = t2;
		}
		p_out->m_max = hi;
	}
	if (p_out->FUN_0050d740()) {
		return 0;
	}
	p_out++;

	// The nine edge axes: the box's axes crossed with the triangle's edges. The edges are used through
	// copies from here on (the original copies both into new slots before the first cross product).

	e01a1 = FUN_inline_Abs(e01a1);
	e01a2 = FUN_inline_Abs(e01a2);
	sVec3 f01;
	sVec3 f02;
	f01.m_x = e01x;
	f01.m_y = e01y;
	f01.m_z = e01z;
	f02.m_x = e02x;
	f02.m_y = e02y;
	f02.m_z = e02z;
	{
		float r = (e01a1 * p_box->m_half.m_z) + (e01a2 * p_box->m_half.m_y);
		((sVec3Cross*) &p_out->m_axis)->FUN_004d5be0(A0, &f01);
		float s = ((rel.m_z * p_out->m_axis.m_z) + (rel.m_y * p_out->m_axis.m_y)) + (rel.m_x * p_out->m_axis.m_x);
		p_out->m_radius = r;
		float sign = f02.FUN_00431ef0(p_out->m_axis);
		float sum = sign + s;
		if ((*(unsigned int*) &sign & 0x80000000) == 0) {
			p_out->m_max = sum;
			p_out->m_min = s;
		} else {
			p_out->m_min = sum;
			p_out->m_max = s;
		}
	}
	if (p_out->FUN_0050d740()) {
		return 0;
	}
	p_out++;

	e02a1 = FUN_inline_Abs(e02a1);
	e02a2 = FUN_inline_Abs(e02a2);
	{
		float r = (e02a1 * p_box->m_half.m_z) + (e02a2 * p_box->m_half.m_y);
		((sVec3Cross*) &p_out->m_axis)->FUN_004d5be0(A0, &f02);
		float s = ((rel.m_z * p_out->m_axis.m_z) + (rel.m_y * p_out->m_axis.m_y)) + (rel.m_x * p_out->m_axis.m_x);
		p_out->m_radius = r;
		float sign = f01.FUN_00431ef0(p_out->m_axis);
		float sum = sign + s;
		if ((*(unsigned int*) &sign & 0x80000000) == 0) {
			p_out->m_max = sum;
			p_out->m_min = s;
		} else {
			p_out->m_min = sum;
			p_out->m_max = s;
		}
	}
	if (p_out->FUN_0050d740()) {
		return 0;
	}
	p_out++;

	sVec3 e12 = f02;
	e12.m_x = e12.m_x - f01.m_x;
	e12.m_y = e12.m_y - f01.m_y;
	e12.m_z = e12.m_z - f01.m_z;
	float e12a2 = FUN_inline_AbsBits(((e12.m_y * p_box->m_axis[2].m_y) + (e12.m_x * p_box->m_axis[2].m_x)) + (e12.m_z * p_box->m_axis[2].m_z));
	float e12a1 = FUN_inline_AbsBits(((e12.m_z * A1->m_z) + (e12.m_y * A1->m_y)) + (e12.m_x * A1->m_x));
	{
		float r = (e12a1 * p_box->m_half.m_z) + (e12a2 * p_box->m_half.m_y);
		((sVec3Cross*) &p_out->m_axis)->FUN_004d5be0(A0, &e12);
		float s = ((rel.m_z * p_out->m_axis.m_z) + (rel.m_y * p_out->m_axis.m_y)) + (rel.m_x * p_out->m_axis.m_x);
		p_out->m_radius = r;
		float sign = f01.FUN_00431ef0(p_out->m_axis);
		float sum = sign + s;
		if ((*(unsigned int*) &sign & 0x80000000) == 0) {
			p_out->m_max = sum;
			p_out->m_min = s;
		} else {
			p_out->m_min = sum;
			p_out->m_max = s;
		}
	}
	if (p_out->FUN_0050d740()) {
		return 0;
	}
	p_out++;

	e01a0 = FUN_inline_Abs(e01a0);
	e02a0 = FUN_inline_Abs(e02a0);
	{
		float r = (e01a0 * p_box->m_half.m_z) + (e01a2 * p_box->m_half.m_x);
		((sVec3Cross*) &p_out->m_axis)->FUN_004d5be0(A1, &f01);
		p_out->m_radius = r;
		float s = rel.FUN_00431ef0(p_out->m_axis);
		float sign = f02.FUN_00431ef0(p_out->m_axis);
		float sum = sign + s;
		if ((*(unsigned int*) &sign & 0x80000000) == 0) {
			p_out->m_max = sum;
			p_out->m_min = s;
		} else {
			p_out->m_min = sum;
			p_out->m_max = s;
		}
	}
	if (p_out->FUN_0050d740()) {
		return 0;
	}
	p_out++;

	{
		float r = (e02a0 * p_box->m_half.m_z) + (e02a2 * p_box->m_half.m_x);
		((sVec3Cross*) &p_out->m_axis)->FUN_004d5be0(A1, &f02);
		p_out->m_radius = r;
		float s = rel.FUN_00431ef0(p_out->m_axis);
		float sign = f01.FUN_00431ef0(p_out->m_axis);
		float sum = sign + s;
		if ((*(unsigned int*) &sign & 0x80000000) == 0) {
			p_out->m_max = sum;
			p_out->m_min = s;
		} else {
			p_out->m_min = sum;
			p_out->m_max = s;
		}
	}
	if (p_out->FUN_0050d740()) {
		return 0;
	}
	p_out++;

	float e12a0 = FUN_inline_AbsBits(((e12.m_y * A0->m_y) + (e12.m_x * A0->m_x)) + (e12.m_z * A0->m_z));
	{
		float r = (e12a0 * p_box->m_half.m_z) + (e12a2 * p_box->m_half.m_x);
		((sVec3Cross*) &p_out->m_axis)->FUN_004d5be0(A1, &e12);
		p_out->m_radius = r;
		float s = rel.FUN_00431ef0(p_out->m_axis);
		float sign = f01.FUN_00431ef0(p_out->m_axis);
		float sum = sign + s;
		if ((*(unsigned int*) &sign & 0x80000000) == 0) {
			p_out->m_max = sum;
			p_out->m_min = s;
		} else {
			p_out->m_min = sum;
			p_out->m_max = s;
		}
	}
	if (p_out->FUN_0050d740()) {
		return 0;
	}
	p_out++;

	if (p_out->FUN_0050d770(A2, &f01, (e01a0 * p_box->m_half.m_y) + (e01a1 * p_box->m_half.m_x), &rel, &f02)) {
		return 0;
	}
	p_out++;
	if (p_out->FUN_0050d770(A2, &f02, (e02a0 * p_box->m_half.m_y) + (e02a1 * p_box->m_half.m_x), &rel, &f01)) {
		return 0;
	}
	return !p_out[1].FUN_0050d770(A2, &e12, (e12a1 * p_box->m_half.m_x) + (e12a0 * p_box->m_half.m_y), &rel, &f01);
}

// The least penetration axis of the box and the triangle: returns the axis (pointing from the box
// into the triangle), its depth and which of the 13 candidates it is (0 face, 1-3 box axes, 4-12 edges).
// FUNCTION: LEGORACERS2 0x50cba0
int sHullTriangle::FUN_0050cba0(cUnk0x505300* p_box, float* p_axis, float* p_depth, int* p_index)
{
	sSatAxis axes[13];
	if (!FUN_0050cdb0(p_box, axes)) {
		return 0;
	}

	sSatAxis* a = axes;
	int i = 0;
	*p_index = 0;
	*p_depth = 10000000.0f;
	do {
		float maxE = a->m_max;
		float radA = a->m_radius;
		float radB = a->m_radius;
		float minE = a->m_min;
		if ((a->m_axis.m_x * m_normal.m_x + a->m_axis.m_z * m_normal.m_z) + a->m_axis.m_y * m_normal.m_y <= 0.0f) {
			if (radB - minE < *p_depth - 0.001f) {
				*p_index = i;
				*p_depth = radB - minE;
			}
		} else if (maxE + radA < *p_depth - 0.01f) {
			*p_index = i;
			*p_depth = maxE + radA;
			a->m_axis.m_x = a->m_axis.m_x * -1.0f;
			a->m_axis.m_y = a->m_axis.m_y * -1.0f;
			a->m_axis.m_z = a->m_axis.m_z * -1.0f;
		}
		i++;
		a++;
	} while (i < 4);

	for (; i < 13; i++) {
		float lenSq = a->m_axis.m_y * a->m_axis.m_y + a->m_axis.m_x * a->m_axis.m_x + a->m_axis.m_z * a->m_axis.m_z;
		if (lenSq >= 0.0000001f) {
			float inv = 1.0f / sqrtf(lenSq);
			if (a->m_radius - a->m_min <= a->m_max + a->m_radius) {
				float d = inv * (a->m_radius - a->m_min);
				if (d < *p_depth - 0.01f) {
					*p_index = i;
					*p_depth = d;
					a->m_axis.m_x = inv * a->m_axis.m_x;
					a->m_axis.m_y = inv * a->m_axis.m_y;
					a->m_axis.m_z = inv * a->m_axis.m_z;
				}
			} else {
				float d = inv * (a->m_max + a->m_radius);
				if (d < *p_depth - 0.001f) {
					*p_index = i;
					*p_depth = d;
					inv = -inv;
					a->m_axis.m_x = inv * a->m_axis.m_x;
					a->m_axis.m_y = inv * a->m_axis.m_y;
					a->m_axis.m_z = inv * a->m_axis.m_z;
				}
			}
		}
		a++;
	}

	p_axis[0] = axes[*p_index].m_axis.m_x;
	p_axis[1] = axes[*p_index].m_axis.m_y;
	p_axis[2] = axes[*p_index].m_axis.m_z;
	return 1;
}

// A box against one triangle: adds the feature the box rests on (the face, a corner or an edge).
// FUNCTION: LEGORACERS2 0x50c410
int sHullTriangle::FUN_0050c410(void* p_a, int p_arg)
{
	cUnk0x505300* box = (cUnk0x505300*) p_a;
	sHullHits* hits = (sHullHits*) p_arg;
	sVec3 axis;
	float depth;
	int kind;

	if (!FUN_0050cba0(box, (float*) &axis, &depth, &kind)) {
		return 0;
	}

	switch (kind) {
	case 0: {
		if (hits->m_numA < 0x10) {
			hits->FUN_0050cad0(this);
			if (hits->FUN_0050ca70(&m_normal) < 0) {
				int slot = hits->m_numA;
				int head = hits->m_unk0x2c0[2];
				int idx = slot;
				if (head >= 0) {
					idx = head;
					hits->m_unk0x2c0[2] = (int) hits->m_tris[idx];
				}
				hits->m_numA = slot + 1;
				hits->m_tris[idx] = this;
				sContact* rec = &hits->m_recsA[idx];
				if (rec != 0) {
					box->FUN_005054d0((float*) &axis, (float*) rec);
					rec->m_unk0x24 = depth;
					rec->m_unk0x0c = axis;
					rec->m_unk0x18 = axis;
					float d = -depth;
					rec->m_unk0x00.m_x = axis.m_x * d + rec->m_unk0x00.m_x;
					rec->m_unk0x00.m_y = axis.m_y * d + rec->m_unk0x00.m_y;
					rec->m_unk0x00.m_z = axis.m_z * d + rec->m_unk0x00.m_z;
					FUN_inline_SetTriangle(rec, this);
					return 1;
				}
			}
		}
		break;
	}
	case 1:
	case 2:
	case 3: {
		sHullVertex* v = FUN_0050c390((float*) &axis);
		if (hits->FUN_0050bc00(v) < 0 && hits->FUN_0050bbd0(v) < 0 && hits->FUN_0050ca30(v) < 0 && hits->m_numB < 0x20) {
			int slot = hits->m_numB;
			int head = hits->m_unk0x2c0[1];
			int idx = slot;
			if (head >= 0) {
				idx = head;
				hits->m_unk0x2c0[1] = (int) hits->m_verts[idx];
			}
			hits->m_numB = slot + 1;
			hits->m_verts[idx] = v;
			sContact* rec = &hits->m_recsB[idx];
			if (rec != 0) {
				rec->m_unk0x00 = v->m_unk0x00;
				rec->m_unk0x0c = axis;
				FUN_inline_SetTriangle(rec, this);
				rec->m_unk0x18 = rec->m_unk0x0c;
				rec->m_unk0x24 = box->FUN_00506cf0((float*) rec, (float*) &rec->m_unk0x0c);
				return 1;
			}
		}
		break;
	}
	case 4:
	case 5:
	case 6:
	case 7:
	case 8:
	case 9:
	case 10:
	case 11:
	case 12: {
		int second[3];
		int first[3];
		second[1] = 2;
		second[2] = 2;
		first[0] = 0;
		first[1] = 0;
		second[0] = 1;
		first[2] = 1;
		kind -= 4;
		int axisIdx = kind / 3;
		int k = kind - axisIdx * 3;
		sHullVertex* va = m_verts[first[k]];
		sHullVertex* vb = m_verts[second[k]];
		int known = hits->FUN_0050bef0(vb, va);
		sContact* rec;
		sUnk0x5071c0* edge;
		int idx;
		if (this == 0) {
			if (known >= 0) {
				return 0;
			}
			if (hits->FUN_0050bea0(vb, va) >= 0) {
				return 0;
			}
			int n = hits->m_numC;
			if (n >= 0x20) {
				return 0;
			}
			int head = hits->m_unk0x2c0[0];
			idx = n;
			if (head >= 0) {
				idx = head;
				hits->m_unk0x2c0[0] = (int) hits->m_edges[idx].m_a;
			}
			hits->m_numC = n + 1;
			edge = &hits->m_edges[idx];
			edge->m_a = vb;
			edge->m_b = va;
			hits->FUN_0050bf30(vb, va);
			rec = &hits->m_recsC[idx];
		} else {
			if (hits->FUN_0050bea0(vb, va) >= 0) {
				return 0;
			}
			if (known >= 0) {
				hits->m_edges[known].m_d = this;
				return 0;
			}
			int n = hits->m_numC;
			if (n >= 0x20) {
				return 0;
			}
			int head = hits->m_unk0x2c0[0];
			idx = n;
			if (head >= 0) {
				idx = head;
				hits->m_unk0x2c0[0] = (int) hits->m_edges[idx].m_a;
			}
			hits->m_numC = n + 1;
			edge = &hits->m_edges[idx];
			edge->m_a = vb;
			edge->m_b = va;
			edge->m_c = this;
			edge->m_d = 0;
			hits->FUN_0050bf30(vb, va);
			rec = &hits->m_recsC[idx];
		}

		if (rec != 0) {
			sVec3 corner;
			box->FUN_005054d0((float*) &axis, (float*) &corner);
			float* A = (float*) box + axisIdx * 3 + 3;
			sVec3 cr;
			cr.m_z = axis.m_x * A[1] - axis.m_y * A[0];
			cr.m_x = axis.m_y * A[2] - axis.m_z * A[1];
			cr.m_y = axis.m_z * A[0] - axis.m_x * A[2];
			float cornerDot = corner.m_x * cr.m_x + corner.m_y * cr.m_y + corner.m_z * cr.m_z;
			float denom = (va->m_unk0x00.m_x - vb->m_unk0x00.m_x) * cr.m_x + (va->m_unk0x00.m_y - vb->m_unk0x00.m_y) * cr.m_y +
						  (va->m_unk0x00.m_z - vb->m_unk0x00.m_z) * cr.m_z;
			if (FUN_inline_AbsBits(denom) < 0.0000001f) {
				hits->FUN_0050bc30(rec - hits->m_recsC);
				return 0;
			}

			sHullVertex tmp;
			tmp.FUN_0050c9b0(vb, va, (cornerDot - (cr.m_x * vb->m_unk0x00.m_x + (cr.m_z * vb->m_unk0x00.m_z + cr.m_y * vb->m_unk0x00.m_y))) / denom);
			rec->m_unk0x00 = tmp.m_unk0x00;
			return 1;
		}
		break;
	}
	}
	return 0;
}
