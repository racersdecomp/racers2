#include "maths.h"
#include "collisionbody.h"
#include "collisiongrid.h"
#include "hullhits.h"
#include "hullmodel.h"
#include "sphere.h"

#include <new>

// LIBRARY: LEGORACERS2 0x51a060
// __chkstk

// Compilation unit 0x4f90c0 - 0x4fa5c0: the collision geometry of a model (scShape): a list
// of spheres, a list of boxes, an optional convex hull (scAABBtree) and an optional "owner" hull
// instance (scTerrain). It opens with the maths.h initialiser of this unit's DOUBLE_PI (0x6f9964,
// 0x4f90c0 jmp -> 0x4f90d0). 0x4f97f0 / 0x4f9d50 collect the contacts of a sphere / a box with the
// geometry into the shared contact buffer; the lists they gather from the hull queries are kept in
// a big stack object, scColl below (names are guesses).

void FUN_004f9170(float* p_min, float* p_v);
void FUN_004f91b0(float* p_max, float* p_v);

// FUNCTION: LEGORACERS2 0x4f90e0
int FindPowerOfTwo(int p_mask)
{
	int bit = -1;
	int i = 0;
	do {
		if (p_mask == 1) {
			bit = i;
		}
		i++;
		p_mask >>= 1;
	} while (i < 0x20);
	return bit;
}

// FUNCTION: LEGORACERS2 0x4f9100
scShape::scShape()
{
	Reset();
}

// FUNCTION: LEGORACERS2 0x4f9110
scShape::scShape(cTerrain2* p_source)
{
	Reset();
	Allocate(0, 0, 0, 1);
	scTerrain* owner = m_unk0x04;
	owner->m_mesh.Reset();
	owner->m_unk0x00 = 0;
	m_unk0x04->Build((cTerrain2*) p_source);
}

// FUNCTION: LEGORACERS2 0x4f9150
void scShape::Reset()
{
	m_unk0x00 = 0;
	m_unk0x04 = 0;
	m_unk0x08 = 0;
	m_unk0x0c = 0;
	m_unk0x14 = 0;
	m_unk0x10 = 0;
}

// FUNCTION: LEGORACERS2 0x4f9170
void FUN_004f9170(float* p_min, float* p_point)
{
	if (p_point[0] < p_min[0]) {
		p_min[0] = p_point[0];
	}
	if (p_point[1] < p_min[1]) {
		p_min[1] = p_point[1];
	}
	if (p_point[2] < p_min[2]) {
		p_min[2] = p_point[2];
	}
}

// FUNCTION: LEGORACERS2 0x4f91b0
void FUN_004f91b0(float* p_max, float* p_point)
{
	if (p_point[0] > p_max[0]) {
		p_max[0] = p_point[0];
	}
	if (p_point[1] > p_max[1]) {
		p_max[1] = p_point[1];
	}
	if (p_point[2] > p_max[2]) {
		p_max[2] = p_point[2];
	}
}

// FUNCTION: LEGORACERS2 0x4f91f0
Vector scShape::GetPmin() const
{
	Vector min;
	min.m_x = 1e8f;
	min.m_y = 1e8f;
	min.m_z = 1e8f;
	int i;

	// UNSURE-SCOPE: the block ends corner's lifetime before the terrain query, so that call's
	// temporary reuses corner's stack slot as in the original.
	{
		Vector corner;
		for (i = 0; i < m_unk0x10; i++) {
			float* sphere = (float*) ((char*) m_unk0x08 + i * 0x14);
			Vector extent;
			extent.Set(sphere[0] - sphere[3], sphere[1] - sphere[3], sphere[2] - sphere[3]);
			FUN_004f9170((float*) &min, (float*) &extent);
		}
		for (i = 0; i < m_unk0x14; i++) {
			FUN_004f9170((float*) &min, (float*) m_unk0x0c[i].FUN_00506a30(&corner));
		}
		scAABBtree* hull = m_unk0x00;
		if (hull) {
			Vector extent = hull->m_unk0x18;
			extent -= hull->m_unk0x24;
			corner = extent;
			FUN_004f9170((float*) &min, (float*) &corner);
		}
	}
	if (m_unk0x04) {
		FUN_004f9170((float*) &min, (float*) &m_unk0x04->GetPmin());
	}
	return min;
}

