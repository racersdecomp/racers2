#include "maths.h"
#include "hullhits.h"
#include "sphere.h"

#include <math.h>

// Compilation unit 0x50b480 - 0x50d840: the triangles of a collision hull (scTriangle, built in
// hullmesh.cpp) against a sphere, a ray or a box, and the bookkeeping of the contact features the
// search keeps (scColl). It opens with the maths.h initialiser (0x50b480 jmp -> 0x50b490, copy at
// 0x6ff01c ...). A found feature is a contact record whose bits 2.. of m_unk0x4a hold the triangle's
// index in the mesh (pTrianglesArray is the mesh's triangle array).

// A found feature is marked by its two bit fields (m_tri, m_index) written at each site (op69: no helper - as a
// 49-IL inline it is one charged site too many in 0x50b4a0's corner copies; it was already written out in
// 0x50ba00, 0x50c410's vertex case and the ray hit).

// The sphere touches a corner (p_rel = centre - corner): adds the corner contact. Shared by both corner cases;
// its body gets a nested inline share (ibud2): the second copy calls the dot and both `*=` (op69: the squared
// length is computed here, not by the caller - that is what makes the second corner's dot a call, 54.40 -> 93.51).
inline int AddCornerContact(const scTriangle* p_tri, const scSphere& p_sphere, Vector& p_rel, sHullVertex* p_vertex, scColl& p_coll)
{
	float r2 = p_rel.Dot(p_rel);
	if (r2 > p_sphere.m_radiusSq) {
		return 0;
	}
	float len = sqrtf(r2);
	if (len < 0.0001f) {
		return 0;
	}
	p_rel *= -1.0f / len;
	cCollisionInfo* rec = p_coll.AddPointCollision(p_vertex);
	if (rec == 0) {
		return 0;
	}
	rec->m_unk0x00 = p_vertex->m_unk0x00;
	rec->m_tri = 1;
	rec->m_index = p_tri - pTrianglesArray;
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
		c.Cross(edge, m_normal);
		float side = rel.Dot(c);
		if (side > 0.0f) {
			float lenSq = edge.GetLengthSquared();
			float inv = 1.0f / lenSq;
			if (inv * side * side > rem) {
				return 0;
			}
			float dot = rel.m_x * edge.m_x + edge.m_y * rel.m_y + edge.m_z * rel.m_z; // x operands as in the original
			if (dot < 0.0f) {
				return AddCornerContact(this, p_sphere, rel, m_verts[prev], p_coll);
			}
			float dotSq = dot * dot;
			float proj = dotSq * inv;
			if (proj > lenSq) {
				rel -= edge;
				return AddCornerContact(this, p_sphere, rel, m_verts[i], p_coll);
			}
			float r2 = rel.GetLengthSquared();
			if (r2 - proj > p_sphere.m_radiusSq) {
				return 0;
			}
			float t = dot * inv;
			edge *= t;
			return AddSphereEdgeContact(this, &p_sphere, m_verts[prev], m_verts[i], &edge, m_verts[prev], t, &p_coll);
		}
		rel -= edge;
		prev = i;
	}
	return AddSphereFaceContact(this, &m_normal, p_sphere.m_radius, &p_sphere.m_centre, p_dist, &p_coll);
}

inline void FreeVertex(scColl* p_h, int p_i)
{
	p_h->m_verts[p_i] = (sHullVertex*) p_h->m_freeHeads[1];
	p_h->m_freeHeads[1] = p_i;
	p_h->m_numB--;
}

// A new vertex feature (not already a feature, an edge end or a corner of a feature triangle).
// FUNCTION: LEGORACERS2 0x50b910
inline cCollisionInfo* scColl::AddPointCollision(const sHullVertex* p_v)
{
	if (FindPoint(p_v) >= 0) {
		return 0;
	}
	if (FindEdgeWithPoint(p_v) >= 0) {
		return 0;
	}
	if (FindPlaneWithPoint(p_v) >= 0) {
		return 0;
	}
	int n = m_numB;
	if (n >= 0x20) {
		return 0;
	}

	int slot = n;
	if (m_freeHeads[1] >= 0) {
		slot = m_freeHeads[1];
		m_freeHeads[1] = (int) m_verts[slot];
	}
	m_numB = n + 1;
	m_verts[slot] = p_v;
	return (cCollisionInfo*) &m_recsB[slot];
}

