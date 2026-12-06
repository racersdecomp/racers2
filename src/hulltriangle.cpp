#include "maths.h"
#include "hullhits.h"
#include "sphere.h"

#include <math.h>

// Compilation unit 0x50b480 - 0x50d840: the triangles of a collision hull (scTriangle, built in
// hullmesh.cpp) against a sphere, a ray or a box, and the bookkeeping of the contact features the
// search keeps (scColl). It opens with the maths.h initialiser (0x50b480 jmp -> 0x50b490, copy at
// 0x6ff01c ...). A found feature is a contact record whose bits 2.. of m_unk0x4a hold the triangle's
// index in the mesh (pTrianglesArray is the mesh's triangle array).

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
struct sVec3Cross : public Vector {
	sVec3Cross* FUN_004d5be0(const Vector* p_a, const Vector* p_b);
};

// match-only: the original CALLS the vector `*=` 0x43d1d0 at the last two scalings (I10 / I4 device: a body
// defined under inline_depth(0) is itself inlined but its own call sites stay calls).
#pragma inline_depth(0)
inline void FUN_inline_ScaleCalled(Vector& p_v, float p_s)
{
	p_v *= p_s;
}
#pragma inline_depth()

// The flags word of a contact (m_unk0x4a) as bit fields: bit 0 the side (see hullgeom.cpp), bit 1
// "a triangle feature", bits 2.. the triangle's index in pTrianglesArray. Written through a cast like
// sContactSide: the original keeps the flag update behind the record's earlier stores (0x50ba00).
struct sContactTri {
	unsigned short Side : 1;
	unsigned short m_tri : 1;
	unsigned short m_index : 14;
};

// Marks the record as a feature of the triangle (the shape of all the places that do it).
inline void FUN_inline_SetTriangle(sContact* p_rec, scTriangle* p_tri)
{
	sContactTri* f = (sContactTri*) &p_rec->m_unk0x4a;
	f->m_tri = 1;
	f->m_index = p_tri - pTrianglesArray;
}

// The sphere against one triangle: p_dist is the distance of the centre from the plane. Adds the
// feature the sphere touches (the face, an edge or a corner) to the hits.
// Dot product summed z, y, x (the order of every sum in 0x50b4a0). The named result is the copy-after-def
// x87f found with ilsolve (dvx1: natural form of the former `float cross; side = cross;` device).
static inline float FUN_inline_DotZyx(const Vector& p_a, const Vector& p_b)
{
	float r = p_a.m_z * p_b.m_z + p_a.m_y * p_b.m_y + p_a.m_x * p_b.m_x;
	return r;
}

// FUNCTION: LEGORACERS2 0x50b4a0
int scTriangle::FUN_0050b4a0(const scSphere& p_sphere, float p_dist, scColl& p_coll)
{
	int prev = 2;
	float rem = p_sphere.m_radiusSq - p_dist * p_dist;
	sContact* rec;
	sHullVertex* vertex;
	{ // match-only: block scope for rel/edge keeps them out of the points-to lists of the m_verts loads (xr29)
	Vector rel = p_sphere.m_centre;
	rel.m_x -= m_verts[2]->m_unk0x00.m_x;
	rel.m_y -= m_verts[2]->m_unk0x00.m_y;
	rel.m_z -= m_verts[2]->m_unk0x00.m_z;
	int i = 0;
	Vector edge;
	float side;

	while (1) {
		edge = m_verts[i]->m_unk0x00;
		sHullVertex* vp = m_verts[prev];
		edge.m_x -= vp->m_unk0x00.m_x;
		edge.m_y -= vp->m_unk0x00.m_y;
		edge.m_z -= vp->m_unk0x00.m_z;
		// the original holds &m_normal in a register across the loop: an inline cross product (b362)
		Vector c;
		c.FUN_inline_Cross(edge, m_normal);
		side = FUN_inline_DotZyx(c, rel);
		if (side > 0.0f) {
			break;
		}
		rel.m_x -= edge.m_x;
		rel.m_y -= edge.m_y;
		rel.m_z -= edge.m_z;
		prev = i;
		i++;
		if (i >= 3) {
			return FUN_0050ba00(this, &m_normal, p_sphere.m_radius, (float*) &p_sphere, p_dist, &p_coll);
		}
	}

	float lenSq = edge.m_z * edge.m_z + edge.m_y * edge.m_y + edge.m_x * edge.m_x;
	float inv = 1.0f / lenSq;
	if (inv * side * side > rem) {
		return 0;
	}

	float rz = rel.m_z;
	float ry = rel.m_y;
	float dot = edge.m_z * rz + edge.m_y * ry + edge.m_x * rel.m_x;
	if (dot < 0.0f) {
		float r2 = rel.m_z * rel.m_z + rel.m_y * rel.m_y + rel.m_x * rel.m_x;
		if (r2 > p_sphere.m_radiusSq) {
			return 0;
		}
		float len = sqrtf(r2);
		vertex = m_verts[prev];
		if (len < 0.0001f) {
			return 0;
		}
		// match-only: rem reused for the scale (ilsolve merge, b362; the original shares one slot)
		rel.m_x *= (rem = -1.0f / len);
		rel.m_y *= rem;
		rel.m_z *= rem;
		rec = p_coll.AddPointCollision(vertex);
		if (rec == 0) {
			return 0;
		}
		rec->m_unk0x00 = vertex->m_unk0x00;
		FUN_inline_SetTriangle(rec, this);
		rec->m_unk0x0c = vertex->m_unk0x0c;
		FUN_inline_ScaleCalled(rec->m_unk0x0c, -1.0f);
		rec->m_unk0x18 = rec->m_unk0x0c;
		rec->m_unk0x24 = p_sphere.FindCollisionDepth(&rec->m_unk0x00, &rec->m_unk0x18);
		return 1;
	}

	float dotSq = dot * dot;
	float proj = dotSq * (1.0f / lenSq);
	if (proj > lenSq) {
		rel.m_x -= edge.m_x;
		rel.m_y -= edge.m_y;
		rel.m_z -= edge.m_z;
		float r2 = rel.FUN_00431ef0(rel);
		if (r2 > p_sphere.m_radiusSq) {
			return 0;
		}
		float len = sqrtf(r2);
		vertex = m_verts[i];
		if (len < 0.0001f) {
			return 0;
		}
		FUN_inline_ScaleCalled(rel, -1.0f / len);
		rec = p_coll.AddPointCollision(vertex);
		if (rec == 0) {
			return 0;
		}
		rec->m_unk0x00 = vertex->m_unk0x00;
	} else {
		float r2 = rel.FUN_00431ef0(rel);
		if (r2 - proj > p_sphere.m_radiusSq) {
			return 0;
		}
		// match-only: rem reused once more for the edge parameter (ilsolve merge, b362)
		rem = dot * inv;
		edge.m_x = edge.m_x * rem;
		edge.m_y = edge.m_y * rem;
		edge.m_z = edge.m_z * rem;
		return FUN_0050bc70(this, (float*) &p_sphere, m_verts[prev], m_verts[i], (float*) &edge, m_verts[prev], rem, &p_coll);
	}
	}

	FUN_inline_SetTriangle(rec, this);
	rec->m_unk0x0c = vertex->m_unk0x0c;
	FUN_inline_ScaleCalled(rec->m_unk0x0c, -1.0f);
	rec->m_unk0x18 = rec->m_unk0x0c;
	rec->m_unk0x24 = p_sphere.FindCollisionDepth(&rec->m_unk0x00, &rec->m_unk0x18);
	return 1;
}