// FUNCTION: LEGORACERS2 0x4f9340
Vector scShape::GetPmax() const
{
	Vector max;
	max.m_x = -1e8f;
	max.m_y = -1e8f;
	max.m_z = -1e8f;
	int i;

	// UNSURE-SCOPE: the block ends corner's lifetime before the terrain query, so that call's
	// temporary reuses corner's stack slot as in the original.
	{
		Vector corner;
		for (i = 0; i < m_unk0x10; i++) {
			float* sphere = (float*) &m_unk0x08[i];
			Vector extent;
			extent.Set(sphere[0] + sphere[3], sphere[1] + sphere[3], sphere[2] + sphere[3]);
			FUN_004f91b0((float*) &max, (float*) &extent);
		}
		for (i = 0; i < m_unk0x14; i++) {
			FUN_004f91b0((float*) &max, (float*) m_unk0x0c[i].FUN_00506b90(&corner));
		}
		scAABBtree* hull = m_unk0x00;
		if (hull) {
			Vector extent = hull->m_unk0x18;
			extent += hull->m_unk0x24;
			corner = extent;
			FUN_004f91b0((float*) &max, (float*) &corner);
		}
	}
	if (m_unk0x04) {
		FUN_004f91b0((float*) &max, (float*) &m_unk0x04->GetPmax());
	}
	return max;
}

// Allocates the parts: p_a spheres, p_b boxes, p_c a hull, p_d an owner instance.
// File-local view for the sphere array `new` of Allocate: the original's element constructor is an empty
// inline (PS2 scSphere::scSphere(); the array keeps the dead count of its emptied constructor loop).
struct sHullSphereNew : public sUnk0x14 {
	sHullSphereNew() {}
};

// FUNCTION: LEGORACERS2 0x4f9490
void scShape::Allocate(int p_a, int p_b, int p_c, int p_d)
{
	Delete();

	if (p_a > 0) {
		m_unk0x08 = new sHullSphereNew[p_a];
	}
	else {
		m_unk0x08 = 0;
	}

	if (p_b > 0) {
		m_unk0x0c = new scOBox[p_b];
	}
	else {
		m_unk0x0c = 0;
	}

	if (p_c) {
		m_unk0x00 = new scAABBtree;
	}
	else {
		m_unk0x00 = 0;
	}

	if (p_d) {
		m_unk0x04 = new scTerrain;
	}
	else {
		m_unk0x04 = 0;
	}
}

// FUNCTION: LEGORACERS2 0x4f9640
void scShape::Delete()
{
	scTerrain* owner = m_unk0x04;
	if (owner) {
		delete owner;
	}
	scAABBtree* hull = m_unk0x00;
	if (hull) {
		delete hull;
	}
	if (m_unk0x08) {
		operator delete(m_unk0x08);
	}
	if (m_unk0x0c) {
		operator delete(m_unk0x0c);
	}
	Reset();
}

// FUNCTION: LEGORACERS2 0x4f96a0
int scShape::Intersect(scShape* p_other)
{
	int result = 0;

	if (p_other->m_unk0x10) {
		sUnk0x14* sphere = p_other->m_unk0x08;
		sUnk0x14* end = sphere + p_other->m_unk0x10;
		if (sphere != end) {
			scSphere local;
			scSphere* dst = &local;
			do {
				// original hand-written asm: copies the 20-byte sphere
				__asm {
					mov ecx, 5
					mov edi, dst
					mov esi, sphere
					rep movsd
				}
				local.Transform(&pCollisionManager->m_rel);
				if (Intersect(local)) {
					result = 1;
				}
				sphere++;
			} while (sphere != end);
		}
	}

	if (p_other->m_unk0x14) {
		scOBox local;
		scOBox* box = p_other->m_unk0x0c;
		scOBox* end = box + p_other->m_unk0x14;
		if (box != end) {
			do {
				scPhysics* rel = &pCollisionManager->m_rel;
				local = *box;
				local.m_centre *= rel->m_rot;
				local.m_centre.m_x += rel->m_pos.m_x;
				local.m_centre.m_y += rel->m_pos.m_y;
				local.m_centre.m_z += rel->m_pos.m_z;
				local.m_axis[0] *= rel->m_rot;
				local.m_axis[1] *= rel->m_rot;
				local.m_axis[2] *= rel->m_rot;
				if (Intersect(local)) {
					result = 1;
				}
				box++;
			} while (box != end);
		}
	}

	return result;
}

