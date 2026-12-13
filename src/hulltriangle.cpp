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

// Cross product helper 0x4d5be0 (this = a x b), defined in occlusion.cpp.
struct sVec3Cross : public Vector {
	sVec3Cross* FUN_004d5be0(const Vector* p_a, const Vector* p_b);
};

// The flags word of a contact (m_unk0x4a) as bit fields: bit 0 the side (see hullgeom.cpp), bit 1
// "a triangle feature", bits 2.. the triangle's index in pTrianglesArray. Written through a cast like
// sContactSide: the original keeps the flag update behind the record's earlier stores (0x50ba00).
struct sContactTri {
	unsigned short Side : 1;
	unsigned short m_tri : 1;
	unsigned short m_index : 14;
};

// Marks the record as a feature of the triangle (the shape of all the places that do it).
inline void FUN_inline_SetTriangle(sContact* p_rec, const scTriangle* p_tri)
{
	sContactTri* f = (sContactTri*) &p_rec->m_unk0x4a;
	f->m_tri = 1;
	f->m_index = p_tri - pTrianglesArray;
}

// The sphere touches a corner (p_rel = centre - corner, p_r2 its length squared): adds the corner contact.
// Shared by both corner cases; its body gets a nested inline share (ibud2), so the second copy calls `*=`.
inline int FUN_inline_AddCorner(const scTriangle* p_tri, const scSphere& p_sphere, Vector& p_rel, float p_r2, sHullVertex* p_vertex, scColl& p_coll)
{
	if (p_r2 > p_sphere.m_radiusSq) {
		return 0;
	}
	float len = sqrtf(p_r2);
	if (len < 0.0001f) {
		return 0;
	}
	p_rel *= -1.0f / len;
	sContact* rec = p_coll.AddPointCollision(p_vertex);
	if (rec == 0) {
		return 0;
	}
	rec->m_unk0x00 = p_vertex->m_unk0x00;
	sContactTri* f = (sContactTri*) &rec->m_unk0x4a;
	f->m_tri = 1;
	f->m_index = p_tri - pTrianglesArray;
	rec->m_unk0x0c = p_vertex->m_unk0x0c;
	rec->m_unk0x0c *= -1.0f;
	rec->m_unk0x18 = rec->m_unk0x0c;
	rec->m_unk0x24 = p_sphere.FindCollisionDepth(rec->m_unk0x00, rec->m_unk0x18);
	return 1;
}

// The sphere against one triangle: p_dist is the distance of the centre from the plane. Adds the
// feature the sphere touches (the face, an edge or a corner) to the hits.
// FUNCTION: LEGORACERS2 0x50b4a0
int scTriangle::Intersect(const scSphere& p_sphere, float p_dist, scColl& p_coll) const
{
	int prev = 2;
	float rem = p_sphere.m_radiusSq - p_dist * p_dist;
	Vector rel = p_sphere.m_centre;
	rel -= m_verts[2]->m_unk0x00;

	for (int i = 0; i < 3; i++) {
		Vector edge = m_verts[i]->m_unk0x00;
		edge -= m_verts[prev]->m_unk0x00;
		Vector c;
		// the original holds &m_normal in a register across the loop: an inline cross product (b362)
		c.FUN_inline_Cross(edge, m_normal);
		float side = rel.Dot(c);
		if (side > 0.0f) {
			float lenSq = edge.GetLengthSquared();
			float inv = 1.0f / lenSq;
			if (inv * side * side > rem) {
				return 0;
			}
			float dot = rel.m_x * edge.m_x + edge.m_y * rel.m_y + edge.m_z * rel.m_z; // x operands as in the original
			if (dot < 0.0f) {
				float r2 = rel.GetLengthSquared();
				return FUN_inline_AddCorner(this, p_sphere, rel, r2, m_verts[prev], p_coll);
			}
			float dotSq = dot * dot;
			float proj = dotSq * inv;
			if (proj > lenSq) {
				rel -= edge;
				float r2 = FUN_inline_DotCut(rel, rel); // match-only DOT-CUT
				return FUN_inline_AddCorner(this, p_sphere, rel, r2, m_verts[i], p_coll);
			}
			float r2 = FUN_inline_DotCut(rel, rel); // match-only DOT-CUT
			if (r2 - proj > p_sphere.m_radiusSq) {
				return 0;
			}
			float t = dot * inv;
			edge *= t;
			return FUN_0050bc70(this, (float*) &p_sphere, m_verts[prev], m_verts[i], (float*) &edge, m_verts[prev], t, &p_coll);
		}
		rel -= edge;
		prev = i;
	}
	return FUN_0050ba00(this, &m_normal, p_sphere.m_radius, (float*) &p_sphere, p_dist, &p_coll);
}

