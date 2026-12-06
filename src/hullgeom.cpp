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

// Absolute value through the sign bit.
inline float FUN_inline_Abs(float p_value)
{
	*(int*) &p_value &= 0x7fffffff;
	return p_value;
}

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
scShape::scShape(int p_source)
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
Vector* scShape::FUN_004f91f0(Vector* p_out)
{
	Vector min;
	min.m_x = 1e8f;
	min.m_y = 1e8f;
	min.m_z = 1e8f;
	Vector corner;
	int i;

	for (i = 0; i < m_unk0x10; i++) {
		float* sphere = (float*) ((char*) m_unk0x08 + i * 0x14);
		Vector extent;
		extent.FUN_inline_Set(sphere[0] - sphere[3], sphere[1] - sphere[3], sphere[2] - sphere[3]);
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
	if (m_unk0x04) {
		FUN_004f9170((float*) &min, (float*) m_unk0x04->FUN_004faf20((int) &corner));
	}
	*p_out = min;
	return p_out;
}

// FUNCTION: LEGORACERS2 0x4f9340
Vector* scShape::FUN_004f9340(Vector* p_out)
{
	Vector max;
	max.m_x = -1e8f;
	max.m_y = -1e8f;
	max.m_z = -1e8f;
	Vector corner;
	int i;

	for (i = 0; i < m_unk0x10; i++) {
		sUnk0x14* sph = &m_unk0x08[i]; // match-only: numbering device for operand order
		float* sphere = (float*) sph;
		Vector extent;
		extent.FUN_inline_Set(sphere[0] + sphere[3], sphere[1] + sphere[3], sphere[2] + sphere[3]);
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
	if (m_unk0x04) {
		FUN_004f91b0((float*) &max, (float*) m_unk0x04->FUN_004faf40((int) &corner));
	}
	*p_out = max;
	return p_out;
}

// Allocates the parts: p_a spheres, p_b boxes, p_c a hull, p_d an owner instance.
// File-local views for the `new` expressions of Allocate: the original's element and object
// constructors are inline (the sphere array keeps the dead count of its emptied constructor loop).
struct sHullSphereNew : public sUnk0x14 {
	sHullSphereNew() {}
};

struct sHullCellsNew : public scAABBtree {
	sHullCellsNew()
	{
		m_mesh.Reset();
		sVec3Zero zero;
		m_unk0x24 = zero;
		m_unk0x18 = zero;
		for (int i = 0; i < 4; i++) {
			int* p = (int*) m_unk0xb4[i];
			p[0] = 0;
			p[1] = 0;
		}
		m_unk0x00 = 0;
		m_unk0x04 = 0;
		m_mesh.Reset();
		m_unk0x94[0] = 0;
		m_unk0x94[1] = 0;
		m_unk0x94[2] = 0;
		m_unk0x94[3] = 0;
		m_unk0x94[4] = 0;
		m_unk0x94[5] = 0;
		m_unk0x94[6] = 0;
		m_unk0x94[7] = 0;
	}
};

struct sHullOwnerNew : public scTerrain {
	sHullOwnerNew()
	{
		m_mesh.Reset();
		m_mesh.Reset();
		m_unk0x00 = 0;
	}
};

// FUNCTION: LEGORACERS2 0x4f9490
void scShape::Allocate(int p_a, int p_b, int p_c, int p_d)
{
	this->~scShape();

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
		m_unk0x00 = new sHullCellsNew;
	}
	else {
		m_unk0x00 = 0;
	}

	m_unk0x04 = p_d ? new sHullOwnerNew : 0;
}

// FUNCTION: LEGORACERS2 0x4f9640
scShape::~scShape()
{
	scTerrain* owner = m_unk0x04;
	if (owner) {
		owner->FUN_004fae20();
		operator delete(owner);
	}
	scAABBtree* hull = m_unk0x00;
	if (hull) {
		hull->FUN_00508ec0();
		operator delete(hull);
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
int scShape::FUN_004f96a0(scShape* p_other)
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
				if (FUN_004f97f0(&local)) {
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
				cUnk0x4f50e0* rel = &pCollisionManager->m_rel;
				local = *box;
				local.m_centre.FUN_004a4e00(rel->m_rot);
				local.m_centre.m_x += rel->m_pos.m_x;
				local.m_centre.m_y += rel->m_pos.m_y;
				local.m_centre.m_z += rel->m_pos.m_z;
				local.m_axis[0].FUN_004a4e00(rel->m_rot);
				local.m_axis[1].FUN_004a4e00(rel->m_rot);
				local.m_axis[2].FUN_004a4e00(rel->m_rot);
				if (FUN_004f9d50(&local)) {
					result = 1;
				}
				box++;
			} while (box != end);
		}
	}

	return result;
}