// Transfers the contacts collected in p_hits into pCollisionManager, sets each contact's Side bit against
// p_pos, and runs scColl::RemoveSpuriousCollisions (PS2 multidef = inline). Shared identically by
// scShape::Intersect(scSphere&) and scShape::Intersect(scOBox&); its ~693 IL body drops both callers below
// VC6's 500-IL floor (budget 1000), leaving ~307 IL inside this helper so the first five Vector::Dot calls
// expand, the sixth (edge contact plane dot) calls 0x431ef0, and RemoveSpuriousCollisions is refused and
// emitted as the COMDAT copy at 0x4f9cb0 right between the two Intersect methods. UNSURE-NAME
static inline void ProcessContacts(scColl& p_hits, const Vector& p_pos)
{
	int* count = &pCollisionManager->m_count;
	scCollisionManager* buf = pCollisionManager;
	int i = p_hits.m_numC + p_hits.m_numB + p_hits.m_numA;
	if (i != 0) {
		int base = *count;
		if (i + base <= 0x100) {
			int added;

			if (p_hits.m_numA != 0) {
				for (i = 0, added = 0; added < p_hits.m_numA; i++) {
					if (i >= 0x10) {
						break;
					}
					if ((int) p_hits.m_tris[i] > 0x10) {
						buf->m_contacts[*count] = p_hits.m_recsA[i];
						buf->m_contacts[*count].Side =
							p_pos.Dot(buf->m_contacts[*count].m_unk0x0c) >
							buf->m_contacts[*count].m_unk0x00.Dot(buf->m_contacts[*count].m_unk0x0c);
						(*count)++;
						added++;
					}
				}
			}
			if (p_hits.m_numB != 0) {
				for (i = 0, added = 0; added < p_hits.m_numB; i++) {
					if (i >= 0x20) {
						break;
					}
					if ((int) p_hits.m_verts[i] > 0x20) {
						buf->m_contacts[*count] = p_hits.m_recsB[i];
						buf->m_contacts[*count].Side =
							p_pos.Dot(buf->m_contacts[*count].m_unk0x0c) >
							buf->m_contacts[*count].m_unk0x00.Dot(buf->m_contacts[*count].m_unk0x0c);
						(*count)++;
						added++;
					}
				}
			}
			if (p_hits.m_numC != 0) {
				for (i = 0, added = 0; added < p_hits.m_numC; i++) {
					if (i >= 0x20) {
						break;
					}
					if ((int) p_hits.m_edges[i].m_a > 0x20) {
						if (p_hits.m_edges[i].ComputeDepthAndNormal(p_hits.m_box, &p_hits.m_recsC[i])) {
							buf->m_contacts[*count] = p_hits.m_recsC[i];
							buf->m_contacts[*count].Side =
								p_pos.Dot(buf->m_contacts[*count].m_unk0x0c) >
								buf->m_contacts[*count].m_unk0x00.Dot(buf->m_contacts[*count].m_unk0x0c);
							(*count)++;
						}
						added++;
					}
				}
			}

			int num = *count - base;
			p_hits.RemoveSpuriousCollisions(&buf->m_contacts[base], num);
			*count = num + base;
		}
	}
}