inline int FUN_inline_FindVert(scColl* p_h, sHullVertex* p_v)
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

inline int FUN_inline_FindEdge(scColl* p_h, sHullVertex* p_v)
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

inline int FUN_inline_FindTri(scColl* p_h, sHullVertex* p_v)
{
	scTriangle** t = p_h->m_tris;
	int n = p_h->m_numA;
	for (; n > 0; n--, t++) {
		scTriangle* tri = *t;
		if (tri->m_verts[0] == p_v || tri->m_verts[1] == p_v || tri->m_verts[2] == p_v) {
			return p_h->m_numA - n;
		}
	}
	return -1;
}

inline void FUN_inline_FreeVert(scColl* p_h, int p_i)
{
	p_h->m_verts[p_i] = (sHullVertex*) p_h->m_unk0x2c0[1];
	p_h->m_unk0x2c0[1] = p_i;
	p_h->m_numB--;
}

inline void FUN_inline_FreeEdge(scColl* p_h, int p_i)
{
	p_h->m_edges[p_i].m_a = (sHullVertex*) p_h->m_unk0x2c0[0];
	p_h->m_edges[p_i].m_b = (sHullVertex*) p_h->m_unk0x2c0[0];
	p_h->m_unk0x2c0[0] = p_i;
	p_h->m_numC--;
}

// A new vertex feature (not already a feature, an edge end or a corner of a feature triangle).
// FUNCTION: LEGORACERS2 0x50b910
sContact* scColl::AddPointCollision(sHullVertex* p_v)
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
	if (m_unk0x2c0[1] >= 0) {
		slot = m_unk0x2c0[1];
		m_unk0x2c0[1] = (int) m_verts[slot];
	}
	m_numB = n + 1;
	m_verts[slot] = p_v;
	return &m_recsB[slot];
}

// The sphere is in front of the triangle's face: adds the face feature (and drops the corner and
// edge features of its corners, which it covers). p_dist is the sphere's distance from the plane.
// The first feature triangle facing (almost) the same way as p_tri.
inline int FUN_inline_FindFacing(scColl* p_h, scTriangle* p_tri)
{
	scTriangle** t = p_h->m_tris;
	int n = p_h->m_numA;
	for (; n > 0; n--, t++) {
		if ((*t)->m_normal.FUN_00431ef0(p_tri->m_normal) > 0.99f) {
			return p_h->m_numA - n;
		}
	}
	return -1;
}

// Takes a triangle slot (from the free list first) for p_tri.
inline sContact* FUN_inline_AddTri(scColl* p_h, scTriangle* p_tri)
{
	int slot = p_h->m_numA;
	if (p_h->m_unk0x2c0[2] >= 0) {
		slot = p_h->m_unk0x2c0[2];
		p_h->m_unk0x2c0[2] = (int) p_h->m_tris[slot];
	}
	p_h->m_numA++;
	p_h->m_tris[slot] = p_tri;
	return &p_h->m_recsA[slot];
}