// The side bit of a contact's flags word (bit 0 of m_unk0x4a): the original assigns it as a 1-bit
// field (xor / and 1 / xor), not with a mask.
struct sContactSide {
	unsigned short Side : 1;
};

// Copies one hit contact into the contact buffer and marks on which side of the contact's plane the
// tested point is. The buffer slot is re-indexed after the copy (the original reloads the count).
static inline float FUN_inline_ContactDot(const Vector& p_a, const Vector& p_b)
{
	return (p_a.m_z * p_b.m_z + p_a.m_y * p_b.m_y) + p_a.m_x * p_b.m_x;
}
static inline void FUN_inline_StoreContact(scCollisionManager* p_buf, int& p_count, const sContact* p_src, const float* p_pos)
{
	p_buf->m_contacts[p_count] = *p_src;
	sContact* c = &p_buf->m_contacts[p_count];
	((sContactSide*) &c->m_unk0x4a)->Side =
		FUN_inline_ContactDot(*(const Vector*) p_pos, c->m_unk0x0c) > FUN_inline_ContactDot(c->m_unk0x00, c->m_unk0x0c);
}

// The same for the edge contacts, where the original's inline budget has run out and the contact's own
// plane distance is the out-of-line dot product 0x431ef0 ((x + y) + z).
static inline void FUN_inline_StoreContactCall(scCollisionManager* p_buf, int& p_count, const sContact* p_src, const float* p_pos)
{
	p_buf->m_contacts[p_count] = *p_src;
	sContact* c = &p_buf->m_contacts[p_count];
	float d = FUN_inline_ContactDot(*(const Vector*) p_pos, c->m_unk0x0c);
	((sContactSide*) &p_buf->m_contacts[p_count].m_unk0x4a)->Side = d > c->m_unk0x00.FUN_00431ef0(c->m_unk0x0c);
}

// FUNCTION: LEGORACERS2 0x4f97f0
int scShape::FUN_004f97f0(scSphere* p_sphere)
{
	scColl hits;
	int result = 0;
	int i;

	if (m_unk0x10) {
		scSphere* s = (scSphere*) m_unk0x08;
		scSphere* end = s + m_unk0x10;
		for (; s != end; s++) {
			if (s->Intersect(p_sphere)) {
				result = 1;
			}
		}
	}

	if (m_unk0x14) {
		scOBox* b = m_unk0x0c;
		scOBox* end = b + m_unk0x14;
		for (; b != end; b++) {
			if (b->FUN_00505630((float*) p_sphere, 0)) {
				result = 1;
			}
		}
	}

	if (m_unk0x00 || m_unk0x04) {
		hits.m_box = 0;
		hits.m_numA = 0;
		hits.m_numB = 0;
		hits.m_numC = 0;
		hits.m_unk0x2c0[0] = -1;
		hits.m_unk0x2c0[1] = -1;
		hits.m_unk0x2c0[2] = -1;
		if (m_unk0x00 ? m_unk0x00->FUN_00509c40((float*) p_sphere, &hits) : m_unk0x04->FUN_004fae70((float*) p_sphere, (int) &hits)) {
			result = 1;
			int* count = &pCollisionManager->m_count;
			scCollisionManager* buf = pCollisionManager;
			int total = hits.m_numC + hits.m_numB + hits.m_numA;
			if (total == 0) {
				goto done;
			}
			int base = *count;
			if (total + base > 0x100) {
				goto done;
			}

			int added;

			if (hits.m_numA) {
				for (i = 0, added = 0; added < hits.m_numA; i++) {
					if (i >= 0x10) {
						break;
					}
					if ((int) hits.m_tris[i] > 0x10) {
						FUN_inline_StoreContact(buf, *count, &hits.m_recsA[i], (const float*) p_sphere);
						(*count)++;
						added++;
					}
				}
			}
			if (hits.m_numB) {
				for (i = 0, added = 0; added < hits.m_numB; i++) {
					if (i >= 0x20) {
						break;
					}
					if ((int) hits.m_verts[i] > 0x20) {
						FUN_inline_StoreContact(buf, *count, &hits.m_recsB[i], (const float*) p_sphere);
						(*count)++;
						added++;
					}
				}
			}
			if (hits.m_numC) {
				for (i = 0, added = 0; added < hits.m_numC; i++) {
					if (i >= 0x20) {
						break;
					}
					if ((int) hits.m_edges[i].m_a > 0x20) {
						if (hits.m_edges[i].ComputeDepthAndNormal(hits.m_box, &hits.m_recsC[i])) {
							FUN_inline_StoreContactCall(buf, *count, &hits.m_recsC[i], (const float*) p_sphere);
							(*count)++;
						}
						added++;
					}
				}
			}

			int num = *count - base;
			hits.RemoveSpuriousCollisions(&buf->m_contacts[base], num);
			*count = num + base;
		}
	}

// match-only: the early exits jump into the tail of this return with eax = 1 already set (S14).
done:
	return result;
}