// The sphere is in front of the triangle's face: adds the face feature (scColl::AddPlaneCollision, which drops the
// corner and edge features it covers). p_dist is the sphere's distance from the plane.
// FUNCTION: LEGORACERS2 0x50ba00
int AddSphereFaceContact(const scTriangle* p_tri, const Vector* p_normal, float p_radius, const Vector* p_centre, float p_dist, scColl* p_hits)
{
	float depth = p_radius - p_dist;
	cCollisionInfo* rec = p_hits->AddPlaneCollision(p_tri);
	if (rec == 0) {
		return 0;
	}

	rec->m_unk0x0c = *p_normal;
	rec->m_unk0x0c *= -1.0f;
	rec->m_unk0x18 = rec->m_unk0x0c;
	rec->m_unk0x24 = depth;
	rec->m_unk0x00 = *p_centre;
	float push = -p_dist;
	rec->m_unk0x00.AddScaled(*p_normal, push);
	rec->m_tri = 1;
	rec->m_index = p_tri - pTrianglesArray;
	return 1;
}

// FUNCTION: LEGORACERS2 0x50bbd0
inline int scColl::FindEdgeWithPoint(const sHullVertex* p_v) const
{
	int n = m_numC;
	const scEdge* edge = m_edges;
	for (; n > 0; n--, edge++) {
		if (edge->m_a == p_v || edge->m_b == p_v) {
			return m_numC - n;
		}
	}
	return -1;
}

// FUNCTION: LEGORACERS2 0x50bc00
inline int scColl::FindPoint(const sHullVertex* p_v) const
{
	const sHullVertex* const* v = m_verts;
	int n = m_numB;
	for (; n > 0; n--, v++) {
		if (*v == p_v) {
			return m_numB - n;
		}
	}
	return -1;
}

// FUNCTION: LEGORACERS2 0x50bc30
inline void scColl::FreeEdge(int p_i)
{
	m_edges[p_i].m_a = (sHullVertex*) m_freeHeads[0];
	m_edges[p_i].m_b = (sHullVertex*) m_freeHeads[0];
	m_freeHeads[0] = p_i;
	m_numC--;
}

// Drops the edge feature whose contact record is p_rec. UNSURE-NAME (plan_1215 decision 4) HELPER-FIT: PS2 frees the
// slot inline (MW inlines every layer, no symbol). c2replay --inltrace (op99): at the top level of 0x50c410 FreeEdge
// (79 IL) meets B 323 / n 5 and is expanded; the original calls it, so it sits in a nested body whose budget is < 79.
// Only site that frees an edge by its record (one-definition check: 1 site).
inline void scColl::FreeEdgeCollision(cCollisionInfo* p_rec)
{
	FreeEdge(p_rec - (cCollisionInfo*) m_recsC);
}

// PS2 scColl::AddEdgeCollision(const scVertex*, const scVertex*, const scTriangle*) (multidef in scTriangle.cpp =
// inline): a new edge feature a - b, 0 when the edge is known, an edge of a feature face or the list is full. The
// sphere test passes no triangle (PS2 0x22ad74: a3 = 0); the box test passes the triangle, which links a known edge.
inline cCollisionInfo* scColl::AddEdgeCollision(sHullVertex* p_a, sHullVertex* p_b, const scTriangle* p_tri)
{
	int known = FindEdge(p_a, p_b);
	if (p_tri == 0) {
		if (known >= 0) {
			return 0;
		}
		if (FindPlaneWithEdge(p_a, p_b) >= 0) {
			return 0;
		}
		int n = m_numC;
		if (n >= 0x20) {
			return 0;
		}
		int idx = n;
		if (m_freeHeads[0] >= 0) {
			idx = m_freeHeads[0];
			m_freeHeads[0] = (int) m_edges[idx].m_a;
		}
		m_numC = n + 1;
		m_edges[idx].m_a = p_a;
		m_edges[idx].m_b = p_b;
		DeleteEdgeLinks(p_a, p_b);
		return (cCollisionInfo*) &m_recsC[idx];
	}
	if (FindPlaneWithEdge(p_a, p_b) >= 0) {
		return 0;
	}
	if (known >= 0) {
		m_edges[known].m_d = p_tri;
		return 0;
	}
	int n = m_numC;
	if (n >= 0x20) {
		return 0;
	}
	int idx = n;
	if (m_freeHeads[0] >= 0) {
		idx = m_freeHeads[0];
		m_freeHeads[0] = (int) m_edges[idx].m_a;
	}
	m_numC = n + 1;
	m_edges[idx].m_a = p_a;
	m_edges[idx].m_b = p_b;
	m_edges[idx].m_c = p_tri;
	m_edges[idx].m_d = 0;
	DeleteEdgeLinks(p_a, p_b);
	return (cCollisionInfo*) &m_recsC[idx];
}