// FUNCTION: LEGORACERS2 0x4f97f0
int scShape::Intersect(scSphere& p_sphere)
{
	// UNSURE-FORM: raw stack storage skips scColl's implicit element-ctor loops (80 x sContact::sContact()).
	// Confirmed on both compilers: PS2 MW emits an empty 0x4c-stride ctor loop for scCollisionManager::m_contacts
	// (0x228cb0) but zero ctor loops for scColl in Intersect(scSphere&) (0x262280) and Intersect(scOBox&) (0x262b80);
	// PC VC6 requires 0 IL ctor cost on hits so ProcessContacts (~693 IL) gets 1000 - 693 = 307 IL at the 1000 floor.
	// Original either used raw storage here or non-constructing storage for the three contact arrays in scColl.
	int hitsBuf[sizeof(scColl) / sizeof(int)];
	scColl& hits = *(scColl*) hitsBuf;
	int result = 0;

	if (m_unk0x10 != 0) {
		scSphere* s = (scSphere*) m_unk0x08;
		scSphere* end = s + m_unk0x10;
		for (; s != end; s++) {
			if (s->Intersect(p_sphere)) {
				result = 1;
			}
		}
	}

	if (m_unk0x14 != 0) {
		scOBox* b = m_unk0x0c;
		scOBox* end = b + m_unk0x14;
		for (; b != end; b++) {
			if (b->Intersect(p_sphere, 0)) {
				result = 1;
			}
		}
	}

	if (m_unk0x00 != 0 || m_unk0x04 != 0) {
		hits.m_box = 0;
		hits.m_numA = 0;
		hits.m_numB = 0;
		hits.m_numC = 0;
		hits.m_unk0x2c0[0] = -1;
		hits.m_unk0x2c0[1] = -1;
		hits.m_unk0x2c0[2] = -1;
		if (m_unk0x00 ? m_unk0x00->Intersect(p_sphere, hits) : m_unk0x04->Intersect(p_sphere, hits)) {
			result = 1;
			ProcessContacts(hits, p_sphere.m_centre);
		}
	}

	return result;
}

// PS2 multidef scColl::RemoveSpuriousCollisions(cCollisionInfo*, int&) (scShape.cpp 0x2629b0); refused by VC6
// inside ProcessContacts and emitted as this COMDAT copy directly between 0x4f97f0 and 0x4f9d50.
// FUNCTION: LEGORACERS2 0x4f9cb0
inline void scColl::RemoveSpuriousCollisions(sContact* p_contacts, int& p_count)
{
	int i = 0;
	while (i < p_count) {
		if (p_contacts[i].m_unk0x4a & 1) {
			const Vector& normal = p_contacts[i].m_unk0x0c; // UNSURE-REF: reference local reproduces original order; author intent unverified
			int n = p_count;
			for (int j = 0; j < n; j++) {
				if (!(p_contacts[j].m_unk0x4a & 1)) {
					float dot = normal.Dot(p_contacts[j].m_unk0x0c);
					if (dot < 0.0f) {
						for (int k = i; k < p_count - 1; k++) {
							p_contacts[k] = p_contacts[k + 1];
						}
						p_count--;
						goto next;
					}
				}
			}
		}
		i++;
	next:;
	}
}

// FUNCTION: LEGORACERS2 0x4f9d50
int scShape::Intersect(scOBox& p_box)
{
	// UNSURE-FORM: raw stack storage for scColl (same as Intersect(scSphere&) above).
	int hitsBuf[sizeof(scColl) / sizeof(int)];
	scColl& hits = *(scColl*) hitsBuf;
	int result = 0;

	if (m_unk0x10 != 0) {
		sUnk0x14* s = m_unk0x08;
		sUnk0x14* end = s + m_unk0x10;
		for (; s != end; s++) {
			if (p_box.Intersect(*(scSphere*) s, 1)) {
				result = 1;
			}
		}
	}

	if (m_unk0x14 != 0) {
		scOBox* b = m_unk0x0c;
		scOBox* end = b + m_unk0x14;
		for (; b != end; b++) {
			if (b->Intersect(p_box)) {
				result = 1;
			}
		}
	}

	if (m_unk0x00 != 0 || m_unk0x04 != 0) {
		hits.m_box = &p_box;
		hits.m_numA = 0;
		hits.m_numB = 0;
		hits.m_numC = 0;
		hits.m_unk0x2c0[0] = -1;
		hits.m_unk0x2c0[1] = -1;
		hits.m_unk0x2c0[2] = -1;
		if (m_unk0x00 ? m_unk0x00->Intersect(p_box, hits) : m_unk0x04->Intersect(p_box, hits)) {
			result = 1;
			ProcessContacts(hits, p_box.m_centre);
		}
	}

	return result;
}

// Ray test against the spheres and the hull.
// FUNCTION: LEGORACERS2 0x4fa210
int scShape::RayIntersect(const Vector& p_start, const Vector& p_dir, sUnk0x4d81b0& p_out)
{
	int hit = 0;
	int i = 0;
	if (m_unk0x10 > 0) {
		do {
			if (((scSphere*) &m_unk0x08[i])->RayIntersect(p_start, p_dir, *((sContact*) &p_out))) {
				hit = 1;
			}
			i++;
		} while (i < m_unk0x10);
	}

	if (m_unk0x00 != 0 || m_unk0x04 != 0) {
		int childHit;
		if (m_unk0x00) {
			childHit = m_unk0x00->RayIntersect(p_start, p_dir, *((sUnk0x50b380*) &p_out));
		}
		else {
			childHit = m_unk0x04->RayIntersect(p_start, p_dir, p_out);
		}
		if (childHit) {
			return 1;
		}
	}
	return hit;
}