// Removes the contacts that start on the "in front" side (bit 0 set) and have another contact
// behind them whose normal opposes theirs.
static inline float FUN_inline_NormalDot(const Vector& p_a, const Vector& p_b)
{
	return (p_a.m_z * p_b.m_z + p_b.m_x * p_a.m_x) + p_a.m_y * p_b.m_y;
}

// FUNCTION: LEGORACERS2 0x4f9cb0
void scColl::RemoveSpuriousCollisions(sContact* p_contacts, int& p_count)
{
	int i = 0;
	while (i < p_count) {
		if (p_contacts[i].m_unk0x4a & 1) {
			const Vector& normal = p_contacts[i].m_unk0x0c;
			int n = p_count;
			for (int j = 0; j < n; j++) {
				if (!(p_contacts[j].m_unk0x4a & 1)) {
					float dot = FUN_inline_NormalDot(normal, p_contacts[j].m_unk0x0c);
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
int scShape::FUN_004f9d50(scOBox* p_box)
{
	scColl hits;
	int result = 0;
	int i;

	if (m_unk0x10) {
		sUnk0x14* s = m_unk0x08;
		sUnk0x14* end = s + m_unk0x10;
		for (; s != end; s++) {
			if (p_box->FUN_00505630((float*) s, 1)) {
				result = 1;
			}
		}
	}

	if (m_unk0x14) {
		scOBox* b = m_unk0x0c;
		scOBox* end = b + m_unk0x14;
		for (; b != end; b++) {
			if (b->Intersect(p_box)) {
				result = 1;
			}
		}
	}

	if (m_unk0x00 || m_unk0x04) {
		hits.m_box = p_box;
		hits.m_numA = 0;
		hits.m_numB = 0;
		hits.m_numC = 0;
		hits.m_unk0x2c0[0] = -1;
		hits.m_unk0x2c0[1] = -1;
		hits.m_unk0x2c0[2] = -1;
		if (m_unk0x00 ? m_unk0x00->FUN_00509a90(p_box, &hits) : m_unk0x04->Intersect((sUnk0x5069e0Obj*) p_box, (int) &hits)) {
			result = 1;
			int* count = &pCollisionManager->m_count;
			scCollisionManager* buf = pCollisionManager;
			int total = hits.m_numC + hits.m_numB + hits.m_numA;
			if (total == 0) {
				goto done;
			}
			int base = *count;
			if (total + base > 0x100) {
				goto done;
			}

			int added;

			if (hits.m_numA) {
				for (i = 0, added = 0; added < hits.m_numA; i++) {
					if (i >= 0x10) {
						break;
					}
					if ((int) hits.m_tris[i] > 0x10) {
						FUN_inline_StoreContact(buf, *count, &hits.m_recsA[i], (const float*) p_box);
						(*count)++;
						added++;
					}
				}
			}
			if (hits.m_numB) {
				for (i = 0, added = 0; added < hits.m_numB; i++) {
					if (i >= 0x20) {
						break;
					}
					if ((int) hits.m_verts[i] > 0x20) {
						FUN_inline_StoreContact(buf, *count, &hits.m_recsB[i], (const float*) p_box);
						(*count)++;
						added++;
					}
				}
			}
			if (hits.m_numC) {
				for (i = 0, added = 0; added < hits.m_numC; i++) {
					if (i >= 0x20) {
						break;
					}
					if ((int) hits.m_edges[i].m_a > 0x20) {
						if (hits.m_edges[i].ComputeDepthAndNormal(hits.m_box, &hits.m_recsC[i])) {
							FUN_inline_StoreContactCall(buf, *count, &hits.m_recsC[i], (const float*) p_box);
							(*count)++;
						}
						added++;
					}
				}
			}

			int num = *count - base;
			hits.RemoveSpuriousCollisions(&buf->m_contacts[base], num);
			*count = num + base;
		}
	}

// match-only: as in FUN_004f97f0 (S14).
done:
	return result;
}

// Ray test against the spheres and the hull.
// FUNCTION: LEGORACERS2 0x4fa210
int scShape::RayIntersect(Vector* p_start, Vector* p_dir, sUnk0x4d81b0* p_out)
{
	int hit = 0;
	int i = 0;
	if (m_unk0x10 > 0) {
		do {
			if (((scSphere*) &m_unk0x08[i])->RayIntersect(p_start, p_dir, (sContact*) p_out)) {
				hit = 1;
			}
			i++;
		} while (i < m_unk0x10);
	}

	if (m_unk0x00 || m_unk0x04) {
		int childHit;
		if (m_unk0x00) {
			childHit = m_unk0x00->RayIntersect(p_start, p_dir, (sUnk0x50b380*) p_out);
		}
		else {
			childHit = m_unk0x04->RayIntersect((float*) p_start, (float*) p_dir, (sRayHit*) p_out);
		}
		if (childHit) {
			return 1;
		}
	}
	return hit;
}

// Absolute value through a copy of the bits.
static inline float FUN_inline_AbsCopy(float p_value)
{
	unsigned int bits = *(unsigned int*) &p_value & 0x7fffffff;
	return *(float*) &bits;
}

// Absolute value of p_value into *p_out through a copy of the bits.
// match-only PAREN-KEEP (pe2): the axis-1 terms of ShapeBoxRayIntersect use this form so their reads carry no fp-pseudo
// (a float local initialised from an inline return gets one); the axis-0 terms keep FUN_inline_AbsCopy, whose pseudo
// keeps the m_half.m_x product first in the sum (c2 otherwise orders it last). Likely habit: a second abs helper.
static inline void FUN_inline_AbsTo(float* p_out, float p_value)
{
	*(unsigned int*) p_out = *(unsigned int*) &p_value & 0x7fffffff;
}

// The sphere around a segment that starts at p_start and runs p_length along p_dir.
static inline void FUN_inline_SweepSphere(scSphere* p_sphere, const Vector* p_start, const Vector* p_dir, const scOBox* p_box)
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
int scShape::ShapeBoxRayIntersect(scOBox* p_box, sContact* p_out)
{
	int hit = 0;
	float* box = (float*) p_box;
	float len = p_box->m_half.m_x;
	Vector* dir = &p_box->m_axis[0];
	Vector sweep = *dir;
	p_out->m_unk0x24 = 1.0f;
	sweep *= len;

	if (m_unk0x10) {
		scSphere* s = (scSphere*) m_unk0x08;
		scSphere* end = s + m_unk0x10;
		for (; s != end; s++) {
			if (s->RayIntersect(&p_box->m_centre, &sweep, p_out)) {
				hit = 1;
			}
		}
	}

	// The boxes of the model are walked without doing anything.
	if (m_unk0x14) {
		scOBox* b = m_unk0x0c;
		scOBox* end = b + m_unk0x14;
		for (; b != end; b++) {
		}
	}

	if (m_unk0x00 == 0 && m_unk0x04 == 0) {
		return hit;
	}

	if (m_unk0x00 != 0) {
		float ax = FUN_inline_AbsCopy(dir->m_x);
		float bx;
		FUN_inline_AbsTo(&bx, p_box->m_axis[1].m_x);
		float ex = ax * p_box->m_half.m_x + FUN_inline_AbsCopy(p_box->m_axis[2].m_x) * p_box->m_half.m_z + bx * p_box->m_half.m_y;
		float cx = ex; // match-only COPY (ho34): ilsolve copy edit; later reads through a second symbol keep ex on the FPU stack
		float ay = FUN_inline_AbsCopy(dir->m_y);
		float by;
		FUN_inline_AbsTo(&by, p_box->m_axis[1].m_y);
		float ey = ay * p_box->m_half.m_x + FUN_inline_AbsCopy(p_box->m_axis[2].m_y) * p_box->m_half.m_z + by * p_box->m_half.m_y;
		float cy = ey; // match-only COPY (ho34)
		float az = FUN_inline_AbsCopy(dir->m_z);
		float bz;
		FUN_inline_AbsTo(&bz, p_box->m_axis[1].m_z);
		float ez = az * p_box->m_half.m_x + FUN_inline_AbsCopy(p_box->m_axis[2].m_z) * p_box->m_half.m_z + bz * p_box->m_half.m_y;
		float cz = ez; // match-only COPY (ho34)
		Vector hi = p_box->m_centre;
		Vector lo = p_box->m_centre;
		lo.m_x -= cx;
		lo.m_y -= cy;
		lo.m_z -= cz;
		hi.m_x += cx;
		hi.m_y += cy;
		hi.m_z += cz;
		if (m_unk0x00->FUN_00509d00((float*) &lo, (float*) &hi) && m_unk0x00->m_mesh.RayIntersect(box, &sweep, p_out, &g_unk0x6fdfd8)) {
			hit = 1;
		}
	}

	if (m_unk0x04 != 0) {
		scSphere probe;
		FUN_inline_SweepSphere(&probe, &p_box->m_centre, dir, p_box);
		if (m_unk0x04->FUN_004fae40(&probe) && m_unk0x04->m_mesh.FUN_004fb460(box, &sweep, p_out)) {
			return 1;
		}
	}

	return hit;
}