// this = a * (1 - t) + b * t
// FUNCTION: LEGORACERS2 0x50c9b0
inline int sHullVertex::Interpolate(sHullVertex* p_v0, sHullVertex* p_v1, float p_t)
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
int AddSphereEdgeContact(const scTriangle* p_tri, const scSphere* p_sphere, sHullVertex* p_v0, sHullVertex* p_v1, const Vector* p_unused2, sHullVertex* p_unused3, float p_t, scColl* p_hits)
{
	cCollisionInfo* rec = p_hits->AddEdgeCollision(p_v0, p_v1, 0);
	if (rec == 0) {
		return 0;
	}

	rec->m_tri = 1;
	rec->m_index = p_tri - pTrianglesArray;

	sHullVertex hit;
	hit.Interpolate(p_v0, p_v1, p_t);
	rec->m_unk0x00 = hit.m_unk0x00;
	rec->m_unk0x0c = hit.m_unk0x0c;

	// The original calls this Dot (0x431ef0): it is the inner Dot of GetLengthSquared() refused at its nested share.
	// op75: with the real AddEdgeCollision above (its tri branch is charged, ~200 IL) GetLengthSquared() plus ONE
	// later inline site gives 100; that site is the dead debug Draw below (PS2 has no live Draw call here).
	float lenSq = rec->m_unk0x0c.GetLengthSquared();
	if (lenSq < 0.00001f) {
		return 0;
	}

	float len = -sqrtf(lenSq);
	rec->m_unk0x0c *= 1.0f / len;
	rec->m_unk0x18 = rec->m_unk0x0c;
	rec->m_unk0x24 = p_sphere->FindCollisionDepth(rec->m_unk0x00, rec->m_unk0x0c);
	// match-only DEAD-DEBUG-PAD (op75; policy cfs1, user 2026-12-14): the compiled-out debug drawing of the hit
	// triangle (PS2 scDebug Output.cpp scTriangle::Draw). Nothing executes; the empty inline is ONE later inline
	// site after the GetLengthSquared above: its inner Dot is then refused and called, as in the original
	// (84.88 -> 100; with the Dot written out directly the same site changes nothing).
	if (0) {
		if (pDebugStaticPhysics != 0) {
			p_tri->Draw(pDebugStaticPhysics);
		}
	}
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
void scColl::DeleteEdgeLinks(sHullVertex* p_v0, sHullVertex* p_v1)
{
	int i = FindPoint(p_v0);
	if (i >= 0) {
		m_verts[i] = (sHullVertex*) m_freeHeads[1];
		m_freeHeads[1] = i;
		m_numB--;
	}
	i = FindPoint(p_v1);
	if (i >= 0) {
		m_verts[i] = (sHullVertex*) m_freeHeads[1];
		m_freeHeads[1] = i;
		m_numB--;
	}
}

// A ray against the triangle: hits when the ray starts in front of the plane, points into it, the
// hit is nearer than the t in p_c's depth field and lies inside the three edges. Fills the record p_c.
// FUNCTION: LEGORACERS2 0x50bfd0
int scTriangle::RayIntersect(const Vector& p_origin, const Vector& p_dir, cCollisionInfo& p_out) const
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
			cross.Cross(toHit, edge);
			if (m_normal.Dot(cross) >= -0.0000001f) {
				edge = m_verts[2]->m_unk0x00;
				toHit = m_verts[1]->m_unk0x00;
				edge -= toHit;
				toHit -= hitPos;
				cross.Cross(toHit, edge);
				if (m_normal.Dot(cross) >= -0.0000001f) {
					edge = m_verts[0]->m_unk0x00;
					toHit = m_verts[2]->m_unk0x00;
					edge -= toHit;
					toHit -= hitPos;
					cross.Cross(toHit, edge);
					if (m_normal.Dot(cross) >= -0.0000001f) {
						p_out.m_unk0x24 = t;
						p_out.m_unk0x0c = m_normal;
						p_out.m_unk0x00 = hitPos;
						// the ray hit sets the flags word directly (its update is not held behind the stores above)
						p_out.m_unk0x4a |= 2;
						p_out.m_unk0x4a = (unsigned short) ((this - pTrianglesArray) * 4) | (p_out.m_unk0x4a & 3);
						p_out.m_unk0x18 = m_normal;
						// match-only DEAD-DEBUG-PAD (op69; policy cfs1, user 2026-12-08): the
						// compiled-out debug drawing of the hit triangle (PS2 scDebug Output.cpp scTriangle::Draw, live
						// pDebug* hooks). Nothing executes; it is ~30-45 IL of F.size: with it the 1000 IL floor budget
						// rises so all three cross products inline and the last dot is called, as in the original
						// (dead-store window k = 4..6 stores, 73.00 -> 100; one guarded Draw = 100, two = 68.11).
						if (0) {
							if (pDebugStaticPhysics != 0) {
								Draw(pDebugStaticPhysics);
							}
						}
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
sHullVertex* scTriangle::FindMin(const Vector& p_dir) const
{
	sHullVertex* v0 = m_verts[0];
	float d0 = v0->m_unk0x00.m_x * p_dir.m_x + v0->m_unk0x00.m_y * p_dir.m_y + v0->m_unk0x00.m_z * p_dir.m_z;
	sHullVertex* best = v0;
	sHullVertex* v1 = m_verts[1];
	float d1 = v1->m_unk0x00.m_x * p_dir.m_x + v1->m_unk0x00.m_y * p_dir.m_y + v1->m_unk0x00.m_z * p_dir.m_z;
	if (d1 < d0) {
		best = v1;
		d0 = d1;
	}
	sHullVertex* v2 = m_verts[2];
	if (v2->m_unk0x00.m_x * p_dir.m_x + v2->m_unk0x00.m_y * p_dir.m_y + v2->m_unk0x00.m_z * p_dir.m_z < d0) {
		return v2;
	}
	return best;
}

// PS2 scColl::AddPlaneCollision(const scTriangle*) (multidef in scTriangle.cpp = inline): a new face feature for p_tri,
// 0 when the face list is full or a feature face is coplanar. The corner features it covers are dropped first.
inline cCollisionInfo* scColl::AddPlaneCollision(const scTriangle* p_tri)
{
	if (m_numA >= 0x10) {
		return 0;
	}
	DeletePlaneLinks(p_tri);
	if (FindCoplanarPlane(p_tri->m_normal) >= 0) {
		return 0;
	}
	int slot = m_numA;
	if (m_freeHeads[2] >= 0) {
		slot = m_freeHeads[2];
		m_freeHeads[2] = (int) m_tris[slot];
	}
	m_numA++;
	m_tris[slot] = p_tri;
	return (cCollisionInfo*) &m_recsA[slot];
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
		cCollisionInfo* rec = p_coll.AddPlaneCollision(this);
		if (rec != 0) {
			p_box.FindMax(axis, &rec->m_unk0x00);
			rec->m_unk0x24 = depth;
			rec->m_unk0x0c = axis;
			rec->m_unk0x18 = axis;
			float d = -depth;
			rec->m_unk0x00.AddScaled(axis, d);
			rec->m_tri = 1;
			rec->m_index = this - pTrianglesArray;
			return 1;
		}
		break;
	}
	case 1:
	case 2:
	case 3: {
		sHullVertex* v = FindMin(axis);
		cCollisionInfo* rec = p_coll.AddPointCollision(v);
		if (rec != 0) {
			rec->m_unk0x00 = v->m_unk0x00;
			rec->m_unk0x0c = axis;
			// Flags between the two normal copies (xr68: this order keeps the m_unk0x0c/m_unk0x18 copies in source order).
			rec->m_tri = 1;
			rec->m_index = this - pTrianglesArray;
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
		cCollisionInfo* rec = p_coll.AddEdgeCollision(vb, va, this);
		if (rec != 0) {
			Vector corner;
			p_box.FindMax(axis, &corner);
			Vector cr;
			cr.Cross(axis, p_box.m_axis[axisIdx]);
			// The sums keep the (x + y) + z association (FUN_inline_Dot); reassociated as z, y, x the race diverged by
			// one ulp at frame 1404 (rtgate / bisect on 0x50c410, notes/workers/b104.md session 2).
			float cornerDot = cr.Dot(corner);
			Vector d = va->m_unk0x00;
			d -= vb->m_unk0x00;
			// One variable for the denominator and then the fraction (rep8): the original keeps both in the same
			// memory home (the dead p_coll slot) and pushes t from it with integer moves. The parallel case drops the
			// contact and leaves through one test of rec (op104): before jump threading the push is reached by both
			// defs of t, so t stays one web with the memory-homed denominator instead of the division being
			// forward-substituted into the argument (rule FWD-MERGE-WEB).
			float t = d.Dot(cr);
			if (AbsBits(t) < 0.0000001f) {
				// The original calls FreeEdge (0x50bc30) here while inlining the later vertex constructors: refused only in
				// a nested body (op99 --inltrace: at top level B 323 n 5 share 48 -> 79 IL inlined).
				p_coll.FreeEdgeCollision(rec);
				rec = 0;
			} else {
				t = (cornerDot - (cr.m_x * vb->m_unk0x00.m_x + cr.m_y * vb->m_unk0x00.m_y + cr.m_z * vb->m_unk0x00.m_z)) / t;
			}
			if (rec == 0) {
				return 0;
			}
			sHullVertex tmp;
			tmp.Interpolate(vb, va, t);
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
inline int scColl::FindPlaneWithPoint(const sHullVertex* p_v) const
{
	const scTriangle* const* t = m_tris;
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
		int i = FindPoint(p_tri->m_verts[corner]);
		if (i >= 0) {
			FreeVertex(this, i);
		}
		i = FindEdgeWithPoint(p_tri->m_verts[corner]);
		if (i >= 0) {
			FreeEdge(i);
		}
	}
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
		if (axis->m_axis.Dot(m_normal) > 0.0f) {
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

// Sibling of maths.h AbsBits: taking the float by value lets the caller keep hi on the x87 stack
// across the sign check instead of spilling and reloading it on every inlined edge axis. UNSURE-NAME
static inline unsigned int SignBit(float p_val)
{
	return (*(unsigned int*) &p_val) & 0x80000000;
}

// One of the box's axes; p_d1 / p_d2 come in as the projections of the triangle's edges and are turned into the
// projections of its other two vertices in place. UNSURE-NAME
inline int sSatAxis::BoxAxis(const Vector* p_axis, float p_radius, const Vector* p_p, float p_d1, float p_d2)
{
	m_axis = *p_axis;
	m_radius = p_radius;
	float s = p_p->Dot(m_axis);
	p_d1 += s;
	p_d2 += s;
	m_min = s > p_d1 ? p_d1 : s;
	m_min = m_min > p_d2 ? p_d2 : m_min;
	m_max = s <= p_d1 ? p_d1 : s;
	m_max = m_max <= p_d2 ? p_d2 : m_max;
	return Separated();
}

// Axis 0 (triangle face normal) of the box-triangle SAT; PS2 keeps it as an inline returning 0/1
// matching BoxAxis and EdgeAxis. UNSURE-NAME
static inline int PlaneAxis(sSatAxis* p_out, const Vector& p_normal, float p_d, const scOBox& p_box)
{
	const Vector* A0 = &p_box.m_axis[0];
	const Vector* A1 = &p_box.m_axis[1];
	const Vector* A2 = &p_box.m_axis[2];
	float d = p_d;
	float nx = p_normal.m_x;
	float ny = p_normal.m_y;
	float nz = p_normal.m_z;
	float c0 = AbsBits(ny * A0->m_y + (nz * A0->m_z + nx * A0->m_x));
	float c1 = AbsBits(nz * A1->m_z + (ny * A1->m_y + nx * A1->m_x));
	float c2 = AbsBits(nz * A2->m_z + (ny * A2->m_y + nx * A2->m_x));
	p_out->m_radius = ((p_box.m_half.m_x * c0) + (p_box.m_half.m_z * c2)) + (p_box.m_half.m_y * c1);
	p_out->m_min = d - (nz * p_box.m_centre.m_z + (nx * p_box.m_centre.m_x + ny * p_box.m_centre.m_y));
	if (AbsBits(p_out->m_min) > p_out->m_radius) {
		return 1;
	}
	p_out->m_axis.m_x = nx;
	p_out->m_axis.m_y = ny;
	p_out->m_axis.m_z = nz;
	p_out->m_max = p_out->m_min;
	return 0;
}

// A box against the triangle: the separating axis test over the triangle normal, the box's three
// axes and the nine edge cross products. Fills the 13 axis records and returns 1 when no axis
// separates them. The box is read as floats: centre (0), axes (3, 6, 9), half extents (12).
// neo5: Axis 0 goes through PlaneAxis (PS2-proven 0/1 inline) with component-wise writes of nx/ny/nz
// so m_normal lands in three integer-copied scalar homes; edges stay scalar across Axes 1-3 (no
// Vector::operator- temporaries -> 0x60 frame) then pack via Vector(x,y,z) into f01/f02 for Axes 4-12;
// the six edge projections clear bit 31 in place (matching PS2). All three e12 dots call e12.Dot(*A*)
// uniformly and the inliner reproduces the exact 27-call list.
// FUNCTION: LEGORACERS2 0x50cdb0
int scTriangle::FastOverlap(const scOBox& p_box, sSatAxis* p_out) const
{
	const Vector* A0 = &p_box.m_axis[0];
	const Vector* A1 = &p_box.m_axis[1];
	const Vector* A2 = &p_box.m_axis[2];

	if (PlaneAxis(p_out, m_normal, m_d, p_box)) {
		return 0;
	}
	p_out++;

	float bx = m_verts[0]->m_unk0x00.m_x;
	float by = m_verts[0]->m_unk0x00.m_y;
	float bz = m_verts[0]->m_unk0x00.m_z;
	const Vector* p1 = &m_verts[1]->m_unk0x00;
	const Vector* p2 = &m_verts[2]->m_unk0x00;
	float e01x = p1->m_x - bx;
	float e01y = p1->m_y - by;
	float e01z = p1->m_z - bz;
	float e02x = p2->m_x - bx;
	float e02y = p2->m_y - by;
	float e02z = p2->m_z - bz;
	Vector rel(bx - p_box.m_centre.m_x, by - p_box.m_centre.m_y, bz - p_box.m_centre.m_z);

	// UNSURE-REF: reference local reproduces original order; author intent unverified. A fresh reference at the
	// first projections creates the axis address temps here (SUMWALK-ALIAS, op53): x term first as in the original,
	// site exact (op147: 95.87 -> 96.36).
	const Vector& a0 = *A0;
	float e01a0 = (e01y * a0.m_y + e01x * a0.m_x) + e01z * a0.m_z;
	float e02a0 = (e02y * a0.m_y + e02x * a0.m_x) + e02z * a0.m_z;
	if (p_out->BoxAxis(A0, p_box.m_half.m_x, &rel, e01a0, e02a0)) {
		return 0;
	}
	p_out++;
	float e01a1 = (e01y * A1->m_y + e01z * A1->m_z) + e01x * A1->m_x;
	float e02a1 = (e02y * A1->m_y + e02z * A1->m_z) + e02x * A1->m_x;
	if (p_out->BoxAxis(A1, p_box.m_half.m_y, &rel, e01a1, e02a1)) {
		return 0;
	}
	p_out++;
	float e01a2 = (e01x * A2->m_x + e01y * A2->m_y) + e01z * A2->m_z;
	float e02a2 = (e02x * A2->m_x + e02y * A2->m_y) + e02z * A2->m_z;
	if (p_out->BoxAxis(A2, p_box.m_half.m_z, &rel, e01a2, e02a2)) {
		return 0;
	}
	p_out++;

	*(unsigned int*) &e01a1 &= 0x7fffffff;
	*(unsigned int*) &e01a2 &= 0x7fffffff;
	Vector f01(e01x, e01y, e01z);
	Vector f02(e02x, e02y, e02z);
	if (p_out->EdgeAxis(A0, &f01, (e01a1 * p_box.m_half.m_z) + e01a2 * p_box.m_half.m_y, &rel, &f02)) {
		return 0;
	}
	p_out++;
	*(unsigned int*) &e02a1 &= 0x7fffffff;
	*(unsigned int*) &e02a2 &= 0x7fffffff;
	if (p_out->EdgeAxis(A0, &f02, (e02a1 * p_box.m_half.m_z) + e02a2 * p_box.m_half.m_y, &rel, &f01)) {
		return 0;
	}
	p_out++;
	Vector e12 = f02;
	e12 -= f01;
	float e12a2 = AbsBits(e12.Dot(*A2));
	float e12a1 = AbsBits(e12.Dot(*A1));
	if (p_out->EdgeAxis(A0, &e12, (e12a1 * p_box.m_half.m_z) + e12a2 * p_box.m_half.m_y, &rel, &f01)) {
		return 0;
	}
	p_out++;
	*(unsigned int*) &e01a0 &= 0x7fffffff;
	*(unsigned int*) &e02a0 &= 0x7fffffff;
	if (p_out->EdgeAxis(A1, &f01, (e01a0 * p_box.m_half.m_z) + e01a2 * p_box.m_half.m_x, &rel, &f02)) {
		return 0;
	}
	p_out++;
	if (p_out->EdgeAxis(A1, &f02, (e02a0 * p_box.m_half.m_z) + e02a2 * p_box.m_half.m_x, &rel, &f01)) {
		return 0;
	}
	p_out++;
	float e12a0 = AbsBits(e12.Dot(*A0));
	if (p_out->EdgeAxis(A1, &e12, (e12a0 * p_box.m_half.m_z) + e12a2 * p_box.m_half.m_x, &rel, &f01)) {
		return 0;
	}
	p_out++;
	if (p_out->EdgeAxis(A2, &f01, (e01a0 * p_box.m_half.m_y) + e01a1 * p_box.m_half.m_x, &rel, &f02)) {
		return 0;
	}
	p_out++;
	if (p_out->EdgeAxis(A2, &f02, (e02a0 * p_box.m_half.m_y) + e02a1 * p_box.m_half.m_x, &rel, &f01)) {
		return 0;
	}
	return !p_out[1].EdgeAxis(A2, &e12, (e12a0 * p_box.m_half.m_y) + e12a1 * p_box.m_half.m_x, &rel, &f01);
}

// FUNCTION: LEGORACERS2 0x50d740
inline int sSatAxis::Separated()
{
	if (m_radius < m_min || -m_radius > m_max) {
		return 1;
	}
	return 0;
}

// this = the axis a x b; its extents are the projections of p_p and p_q (ordered).
// FUNCTION: LEGORACERS2 0x50d770
inline int sSatAxis::EdgeAxis(const Vector* p_u, const Vector* p_v, float p_radius, const Vector* p_p, const Vector* p_q)
{
	m_axis.Cross(*p_u, *p_v);
	m_radius = p_radius;
	float lo = p_p->Dot(m_axis);
	float hi = p_q->Dot(m_axis);
	unsigned int neg = SignBit(hi);
	float sum = hi;
	sum += lo;
	if (neg) {
		m_min = sum;
		m_max = lo;
	} else {
		m_max = sum;
		m_min = lo;
	}
	return Separated();
}