// FUNCTION: LEGORACERS2 0x50ba00
int FUN_0050ba00(scTriangle* p_tri, Vector* p_normal, float p_radius, float* p_centre, float p_dist, scColl* p_hits)
{
	float depth = p_radius - p_dist;
	sContact* rec;
	int corner;
	if (p_hits->m_numA >= 0x10) {
		goto fail;
	}

	for (corner = 0; corner < 3; corner++) {
		int slot = p_hits->FUN_0050bc00(p_tri->m_verts[corner]);
		if (slot >= 0) {
			FUN_inline_FreeVert(p_hits, slot);
		}
		int edge = p_hits->FUN_0050bbd0(p_tri->m_verts[corner]);
		if (edge >= 0) {
			p_hits->FUN_0050bc30(edge);
		}
	}

	if (FUN_inline_FindFacing(p_hits, p_tri) >= 0) {
		goto fail;
	}
	rec = FUN_inline_AddTri(p_hits, p_tri);
	if (rec == 0) {
	fail:
		return 0;
	}

	rec->m_unk0x0c = *p_normal;
	rec->m_unk0x0c *= -1.0f;
	rec->m_unk0x18 = rec->m_unk0x0c;
	rec->m_unk0x24 = depth;
	rec->m_unk0x00 = *(Vector*) p_centre;
	float push = -p_dist;
	rec->m_unk0x00.m_x = push * p_normal->m_x + rec->m_unk0x00.m_x;
	rec->m_unk0x00.m_y = push * p_normal->m_y + rec->m_unk0x00.m_y;
	rec->m_unk0x00.m_z = push * p_normal->m_z + rec->m_unk0x00.m_z;
	FUN_inline_SetTriangle(rec, p_tri);
	return 1;
}

// FUNCTION: LEGORACERS2 0x50bbd0
int scColl::FUN_0050bbd0(sHullVertex* p_v)
{
	int n = m_numC;
	sUnk0x5071c0* edge = m_edges;
	for (; n > 0; n--, edge++) {
		if (edge->m_a == p_v || edge->m_b == p_v) {
			return m_numC - n;
		}
	}
	return -1;
}

// FUNCTION: LEGORACERS2 0x50bc00
int scColl::FUN_0050bc00(sHullVertex* p_v)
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
void scColl::FUN_0050bc30(int p_i)
{
	m_edges[p_i].m_a = (sHullVertex*) m_unk0x2c0[0];
	m_edges[p_i].m_b = (sHullVertex*) m_unk0x2c0[0];
	m_unk0x2c0[0] = p_i;
	m_numC--;
}

// Takes an edge feature slot for the edge a - b and returns its contact record, or 0 when the
// edge is already known, is an edge of a feature triangle or the list is full (the original tests
// the returned address for 0, so this was a function returning the record).
inline sContact* FUN_inline_AddEdge(scColl* p_hits, sHullVertex* p_a, sHullVertex* p_b)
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
	float bx = p_t * p_b->m_unk0x0c.m_x;
	p_out->m_unk0x0c.m_x = m * p_a->m_unk0x0c.m_x + bx;
	p_out->m_unk0x0c.m_y = p_t * p_b->m_unk0x0c.m_y + m * p_a->m_unk0x0c.m_y;
	p_out->m_unk0x0c.m_z = p_t * p_b->m_unk0x0c.m_z + m * p_a->m_unk0x0c.m_z;
}

// The sphere touches the edge a - b at the fraction p_t along it: adds an edge feature with the
// interpolated normal. Returns 0 when the edge is already known or an edge of a feature triangle.
// FUNCTION: LEGORACERS2 0x50bc70
int FUN_0050bc70(scTriangle* p_tri, float* p_sphere, sHullVertex* p_v0, sHullVertex* p_v1, float* p_unused2, sHullVertex* p_unused3, float p_t, scColl* p_hits)
{
	sContact* rec = FUN_inline_AddEdge(p_hits, p_v0, p_v1);
	if (rec == 0) {
		return 0;
	}

	FUN_inline_SetTriangle(rec, p_tri);

	sHullVertex hit;
	FUN_inline_Lerp(&hit, p_v0, p_v1, p_t);
	rec->m_unk0x00 = hit.m_unk0x00;
	rec->m_unk0x0c = hit.m_unk0x0c;

	float lenSq = rec->m_unk0x0c.FUN_00431ef0(rec->m_unk0x0c);
	if (lenSq < 0.00001f) {
		return 0;
	}

	float len = -sqrtf(lenSq);
	rec->m_unk0x0c *= 1.0f / len;
	rec->m_unk0x18 = rec->m_unk0x0c;
	rec->m_unk0x24 = ((scSphere*) p_sphere)->FindCollisionDepth(&rec->m_unk0x00, &rec->m_unk0x0c);
	return 1;
}

// The triangle slot that has p_a or p_b as a corner.
// FUNCTION: LEGORACERS2 0x50bea0
int scColl::FUN_0050bea0(sHullVertex* p_v0, sHullVertex* p_v1)
{
	int n = m_numA;
	scTriangle** t = m_tris;
	for (; n > 0; n--, t++) {
		sHullVertex** v = (*t)->m_verts;
		int j;
		for (j = 0; j < 3; j++, v++) {
			if (*v == p_v0 || *v == p_v1) {
				return m_numA - n;
			}
		}
	}
	return -1;
}

// FUNCTION: LEGORACERS2 0x50bef0
int scColl::FUN_0050bef0(sHullVertex* p_v0, sHullVertex* p_v1)
{
	int left = m_numC;
	sUnk0x5071c0* edge = m_edges;
	for (; left > 0; left--, edge++) {
		if (edge->m_a == p_v0 && edge->m_b == p_v1) {
			return m_numC - left;
		}
	}
	return -1;
}

// Frees the vertex features of a and b (an edge covers its end points).
// FUNCTION: LEGORACERS2 0x50bf30
void scColl::FUN_0050bf30(sHullVertex* p_v0, sHullVertex* p_v1)
{
	int i = FUN_inline_FindVert(this, p_v0);
	if (i >= 0) {
		m_verts[i] = (sHullVertex*) m_unk0x2c0[1];
		m_unk0x2c0[1] = i;
		m_numB--;
	}
	i = FUN_inline_FindVert(this, p_v1);
	if (i >= 0) {
		m_verts[i] = (sHullVertex*) m_unk0x2c0[1];
		m_unk0x2c0[1] = i;
		m_numB--;
	}
}