inline void FUN_inline_FreeVert(scColl* p_h, int p_i)
{
	p_h->m_verts[p_i] = (sHullVertex*) p_h->m_unk0x2c0[1];
	p_h->m_unk0x2c0[1] = p_i;
	p_h->m_numB--;
}

// A new vertex feature (not already a feature, an edge end or a corner of a feature triangle).
// FUNCTION: LEGORACERS2 0x50b910
inline sContact* scColl::AddPointCollision(const sHullVertex* p_v)
{
	if (FUN_0050bc00(p_v) >= 0) {
		return 0;
	}
	if (FUN_0050bbd0(p_v) >= 0) {
		return 0;
	}
	if (FUN_0050ca30(p_v) >= 0) {
		return 0;
	}
	int n = m_numB;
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

// The sphere is in front of the triangle's face: adds the face feature (scColl::AddPlaneCollision, which drops the
// corner and edge features it covers). p_dist is the sphere's distance from the plane.
// FUNCTION: LEGORACERS2 0x50ba00
int FUN_0050ba00(const scTriangle* p_tri, const Vector* p_normal, float p_radius, float* p_centre, float p_dist, scColl* p_hits)
{
	float depth = p_radius - p_dist;
	sContact* rec = p_hits->AddPlaneCollision(p_tri);
	if (rec == 0) {
		return 0;
	}

	rec->m_unk0x0c = *p_normal;
	rec->m_unk0x0c *= -1.0f;
	rec->m_unk0x18 = rec->m_unk0x0c;
	rec->m_unk0x24 = depth;
	rec->m_unk0x00 = *(Vector*) p_centre;
	float push = -p_dist;
	rec->m_unk0x00.AddScaled(*p_normal, push);
	((sContactTri*) &rec->m_unk0x4a)->m_tri = 1;
	((sContactTri*) &rec->m_unk0x4a)->m_index = p_tri - pTrianglesArray;
	return 1;
}

// FUNCTION: LEGORACERS2 0x50bbd0
inline int scColl::FUN_0050bbd0(const sHullVertex* p_v)
{
	int n = m_numC;
	scEdge* edge = m_edges;
	for (; n > 0; n--, edge++) {
		if (edge->m_a == p_v || edge->m_b == p_v) {
			return m_numC - n;
		}
	}
	return -1;
}

// FUNCTION: LEGORACERS2 0x50bc00
inline int scColl::FUN_0050bc00(const sHullVertex* p_v)
{
	const sHullVertex** v = m_verts;
	int n = m_numB;
	for (; n > 0; n--, v++) {
		if (*v == p_v) {
			return m_numB - n;
		}
	}
	return -1;
}

// FUNCTION: LEGORACERS2 0x50bc30
inline void scColl::FUN_0050bc30(int p_i)
{
	m_edges[p_i].m_a = (sHullVertex*) m_unk0x2c0[0];
	m_edges[p_i].m_b = (sHullVertex*) m_unk0x2c0[0];
	m_unk0x2c0[0] = p_i;
	m_numC--;
}

// Frees the edge feature that owns the contact record p_rec. The original refuses FreeEdge (0x50bc30) in 0x50c410
// while inlining the later vertex constructors: only a nested share does that (vc6_inlining ibud2 rule 4; rep7 grid:
// with the call at top level no site / size combination reproduces the call list), so the call sits in this inline.
// match-only NESTED-WRAPPER (rep8): the nesting is compiler-required (rep8: no zero-vector ctor is <= 40 IL, so the
// vertex temp needs more remaining budget than FreeEdge's ~80 IL - impossible at one level), but PS2 has no symbol for
// FreeEdge or any wrapper (MW inlined both), so this name and shape are unbacked. Replace when the real inline is known.
inline void scColl::FreeEdgeCollision(sContact* p_rec)
{
	FUN_0050bc30(p_rec - m_recsC);
}

// Takes an edge feature slot for the edge a - b and returns its contact record, or 0 when the
// edge is already known, is an edge of a feature triangle or the list is full (the original tests
// the returned address for 0, so this was a function returning the record).
inline sContact* FUN_inline_AddEdge(scColl* p_hits, sHullVertex* p_a, sHullVertex* p_b)
{
	if (p_hits->FindEdge(p_a, p_b) >= 0) {
		return 0;
	}

	if (p_hits->FindPlaneWithEdge(p_a, p_b) >= 0) {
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

// this = a * (1 - t) + b * t
// FUNCTION: LEGORACERS2 0x50c9b0
inline int sHullVertex::FUN_0050c9b0(sHullVertex* p_v0, sHullVertex* p_v1, float p_t)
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

// The sphere touches the edge a - b at the fraction p_t along it: adds an edge feature with the
// interpolated normal. Returns 0 when the edge is already known or an edge of a feature triangle.
// FUNCTION: LEGORACERS2 0x50bc70
int FUN_0050bc70(const scTriangle* p_tri, float* p_sphere, sHullVertex* p_v0, sHullVertex* p_v1, float* p_unused2, sHullVertex* p_unused3, float p_t, scColl* p_hits)
{
	sContact* rec = FUN_inline_AddEdge(p_hits, p_v0, p_v1);
	if (rec == 0) {
		return 0;
	}

	FUN_inline_SetTriangle(rec, p_tri);

	sHullVertex hit;
	hit.FUN_0050c9b0(p_v0, p_v1, p_t);
	rec->m_unk0x00 = hit.m_unk0x00;
	rec->m_unk0x0c = hit.m_unk0x0c;

	float lenSq = FUN_inline_DotCut(rec->m_unk0x0c, rec->m_unk0x0c); // match-only DOT-CUT
	if (lenSq < 0.00001f) {
		return 0;
	}

	float len = -sqrtf(lenSq);
	rec->m_unk0x0c *= 1.0f / len;
	rec->m_unk0x18 = rec->m_unk0x0c;
	rec->m_unk0x24 = ((scSphere*) p_sphere)->FindCollisionDepth(rec->m_unk0x00, rec->m_unk0x0c);
	return 1;
}

// The triangle slot that has p_a or p_b as a corner.
// FUNCTION: LEGORACERS2 0x50bea0
inline int scColl::FindPlaneWithEdge(sHullVertex* p_v0, sHullVertex* p_v1)
{
	int n = m_numA;
	const scTriangle** t = m_tris;
	for (; n > 0; n--, t++) {
		sHullVertex* const* v = (*t)->m_verts;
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
int scColl::FindEdge(sHullVertex* p_v0, sHullVertex* p_v1)
{
	int left = m_numC;
	scEdge* edge = m_edges;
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
	int i = FUN_0050bc00(p_v0);
	if (i >= 0) {
		m_verts[i] = (sHullVertex*) m_unk0x2c0[1];
		m_unk0x2c0[1] = i;
		m_numB--;
	}
	i = FUN_0050bc00(p_v1);
	if (i >= 0) {
		m_verts[i] = (sHullVertex*) m_unk0x2c0[1];
		m_unk0x2c0[1] = i;
		m_numB--;
	}
}

// A ray against the triangle: hits when the ray starts in front of the plane, points into it, the
// hit is nearer than the t in p_c's depth field and lies inside the three edges. Fills the record p_c.
// FUNCTION: LEGORACERS2 0x50bfd0
int scTriangle::RayIntersect(const Vector& p_origin, const Vector& p_dir, sContact& p_out) const
{
	float dist = m_d - p_origin.Dot(m_normal);
	if (dist <= 0.0000001f) {
		float denom = m_normal.Dot(p_dir);
		if (denom > -0.0000001f) {
			return 0;
		}

		float t = dist / denom;
		if (t <= p_out.m_unk0x24 && t >= 0.0f) {
			Vector hitPos = p_origin;
			hitPos.AddScaled(p_dir, t);

			Vector edge = m_verts[1]->m_unk0x00;
			Vector toHit = m_verts[0]->m_unk0x00;
			edge -= toHit;
			toHit -= hitPos;
			Vector cross;
			cross.FUN_inline_Cross(toHit, edge);
			if (m_normal.Dot(cross) >= -0.0000001f) {
				edge = m_verts[2]->m_unk0x00;
				toHit = m_verts[1]->m_unk0x00;
				edge -= toHit;
				toHit -= hitPos;
				cross.FUN_inline_Cross(toHit, edge);
				if (m_normal.Dot(cross) >= -0.0000001f) {
					edge = m_verts[0]->m_unk0x00;
					toHit = m_verts[2]->m_unk0x00;
					edge -= toHit;
					toHit -= hitPos;
					cross.FUN_inline_Cross(toHit, edge);
					if (m_normal.Dot(cross) >= -0.0000001f) {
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
sHullVertex* scTriangle::FUN_0050c390(float* p_dir) const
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

inline sContact* FUN_inline_AddEdgeOf(scColl* p_h, sHullVertex* p_a, sHullVertex* p_b, const scTriangle* p_tri)
{
	int known = p_h->FindEdge(p_a, p_b);
	if (p_tri == 0) {
		if (known >= 0) {
			return 0;
		}
		if (p_h->FindPlaneWithEdge(p_a, p_b) >= 0) {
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
	if (p_h->FindPlaneWithEdge(p_a, p_b) >= 0) {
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

inline void FUN_inline_Between(sHullVertex* p_out, sHullVertex* p_a, sHullVertex* p_b, float p_t)
{
	p_out->FUN_0050c9b0(p_a, p_b, p_t);
}

// PS2 scColl::AddPlaneCollision(const scTriangle*) (multidef in scTriangle.cpp = inline): a new face feature for p_tri,
// 0 when the face list is full or a feature face is coplanar. The corner features it covers are dropped first.
inline sContact* scColl::AddPlaneCollision(const scTriangle* p_tri)
{
	if (m_numA >= 0x10) {
		return 0;
	}
	DeletePlaneLinks(p_tri);
	if (FindCoplanarPlane(p_tri->m_normal) >= 0) {
		return 0;
	}
	int slot = m_numA;
	if (m_unk0x2c0[2] >= 0) {
		slot = m_unk0x2c0[2];
		m_unk0x2c0[2] = (int) m_tris[slot];
	}
	m_numA++;
	m_tris[slot] = p_tri;
	return &m_recsA[slot];
}

// A box against one triangle: adds the feature the box rests on (the face, a corner or an edge).
// FUNCTION: LEGORACERS2 0x50c410
int scTriangle::Intersect(const scOBox& p_box, scColl& p_coll) const
{
	Vector axis;
	float depth;
	int kind;

	if (!FastMinAxisOverlap(p_box, axis, depth, kind)) {
		return 0;
	}

	switch (kind) {
	case 0: {
		sContact* rec = p_coll.AddPlaneCollision(this);
		if (rec != 0) {
			p_box.FindMax(*(const Vector*) &axis, (Vector*) rec);
			rec->m_unk0x24 = depth;
			rec->m_unk0x0c = axis;
			rec->m_unk0x18 = axis;
			float d = -depth;
			rec->m_unk0x00.AddScaled(axis, d);
			FUN_inline_SetTriangle(rec, this);
			return 1;
		}
		break;
	}
	case 1:
	case 2:
	case 3: {
		sHullVertex* v = FUN_0050c390((float*) &axis);
		sContact* rec = p_coll.AddPointCollision(v);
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
			p_box.FindMax(*(const Vector*) &axis, (Vector*) &corner);
			Vector cr;
			cr.FUN_inline_Cross(axis, p_box.m_axis[axisIdx]);
			// The sums keep the (x + y) + z association (FUN_inline_Dot); reassociated as z, y, x the race diverged by
			// one ulp at frame 1404 (rtgate / bisect on 0x50c410, notes/workers/b104.md session 2).
			float cornerDot = cr.Dot(corner);
			Vector d = va->m_unk0x00;
			d -= vb->m_unk0x00;
			// One variable for the denominator and then the fraction (rep8): the original keeps both in the same
			// memory home (the dead p_coll slot) and pushes t from it with integer moves.
			float t = d.Dot(cr);
			if (FUN_inline_AbsVal(t) < 0.0000001f) {
				p_coll.FreeEdgeCollision(rec);
				return 0;
			}

			t = (cornerDot - (cr.m_x * vb->m_unk0x00.m_x + cr.m_y * vb->m_unk0x00.m_y + cr.m_z * vb->m_unk0x00.m_z)) / t;
			// match-only DEAD-DEBUG-PAD (rep9; policy cfs1, user 2026-12-08; coordinator decision 2026-12-10): the
			// collision library's debug drawing (PS2 scDebug Output.cpp: scTriangle::Draw / scOBox::Draw and the
			// pDebug*Physics hooks that scCollisionManager::Intersect sets; the Draw members have no caller) is compiled out; nothing executes here in the
			// original (rep8: every instruction of this region is accounted for). The dead sites still count toward
			// this function's inline budget: with them the original's call list comes out exactly (FreeEdge called,
			// both zero-vector ctors of tmp inlined; rep8 grid). Content inferred, not recovered.
			if (0) {
				if (pDebugStaticPhysics != 0) {
					Draw(pDebugStaticPhysics);
				}
				if (pDebugMobilePhysics != 0) {
					p_box.Draw(pDebugMobilePhysics);
				}
			}

			sHullVertex tmp;
			tmp.FUN_0050c9b0(vb, va, t);
			rec->m_unk0x00 = tmp.m_unk0x00;
			return 1;
		}
		break;
	}
	}
	return 0;
}


// The triangle slot that has p_v as a corner.
// FUNCTION: LEGORACERS2 0x50ca30
inline int scColl::FUN_0050ca30(const sHullVertex* p_v)
{
	const scTriangle** t = m_tris;
	int n = m_numA;
	for (; n > 0; n--, t++) {
		const scTriangle* tri = *t;
		if (tri->m_verts[0] == p_v || tri->m_verts[1] == p_v || tri->m_verts[2] == p_v) {
			return m_numA - n;
		}
	}
	return -1;
}

// The triangle slot whose normal is almost p_normal.
// FUNCTION: LEGORACERS2 0x50ca70
inline int scColl::FindCoplanarPlane(const Vector& p_normal) const
{
	const scTriangle* const* tri = m_tris;
	int cnt = m_numA;
	for (; cnt > 0; cnt--, tri++) {
		if ((*tri)->m_normal.Dot(p_normal) > 0.99f) {
			return m_numA - cnt;
		}
	}
	return -1;
}

// Drops the vertex and edge features that touch the triangle's corners.
// FUNCTION: LEGORACERS2 0x50cad0
inline void scColl::DeletePlaneLinks(const scTriangle* p_tri)
{
	int corner;
	for (corner = 0; corner < 3; corner++) {
		int i = FUN_0050bc00(p_tri->m_verts[corner]);
		if (i >= 0) {
			FUN_inline_FreeVert(this, i);
		}
		i = FUN_0050bbd0(p_tri->m_verts[corner]);
		if (i >= 0) {
			FUN_0050bc30(i);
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
		float x = axis->m_axis.m_x;
		float lenSq = ((z * z) + x * x) + y * y;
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
// match-only DOT-CUT (dotrep1): stands in for the original's inline budget cut (the wrapper is defined under
// inline_depth(0) in collisionbody.h, so its one site is always the out-of-line 0x431ef0)

struct sHullSatAxis : public sSatAxis {
	// the dot 0x431ef0 where the original inlines it (p_p first, z + y first)
	static float FUN_inline_Dot(const Vector& p_p, const Vector& p_axis)
	{
		return ((p_p.m_z * p_axis.m_z) + (p_p.m_y * p_axis.m_y)) + (p_p.m_x * p_axis.m_x);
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
		float sign = FUN_inline_DotCut(*p_q, m_axis);
		float sum = sign + s;
		if ((*(unsigned int*) &sign) & 0x80000000) {
			m_max = s;
			m_min = sum;
		} else {
			m_min = s;
			m_max = sum;
		}
		return FUN_0050d740();
	}
	// axes 7-9: 0x50d770 with every helper called
	int FUN_inline_EdgeB(const Vector* p_a, const Vector* p_b, float p_radius, const Vector* p_p, const Vector* p_q)
	{
		((sVec3Cross*) &m_axis)->FUN_004d5be0(p_a, p_b);
		m_radius = p_radius;
		float s = FUN_inline_DotCut(*p_p, m_axis);
		float sign = FUN_inline_DotCut(*p_q, m_axis);
		float sum = sign + s;
		if ((*(unsigned int*) &sign) & 0x80000000) {
			m_max = s;
			m_min = sum;
		} else {
			m_min = s;
			m_max = sum;
		}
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
	float lo = m_axis.Dot(*p_p);
	float hi = m_axis.Dot(*p_q);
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