// The sphere around a segment that starts at p_start and runs p_length along p_dir.
static inline void SweepSphere(scSphere* p_sphere, const Vector* p_start, const Vector* p_dir, const scOBox* p_box)
{
	p_sphere->m_centre = *p_start;
	p_sphere->m_radius = p_box->m_half.m_x * 0.5f;
	p_sphere->m_centre.m_x = p_sphere->m_radius * p_dir->m_x + p_sphere->m_centre.m_x;
	p_sphere->m_centre.m_y = p_sphere->m_radius * p_dir->m_y + p_sphere->m_centre.m_y;
	p_sphere->m_centre.m_z = p_sphere->m_radius * p_dir->m_z + p_sphere->m_centre.m_z;
	float len = p_box->m_half.m_x;
	p_sphere->m_radiusSq = len * len;
}

// Sweeps a box along its first axis against the spheres and the hull; p_out is a contact.
// FUNCTION: LEGORACERS2 0x4fa2b0
int scShape::ShapeBoxRayIntersect(scOBox& p_box, sContact& p_out)
{
	int hit = 0;
	float* box = (float*) &p_box;
	// The half-length is read through the float view of the box: a value of its own for c2 (SUMWALK, op53), which
	// is what puts the x term first in the three extent sums below.
	float len = box[12];
	Vector* dir = &p_box.m_axis[0];
	Vector sweep = *dir;
	p_out.m_unk0x24 = 1.0f;
	sweep *= len;

	if (m_unk0x10 != 0) {
		scSphere* s = (scSphere*) m_unk0x08;
		scSphere* end = s + m_unk0x10;
		for (; s != end; s++) {
			if (s->RayIntersect(p_box.m_centre, sweep, p_out)) {
				hit = 1;
			}
		}
	}

	// The boxes of the model are walked without doing anything.
	if (m_unk0x14 != 0) {
		scOBox* b = m_unk0x0c;
		scOBox* end = b + m_unk0x14;
		for (; b != end; b++) {
		}
	}

	if (m_unk0x00 == 0 && m_unk0x04 == 0) {
		return hit;
	}

	if (m_unk0x00 != 0) {
		float ex = AbsBits(dir->m_x) * p_box.m_half.m_x + AbsBits(p_box.m_axis[1].m_x) * p_box.m_half.m_y + AbsBits(p_box.m_axis[2].m_x) * p_box.m_half.m_z;
		float ey = AbsBits(dir->m_y) * p_box.m_half.m_x +AbsBits(p_box.m_axis[1].m_y) * p_box.m_half.m_y + AbsBits(p_box.m_axis[2].m_y) * p_box.m_half.m_z;
		float ez = AbsBits(dir->m_z) * p_box.m_half.m_x +AbsBits(p_box.m_axis[1].m_z) * p_box.m_half.m_y + AbsBits(p_box.m_axis[2].m_z) * p_box.m_half.m_z;
		Vector hi = p_box.m_centre;
		Vector lo = p_box.m_centre;
		lo.m_x -= ex;
		lo.m_y -= ey;
		lo.m_z -= ez;
		hi.m_x += ex;
		hi.m_y += ey;
		hi.m_z += ez;
		if (m_unk0x00->Intersect(lo, hi) && m_unk0x00->m_mesh.RayIntersect(*(const Vector*) box, sweep, *(sUnk0x4d81b0*) &p_out, scAABBtree::TriList)) {
			hit = 1;
		}
	}

	if (m_unk0x04 != 0) {
		scSphere probe;
		SweepSphere(&probe, &p_box.m_centre, dir, &p_box);
		if (m_unk0x04->Intersect(probe) && m_unk0x04->m_mesh.RayIntersect(*(const Vector*) box, sweep, *(sUnk0x4d81b0*) &p_out)) {
			return 1;
		}
	}

	return hit;
}