// A ray against the triangle: hits when the ray starts in front of the plane, points into it, the
// hit is nearer than the t in p_c's depth field and lies inside the three edges. Fills the record p_c.
// FUNCTION: LEGORACERS2 0x50bfd0
int scTriangle::RayIntersect(const Vector& p_origin, const Vector& p_dir, sContact& p_out)
{
	float dist = m_d - p_origin.FUN_inline_Dot(m_normal);
	if (dist <= 0.0000001f) {
		float denom = p_dir.FUN_inline_Dot(m_normal);
		if (denom > -0.0000001f) {
			return 0;
		}

		float t = dist / denom;
		if (t <= p_out.m_unk0x24 && t >= 0.0f) {
			Vector hitPos = p_origin;
			hitPos.m_x = t * p_dir.m_x + hitPos.m_x;
			hitPos.m_y = t * p_dir.m_y + hitPos.m_y;
			hitPos.m_z = t * p_dir.m_z + hitPos.m_z;

			Vector edge = m_verts[1]->m_unk0x00;
			Vector toHit = m_verts[0]->m_unk0x00;
			edge -= toHit;
			toHit -= hitPos;
			Vector cross;
			cross.FUN_inline_Cross(toHit, edge);
			float side0 = m_normal.FUN_inline_Dot(cross);
			if (side0 >= -0.0000001f) {
				edge = m_verts[2]->m_unk0x00;
				toHit = m_verts[1]->m_unk0x00;
				edge -= toHit;
				toHit -= hitPos;
				cross.FUN_inline_Cross(toHit, edge);
				float side1 = m_normal.FUN_inline_Dot(cross);
				if (side1 >= -0.0000001f) {
					edge = m_verts[0]->m_unk0x00;
					toHit = m_verts[2]->m_unk0x00;
					edge -= toHit;
					toHit -= hitPos;
					cross.FUN_inline_Cross(toHit, edge);
					float side2 = m_normal.FUN_00431ef0(cross);
					if (side2 >= -0.0000001f) {
						p_out.m_unk0x24 = t;
						p_out.m_unk0x0c = m_normal;
						p_out.m_unk0x00 = hitPos;
						// the ray hit sets the flags word directly (its update is not held behind the stores above)
						p_out.m_unk0x4a |= 2;
						p_out.m_unk0x4a = (unsigned short) ((this - pTrianglesArray) * 4) | (p_out.m_unk0x4a & 3);
						p_out.m_unk0x18 = m_normal;
						return 1;
					}
				}
			}
		}
	}

	return 0;
}

// The corner with the smallest dot product with p_dir.
// FUNCTION: LEGORACERS2 0x50c390
sHullVertex* scTriangle::FUN_0050c390(float* p_dir)
{
	sHullVertex* v0 = m_verts[0];
	float d0 = v0->m_unk0x00.m_x * p_dir[0] + v0->m_unk0x00.m_y * p_dir[1] + v0->m_unk0x00.m_z * p_dir[2];
	sHullVertex* best = v0;
	sHullVertex* v1 = m_verts[1];
	float d1 = v1->m_unk0x00.m_x * p_dir[0] + v1->m_unk0x00.m_y * p_dir[1] + v1->m_unk0x00.m_z * p_dir[2];
	if (d1 < d0) {
		best = v1;
		d0 = d1;
	}
	sHullVertex* v2 = m_verts[2];
	if (v2->m_unk0x00.m_x * p_dir[0] + v2->m_unk0x00.m_y * p_dir[1] + v2->m_unk0x00.m_z * p_dir[2] < d0) {
		return v2;
	}
	return best;
}

inline sContact* FUN_inline_AddVert(scColl* p_h, sHullVertex* p_v)
{
	if (p_h->FUN_0050bc00(p_v) >= 0) {
		return 0;
	}
	if (p_h->FUN_0050bbd0(p_v) >= 0) {
		return 0;
	}
	if (p_h->FUN_0050ca30(p_v) >= 0) {
		return 0;
	}
	int n = p_h->m_numB;
	if (n >= 0x20) {
		return 0;
	}
	int slot = n;
	if (p_h->m_unk0x2c0[1] >= 0) {
		slot = p_h->m_unk0x2c0[1];
		p_h->m_unk0x2c0[1] = (int) p_h->m_verts[slot];
	}
	p_h->m_numB = n + 1;
	p_h->m_verts[slot] = p_v;
	return &p_h->m_recsB[slot];
}

inline sContact* FUN_inline_AddEdgeOf(scColl* p_h, sHullVertex* p_a, sHullVertex* p_b, scTriangle* p_tri)
{
	int known = p_h->FUN_0050bef0(p_a, p_b);
	if (p_tri == 0) {
		if (known >= 0) {
			return 0;
		}
		if (p_h->FUN_0050bea0(p_a, p_b) >= 0) {
			return 0;
		}
		int n = p_h->m_numC;
		if (n >= 0x20) {
			return 0;
		}
		int idx = n;
		if (p_h->m_unk0x2c0[0] >= 0) {
			idx = p_h->m_unk0x2c0[0];
			p_h->m_unk0x2c0[0] = (int) p_h->m_edges[idx].m_a;
		}
		p_h->m_numC = n + 1;
		p_h->m_edges[idx].m_a = p_a;
		p_h->m_edges[idx].m_b = p_b;
		p_h->FUN_0050bf30(p_a, p_b);
		return &p_h->m_recsC[idx];
	}
	if (p_h->FUN_0050bea0(p_a, p_b) >= 0) {
		return 0;
	}
	if (known >= 0) {
		p_h->m_edges[known].m_d = p_tri;
		return 0;
	}
	int n = p_h->m_numC;
	if (n >= 0x20) {
		return 0;
	}
	int idx = n;
	if (p_h->m_unk0x2c0[0] >= 0) {
		idx = p_h->m_unk0x2c0[0];
		p_h->m_unk0x2c0[0] = (int) p_h->m_edges[idx].m_a;
	}
	p_h->m_numC = n + 1;
	p_h->m_edges[idx].m_a = p_a;
	p_h->m_edges[idx].m_b = p_b;
	p_h->m_edges[idx].m_c = p_tri;
	p_h->m_edges[idx].m_d = 0;
	p_h->FUN_0050bf30(p_a, p_b);
	return &p_h->m_recsC[idx];
}

inline float FUN_inline_AbsRef(const float& p_x)
{
	int bits = *(int*) &p_x;
	bits &= 0x7fffffff;
	return *(float*) &bits;
}

inline float FUN_inline_AbsVal(float p_x)
{
	int bits = *(int*) &p_x;
	bits &= 0x7fffffff;
	return *(float*) &bits;
}

inline float FUN_inline_SubDot(Vector p_a, const Vector& p_b, const Vector& p_n)
{
	Vector d;
	d.m_x = p_a.m_x - p_b.m_x;
	d.m_y = p_a.m_y - p_b.m_y;
	d.m_z = p_a.m_z - p_b.m_z;
	return d.FUN_inline_Dot(p_n);
}

inline void FUN_inline_AddScaled(Vector& p_d, const Vector& p_v, float p_s)
{
	p_d.m_x = p_v.m_x * p_s + p_d.m_x;
	p_d.m_y = p_v.m_y * p_s + p_d.m_y;
	p_d.m_z = p_v.m_z * p_s + p_d.m_z;
}

inline void FUN_inline_Between(sHullVertex* p_out, sHullVertex* p_a, sHullVertex* p_b, float p_t)
{
	p_out->FUN_0050c9b0(p_a, p_b, p_t);
}

// A box against one triangle: adds the feature the box rests on (the face, a corner or an edge).
// FUNCTION: LEGORACERS2 0x50c410
int scTriangle::FUN_0050c410(const scOBox& p_box, scColl& p_coll)
{
	Vector axis;
	float depth;
	int kind;

	if (!FastMinAxisOverlap(p_box, axis, depth, kind)) {
		return 0;
	}

	switch (kind) {
	case 0: {
		if (p_coll.m_numA < 0x10) {
			p_coll.FUN_0050cad0(this);
			if (p_coll.FindCoplanarPlane(m_normal) < 0) {
				sContact* rec = FUN_inline_AddTri(&p_coll, this);
				if (rec != 0) {
					p_box.FindMax((float*) &axis, (float*) rec);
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
		sContact* rec = FUN_inline_AddVert(&p_coll, v);
		if (rec != 0) {
			rec->m_unk0x00 = v->m_unk0x00;
			rec->m_unk0x0c = axis;
			// Flags written here, not through FUN_inline_SetTriangle: the inline's call boundary keeps the
			// m_unk0x0c/m_unk0x18 copies in source order (xr68).
			((sContactTri*) &rec->m_unk0x4a)->m_tri = 1;
			((sContactTri*) &rec->m_unk0x4a)->m_index = this - pTrianglesArray;
			rec->m_unk0x18 = rec->m_unk0x0c;
			rec->m_unk0x24 = p_box.FindCollisionDepth(rec->m_unk0x00, rec->m_unk0x0c);
			return 1;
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
		second[0] = 1;
		first[0] = 0;
		first[1] = 0;
		first[2] = 1;
		int edge = kind - 4;
		int axisIdx = edge / 3;
		int k = edge - axisIdx * 3;
		sHullVertex* vb = m_verts[second[k]];
		sHullVertex* va = m_verts[first[k]];
		sContact* rec = FUN_inline_AddEdgeOf(&p_coll, vb, va, this);
		if (rec != 0) {
			Vector corner;
			p_box.FindMax((float*) &axis, (float*) &corner);
			const float* A = (const float*) &p_box + axisIdx * 3 + 3;
			Vector cr;
			cr.FUN_inline_Cross(axis, *(const Vector*) A);
			// The sums keep the (x + y) + z association (FUN_inline_Dot); reassociated as z, y, x the race diverged by
			// one ulp at frame 1404 (rtgate / bisect on 0x50c410, notes/workers/b104.md session 2).
			float cornerDot = corner.FUN_inline_Dot(cr);
			float denom = FUN_inline_SubDot(va->m_unk0x00, vb->m_unk0x00, cr);
			if (FUN_inline_AbsVal(denom) < 0.0000001f) {
				p_coll.FUN_0050bc30(rec - p_coll.m_recsC);
				return 0;
			}

			sHullVertex tmp;
			float cry = cr.m_y;
			// match-only DOUBLE-PAREN: likely a macro around the (z + y) pair of the dot (pe2: its second layer keeps a latency pseudo)
			float t = (cornerDot - (cr.m_x * vb->m_unk0x00.m_x + ((cr.m_z * vb->m_unk0x00.m_z + cry * vb->m_unk0x00.m_y)))) / denom;
			// t is address-taken in the original: the quotient is stored and reloaded for the push (xr68).
			float* pt = &t;
			tmp.FUN_0050c9b0(vb, va, *pt);
			rec->m_unk0x00 = tmp.m_unk0x00;
			return 1;
		}
		break;
	}
	}
	return 0;
}

// this = a * (1 - t) + b * t
// FUNCTION: LEGORACERS2 0x50c9b0
int sHullVertex::FUN_0050c9b0(sHullVertex* p_v0, sHullVertex* p_v1, float p_t)
{
	float inv = 1.0f - p_t;
	m_unk0x00.m_x = p_t * p_v1->m_unk0x00.m_x + inv * p_v0->m_unk0x00.m_x;
	m_unk0x00.m_y = p_t * p_v1->m_unk0x00.m_y + inv * p_v0->m_unk0x00.m_y;
	m_unk0x00.m_z = p_t * p_v1->m_unk0x00.m_z + inv * p_v0->m_unk0x00.m_z;
	float bx = p_t * p_v1->m_unk0x0c.m_x;
	m_unk0x0c.m_x = inv * p_v0->m_unk0x0c.m_x + bx;
	m_unk0x0c.m_y = p_t * p_v1->m_unk0x0c.m_y + inv * p_v0->m_unk0x0c.m_y;
	m_unk0x0c.m_z = p_t * p_v1->m_unk0x0c.m_z + inv * p_v0->m_unk0x0c.m_z;
	return 1;
}

// The triangle slot that has p_v as a corner.
// FUNCTION: LEGORACERS2 0x50ca30
int scColl::FUN_0050ca30(sHullVertex* p_v)
{
	scTriangle** t = m_tris;
	int n = m_numA;
	for (; n > 0; n--, t++) {
		scTriangle* tri = *t;
		if (tri->m_verts[0] == p_v || tri->m_verts[1] == p_v || tri->m_verts[2] == p_v) {
			return m_numA - n;
		}
	}
	return -1;
}

// The triangle slot whose normal is almost p_normal.
// FUNCTION: LEGORACERS2 0x50ca70
int scColl::FindCoplanarPlane(const Vector& p_normal) const
{
	scTriangle* const* tri = m_tris;
	int cnt = m_numA;
	for (; cnt > 0; cnt--, tri++) {
		Vector* n = &(*tri)->m_normal;
		if (n->m_z * p_normal.m_z + n->m_y * p_normal.m_y + n->m_x * p_normal.m_x > 0.99f) {
			return m_numA - cnt;
		}
	}
	return -1;
}

// Drops the vertex and edge features that touch the triangle's corners.
// FUNCTION: LEGORACERS2 0x50cad0
void scColl::FUN_0050cad0(scTriangle* p_tri)
{
	int corner;
	for (corner = 0; corner < 3; corner++) {
		int i = FUN_inline_FindVert(this, p_tri->m_verts[corner]);
		if (i >= 0) {
			FUN_inline_FreeVert(this, i);
		}
		i = FUN_inline_FindEdge(this, p_tri->m_verts[corner]);
		if (i >= 0) {
			FUN_inline_FreeEdge(this, i);
		}
	}
}

// The dot product in x, z, y order (file-local inline; 0x50cba0's face test).
static inline float FUN_inline_DotXZY(const Vector& p_a, const Vector& p_b)
{
	return (p_a.m_x * p_b.m_x + p_a.m_z * p_b.m_z) + p_a.m_y * p_b.m_y;
}

// The least penetration axis of the box and the triangle: returns the axis (pointing from the box
// into the triangle), its depth and which of the 13 candidates it is (0 face, 1-3 box axes, 4-12 edges).
// FUNCTION: LEGORACERS2 0x50cba0
int scTriangle::FastMinAxisOverlap(const scOBox& p_box, Vector& p_axis, float& p_depth, int& p_index) const
{
	float x;
	sSatAxis axes[13];
	if (!FastOverlap(p_box, axes)) {
		return 0;
	}

	sSatAxis* axis = axes;
	int i;
	p_index = 0;
	p_depth = 10000000.0f;
	for (i = 0; i < 4; i++, axis++) {
		float sum = axis->m_max + axis->m_radius;
		x = axis->m_radius; // match-only: dead store; one `x` shared with loop 2 (lastmile merge_locals, 98.8 -> 100)
		float diff = axis->m_radius - axis->m_min;
		if (FUN_inline_DotXZY(axis->m_axis, m_normal) > 0.0f) {
			if (sum < p_depth - 0.01f) {
				p_index = i;
				p_depth = sum;
				axis->m_axis *= -1.0f;
			}
		}
		else if (p_depth - 0.001f > diff) {
			p_index = i;
			p_depth = diff;
		}
	}

	for (; i < 13; i++, axis++) {
		float sum = axis->m_max + axis->m_radius;
		float diff = axis->m_radius - axis->m_min;
		float z = axis->m_axis.m_z;
		float y = axis->m_axis.m_y;
		x = axis->m_axis.m_x;
		float lenSq = (z * z + x * x) + y * y;
		if (lenSq >= 0.0000001f) {
			float inv = 1.0f / sqrtf(lenSq);
			if (sum < diff) {
				float depth = inv * sum;
				if (depth < p_depth - 0.001f) {
					p_index = i;
					p_depth = depth;
					axis->m_axis *= -inv;
				}
			}
			else {
				float depth = inv * diff;
				if (depth < p_depth - 0.01f) {
					p_index = i;
					p_depth = depth;
					axis->m_axis.m_x = inv * axis->m_axis.m_x;
					axis->m_axis.m_y = inv * axis->m_axis.m_y;
					axis->m_axis.m_z = inv * axis->m_axis.m_z;
				}
			}
		}
	}

	p_axis = axes[p_index].m_axis;
	return 1;
}

inline void FUN_inline_AbsRef(float& p_x)
{
	*(int*) &p_x &= 0x7fffffff;
}

// match-only: the original expands the inline body of 0x50d770 at six edge axes of 0x50cdb0 and a similar body
// at its three box axes, with the cross 0x4d5be0, the dot 0x431ef0 and the test 0x50d740 inline in the header
// and cut by the inline budget (axes 1-3: dot inline, test called; axes 4-6: cross called, first dot inline,
// second dot and test called; axes 7-9: all called; axes 10-12: 0x50d770 called). Our caller is ~1400 IL units
// bigger at axis 4 than that cut allows (notes/workers/b23.md), so the cut is written out by hand here.
struct sHullSatAxis : public sSatAxis {
	// the dot 0x431ef0 where the original inlines it (p_p first, z + y first)
	static float FUN_inline_Dot(const Vector& p_p, const Vector& p_axis)
	{
		return ((p_p.m_z * p_axis.m_z) + (p_p.m_y * p_axis.m_y)) + (p_p.m_x * p_axis.m_x);
	}
	void FUN_inline_Extents(float p_s, float p_sign)
	{
		float sum = p_sign + p_s;
		if ((*(unsigned int*) &p_sign) & 0x80000000) {
			m_max = p_s;
			m_min = sum;
		} else {
			m_min = p_s;
			m_max = sum;
		}
	}
	// axes 1-3: one of the box's axes; p_d1 / p_d2 come in as the projections of the triangle's edges and are turned into
	// the projections of its other two vertices in place
	int FUN_inline_BoxAxis(const Vector* p_axis, float p_radius, const Vector* p_p, float p_d1, float p_d2)
	{
		m_axis = *p_axis;
		m_radius = p_radius;
		float s = FUN_inline_Dot(*p_p, m_axis);
		p_d1 += s;
		p_d2 += s;
		m_min = s > p_d1 ? p_d1 : s;
		m_min = m_min > p_d2 ? p_d2 : m_min;
		m_max = s <= p_d1 ? p_d1 : s;
		m_max = m_max <= p_d2 ? p_d2 : m_max;
		return FUN_0050d740();
	}
	// axes 4-6: 0x50d770 with the first dot inline
	int FUN_inline_EdgeA(const Vector* p_a, const Vector* p_b, float p_radius, const Vector* p_p, const Vector* p_q)
	{
		((sVec3Cross*) &m_axis)->FUN_004d5be0(p_a, p_b);
		m_radius = p_radius;
		float s = FUN_inline_Dot(*p_p, m_axis);
		float sign = p_q->FUN_00431ef0(m_axis);
		FUN_inline_Extents(s, sign);
		return FUN_0050d740();
	}
	// axes 7-9: 0x50d770 with every helper called
	int FUN_inline_EdgeB(const Vector* p_a, const Vector* p_b, float p_radius, const Vector* p_p, const Vector* p_q)
	{
		((sVec3Cross*) &m_axis)->FUN_004d5be0(p_a, p_b);
		m_radius = p_radius;
		float s = p_p->FUN_00431ef0(m_axis);
		float sign = p_q->FUN_00431ef0(m_axis);
		FUN_inline_Extents(s, sign);
		return FUN_0050d740();
	}
};

// A box against the triangle: the separating axis test over the triangle normal, the box's three
// axes and the nine edge cross products. Fills the 13 axis records and returns 1 when no axis
// separates them. The box is read as floats: centre (0), axes (3, 6, 9), half extents (12).
// FUNCTION: LEGORACERS2 0x50cdb0
int scTriangle::FastOverlap(const scOBox& p_box, sSatAxis* p_out) const
{
	const Vector* A0 = &p_box.m_axis[0];
	float d = m_d;
	float nx = m_normal.m_x;
	float ny = m_normal.m_y;
	float nz = m_normal.m_z;
	const Vector* A1 = &p_box.m_axis[1];
	const Vector* A2 = &p_box.m_axis[2];

	// rt6: every chain in this function is written with the original's grouping (read from its x87 code)
	float c0 = FUN_inline_AbsBits(ny * A0->m_y + (nz * A0->m_z + nx * A0->m_x));
	float c1 = FUN_inline_AbsBits(nz * A1->m_z + (ny * A1->m_y + nx * A1->m_x));
	float c2 = FUN_inline_AbsBits(nz * A2->m_z + (ny * A2->m_y + nx * A2->m_x));
	float hx = p_box.m_half.m_x;
	float hy = p_box.m_half.m_y;
	p_out->m_radius = ((hx * c0) + (p_box.m_half.m_z * c2)) + (hy * c1);
	p_out->m_min = d - (nz * p_box.m_centre.m_z + (nx * p_box.m_centre.m_x + ny * p_box.m_centre.m_y));
	float bx, by, bz;
	Vector* p1;
	Vector* p2;
	float e01x, e01y, e01z;
	float e02x, e02y, e02z;
	Vector rel;
	float e01a0, e02a0;
	int separated = FUN_inline_AbsBits(p_out->m_min) > p_out->m_radius;
	if (!separated) {
		p_out->m_axis.m_x = nx;
		p_out->m_axis.m_y = ny;
		p_out->m_axis.m_z = nz;
		p_out->m_max = p_out->m_min;
		p_out++;

		bx = m_verts[0]->m_unk0x00.m_x;
		by = m_verts[0]->m_unk0x00.m_y;
		bz = m_verts[0]->m_unk0x00.m_z;
		p1 = &m_verts[1]->m_unk0x00;
		p2 = &m_verts[2]->m_unk0x00;
		e01x = p1->m_x - bx;
		e01y = p1->m_y - by;
		e01z = p1->m_z - bz;
		e02x = p2->m_x - bx;
		e02y = p2->m_y - by;
		e02z = p2->m_z - bz;
		rel.m_x = bx - p_box.m_centre.m_x;
		rel.m_y = by - p_box.m_centre.m_y;
		rel.m_z = bz - p_box.m_centre.m_z;

		e01a0 = e01z * A0->m_z + (e01x * A0->m_x + e01y * A0->m_y);
		e02a0 = ((e02x * A0->m_x) + (e02y * A0->m_y)) + (e02z * A0->m_z);

		// Axis 1: the box's axis 0.
		separated = ((sHullSatAxis*) p_out)->FUN_inline_BoxAxis(A0, p_box.m_half.m_x, &rel, e01a0, e02a0);
	}
	if (separated) {
		return 0;
	}
	p_out++;

	// Axis 2: the box's axis 1.
	float e01a1 = ((e01z * A1->m_z) + (e01y * A1->m_y)) + (e01x * A1->m_x);
	float e02a1 = ((e02z * A1->m_z) + (e02y * A1->m_y)) + (e02x * A1->m_x);
	if (((sHullSatAxis*) p_out)->FUN_inline_BoxAxis(A1, p_box.m_half.m_y, &rel, e01a1, e02a1)) {
		return 0;
	}
	p_out++;

	// Axis 3: the box's axis 2.
	nx = ((e01y * A2->m_y) + (e01x * A2->m_x)) + (e01z * A2->m_z);
	d = ((e02y * A2->m_y) + (e02x * A2->m_x)) + (e02z * A2->m_z);
	if (((sHullSatAxis*) p_out)->FUN_inline_BoxAxis(A2, p_box.m_half.m_z, &rel, nx, d)) {
		return 0;
	}
	p_out++;

	// The nine edge axes: the box's axes crossed with the triangle's edges. The edges are used through
	// copies from here on (the original copies both into new slots before the first cross product).

	FUN_inline_AbsRef(e01a1);
	FUN_inline_AbsRef(nx);
	Vector f01;
	Vector f02;
	f01.m_x = e01x;
	f01.m_y = e01y;
	f01.m_z = e01z;
	f02.m_x = e02x;
	f02.m_y = e02y;
	f02.m_z = e02z;
	if (((sHullSatAxis*) p_out)->FUN_inline_EdgeA(A0, &f01, (e01a1 * p_box.m_half.m_z) + (nx * p_box.m_half.m_y), &rel, &f02)) {
		return 0;
	}
	p_out++;

	FUN_inline_AbsRef(e02a1);
	FUN_inline_AbsRef(d);
	if (((sHullSatAxis*) p_out)->FUN_inline_EdgeA(A0, &f02, (e02a1 * p_box.m_half.m_z) + (d * p_box.m_half.m_y), &rel, &f01)) {
		return 0;
	}
	p_out++;

	Vector e12 = f02;
	e12.m_x = e12.m_x - f01.m_x;
	e12.m_y = e12.m_y - f01.m_y;
	e12.m_z = e12.m_z - f01.m_z;
	float e12a2 = FUN_inline_AbsBits(((e12.m_y * A2->m_y) + (e12.m_x * A2->m_x)) + (e12.m_z * A2->m_z));
	float e12a1 = FUN_inline_AbsBits(((e12.m_z * A1->m_z) + (e12.m_y * A1->m_y)) + (e12.m_x * A1->m_x));
	if (((sHullSatAxis*) p_out)->FUN_inline_EdgeA(A0, &e12, (e12a1 * p_box.m_half.m_z) + (e12a2 * p_box.m_half.m_y), &rel, &f01)) {
		return 0;
	}
	p_out++;

	FUN_inline_AbsRef(e01a0);
	FUN_inline_AbsRef(e02a0);
	if (((sHullSatAxis*) p_out)->FUN_inline_EdgeB(A1, &f01, (e01a0 * p_box.m_half.m_z) + (nx * p_box.m_half.m_x), &rel, &f02)) {
		return 0;
	}
	p_out++;

	if (((sHullSatAxis*) p_out)->FUN_inline_EdgeB(A1, &f02, (e02a0 * p_box.m_half.m_z) + (d * p_box.m_half.m_x), &rel, &f01)) {
		return 0;
	}
	p_out++;

	float e12y = e12.m_y;
	float e12a0 = FUN_inline_AbsBits(((e12y * A0->m_y) + (e12.m_x * A0->m_x)) + (e12.m_z * A0->m_z));
	if (((sHullSatAxis*) p_out)->FUN_inline_EdgeB(A1, &e12, (e12a0 * p_box.m_half.m_z) + (e12a2 * p_box.m_half.m_x), &rel, &f01)) {
		return 0;
	}
	p_out++;

	if (p_out->FUN_0050d770(A2, &f01, (e01a0 * p_box.m_half.m_y) + (e01a1 * p_box.m_half.m_x), &rel, &f02)) {
		return 0;
	}
	p_out++;
	if (p_out->FUN_0050d770(A2, &f02, (e02a0 * p_box.m_half.m_y) + (e02a1 * p_box.m_half.m_x), &rel, &f01)) {
		return 0;
	}
	return !p_out[1].FUN_0050d770(A2, &e12, (e12a1 * p_box.m_half.m_x) + (e12a0 * p_box.m_half.m_y), &rel, &f01);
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
int sSatAxis::FUN_0050d770(const Vector* p_u, const Vector* p_v, float p_radius, const Vector* p_p, const Vector* p_q)
{
	m_axis.FUN_inline_Cross(*p_u, *p_v);
	m_radius = p_radius;
	float lo = m_axis.FUN_inline_Dot(*p_p);
	float hi = m_axis.FUN_inline_Dot(*p_q);
	float sum = hi;
	sum += lo;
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
