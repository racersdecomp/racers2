#include "maths.h"
#include "collisionbody.h"
#include "collisiongrid.h"
#include "hullhits.h"
#include "hullmodel.h"
#include "sphere.h"

#include <new>

// LIBRARY: LEGORACERS2 0x51a060
// __chkstk

// Compilation unit 0x4f90c0 - 0x4fa5c0: the collision geometry of a model (cUnk0x4f9100): a list
// of spheres, a list of boxes, an optional convex hull (cUnk0x4fa9a0) and an optional "owner" hull
// instance (cUnk0x4faef0). It opens with the maths.h initialiser of this unit's g_twoPi (0x6f9964,
// 0x4f90c0 jmp -> 0x4f90d0). 0x4f97f0 / 0x4f9d50 collect the contacts of a sphere / a box with the
// geometry into the shared contact buffer; the lists they gather from the hull queries are kept in
// a big stack object, sHullHits below (names are guesses).

// Absolute value through the sign bit.
inline float FUN_inline_Abs(float p_value)
{
	*(int*) &p_value &= 0x7fffffff;
	return p_value;
}

void FUN_004f9170(float* p_min, float* p_v);
void FUN_004f91b0(float* p_max, float* p_v);
void __stdcall FUN_004f9cb0(sContact* p_contacts, int* p_count);

// FUNCTION: LEGORACERS2 0x4f90e0
int FUN_004f90e0(int p_n)
{
	int bit = -1;
	int i = 0;
	do {
		if (p_n == 1) {
			bit = i;
		}
		i++;
		p_n >>= 1;
	} while (i < 0x20);
	return bit;
}

// FUNCTION: LEGORACERS2 0x4f9100
cUnk0x4f9100::cUnk0x4f9100()
{
	FUN_004f9150();
}

// FUNCTION: LEGORACERS2 0x4f9110
cUnk0x4f9100::cUnk0x4f9100(int p_source)
{
	FUN_004f9150();
	FUN_004f9490(0, 0, 0, 1);
	cUnk0x4faef0* owner = m_unk0x04;
	owner->m_mesh.FUN_004fb040();
	owner->m_unk0x00 = 0;
	m_unk0x04->FUN_004faef0((sUnk0x4faef0Owner*) p_source);
}

// FUNCTION: LEGORACERS2 0x4f9150
void cUnk0x4f9100::FUN_004f9150()
{
	m_unk0x00 = 0;
	m_unk0x04 = 0;
	m_unk0x08 = 0;
	m_unk0x0c = 0;
	m_unk0x14 = 0;
	m_unk0x10 = 0;
}

// FUNCTION: LEGORACERS2 0x4f9170
void FUN_004f9170(float* p_min, float* p_v)
{
	if (p_v[0] < p_min[0]) {
		p_min[0] = p_v[0];
	}
	if (p_v[1] < p_min[1]) {
		p_min[1] = p_v[1];
	}
	if (p_v[2] < p_min[2]) {
		p_min[2] = p_v[2];
	}
}

// FUNCTION: LEGORACERS2 0x4f91b0
void FUN_004f91b0(float* p_max, float* p_v)
{
	if (p_v[0] > p_max[0]) {
		p_max[0] = p_v[0];
	}
	if (p_v[1] > p_max[1]) {
		p_max[1] = p_v[1];
	}
	if (p_v[2] > p_max[2]) {
		p_max[2] = p_v[2];
	}
}

// FUNCTION: LEGORACERS2 0x4f91f0
sVec3* cUnk0x4f9100::FUN_004f91f0(sVec3* p_out)
{
	sVec3 min;
	min.m_x = 1e8f;
	min.m_y = 1e8f;
	min.m_z = 1e8f;
	sVec3 corner;
	int i;

	for (i = 0; i < m_unk0x10; i++) {
		float* s = (float*) ((char*) m_unk0x08 + i * 0x14);
		sVec3 v;
		v.FUN_inline_Set(s[0] - s[3], s[1] - s[3], s[2] - s[3]);
		FUN_004f9170((float*) &min, (float*) &v);
	}
	for (i = 0; i < m_unk0x14; i++) {
		FUN_004f9170((float*) &min, (float*) m_unk0x0c[i].FUN_00506a30(&corner));
	}
	cUnk0x4fa9a0* hull = m_unk0x00;
	if (hull) {
		sVec3 v = hull->m_unk0x18;
		v -= hull->m_unk0x24;
		corner = v;
		FUN_004f9170((float*) &min, (float*) &corner);
	}
	if (m_unk0x04) {
		FUN_004f9170((float*) &min, (float*) m_unk0x04->FUN_004faf20((int) &corner));
	}
	*p_out = min;
	return p_out;
}

// FUNCTION: LEGORACERS2 0x4f9340
sVec3* cUnk0x4f9100::FUN_004f9340(sVec3* p_out)
{
	sVec3 max;
	max.m_x = -1e8f;
	max.m_y = -1e8f;
	max.m_z = -1e8f;
	sVec3 corner;
	int i;

	for (i = 0; i < m_unk0x10; i++) {
		sUnk0x14* sph = &m_unk0x08[i]; // match-only: numbering device for operand order
		float* s = (float*) sph;
		sVec3 v;
		v.FUN_inline_Set(s[0] + s[3], s[1] + s[3], s[2] + s[3]);
		FUN_004f91b0((float*) &max, (float*) &v);
	}
	for (i = 0; i < m_unk0x14; i++) {
		FUN_004f91b0((float*) &max, (float*) m_unk0x0c[i].FUN_00506b90(&corner));
	}
	cUnk0x4fa9a0* hull = m_unk0x00;
	if (hull) {
		sVec3 v = hull->m_unk0x18;
		v += hull->m_unk0x24;
		corner = v;
		FUN_004f91b0((float*) &max, (float*) &corner);
	}
	if (m_unk0x04) {
		FUN_004f91b0((float*) &max, (float*) m_unk0x04->FUN_004faf40((int) &corner));
	}
	*p_out = max;
	return p_out;
}

// Allocates the parts: p_a spheres, p_b boxes, p_c a hull, p_d an owner instance.
// File-local views for the `new` expressions of FUN_004f9490: the original's element and object
// constructors are inline (the sphere array keeps the dead count of its emptied constructor loop).
struct sHullSphereNew : public sUnk0x14 {
	sHullSphereNew() {}
};

struct sHullCellsNew : public cUnk0x4fa9a0 {
	sHullCellsNew()
	{
		m_mesh.FUN_004fb040();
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
		m_mesh.FUN_004fb040();
		for (int j = 0; j < 8; j++) {
			m_unk0x94[j] = 0;
		}
	}
};

struct sHullOwnerNew : public cUnk0x4faef0 {
	sHullOwnerNew()
	{
		m_mesh.FUN_004fb040();
		m_mesh.FUN_004fb040();
		m_unk0x00 = 0;
	}
};

// FUNCTION: LEGORACERS2 0x4f9490
void cUnk0x4f9100::FUN_004f9490(int p_a, int p_b, int p_c, int p_d)
{
	this->~cUnk0x4f9100();

	if (p_a > 0) {
		m_unk0x08 = new sHullSphereNew[p_a];
	}
	else {
		m_unk0x08 = 0;
	}

	if (p_b > 0) {
		m_unk0x0c = new cUnk0x505300[p_b];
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

	if (p_d) {
		m_unk0x04 = new sHullOwnerNew;
	}
	else {
		m_unk0x04 = 0;
	}
}

// FUNCTION: LEGORACERS2 0x4f9640
cUnk0x4f9100::~cUnk0x4f9100()
{
	cUnk0x4faef0* owner = m_unk0x04;
	if (owner) {
		owner->FUN_004fae20();
		operator delete(owner);
	}
	cUnk0x4fa9a0* hull = m_unk0x00;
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
	FUN_004f9150();
}

// FUNCTION: LEGORACERS2 0x4f96a0
int cUnk0x4f9100::FUN_004f96a0(cUnk0x4f9100* p_other)
{
	int result = 0;

	if (p_other->m_unk0x10) {
		sUnk0x14* s = p_other->m_unk0x08;
		sUnk0x14* end = s + p_other->m_unk0x10;
		if (s != end) {
			sSphere local;
			sSphere* dst = &local;
			do {
				// original hand-written asm: copies the 20-byte sphere
				__asm {
					mov ecx, 5
					mov edi, dst
					mov esi, s
					rep movsd
				}
				local.FUN_00509a40(&pCollisionManager->m_rel);
				if (FUN_004f97f0(&local)) {
					result = 1;
				}
				s++;
			} while (s != end);
		}
	}

	if (p_other->m_unk0x14) {
		cUnk0x505300 local;
		cUnk0x505300* b = p_other->m_unk0x0c;
		cUnk0x505300* end = b + p_other->m_unk0x14;
		if (b != end) {
			do {
				cUnk0x4f50e0* rel = &pCollisionManager->m_rel;
				local = *b;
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
				b++;
			} while (b != end);
		}
	}

	return result;
}

// The side bit of a contact's flags word (bit 0 of m_unk0x4a): the original assigns it as a 1-bit
// field (xor / and 1 / xor), not with a mask.
struct sContactSide {
	unsigned short m_side : 1;
};

// Copies one hit contact into the contact buffer and marks on which side of the contact's plane the
// tested point is. The buffer slot is re-indexed after the copy (the original reloads the count).
static inline float FUN_inline_ContactDot(const sVec3& p_a, const sVec3& p_b)
{
	return (p_a.m_z * p_b.m_z + p_a.m_y * p_b.m_y) + p_a.m_x * p_b.m_x;
}
static inline void FUN_inline_StoreContact(cContactBuffer* p_buf, const sContact* p_src, const float* p_pos)
{
	p_buf->m_contacts[p_buf->m_count] = *p_src;
	sContact* c = &p_buf->m_contacts[p_buf->m_count];
	((sContactSide*) &c->m_unk0x4a)->m_side =
		FUN_inline_ContactDot(*(const sVec3*) p_pos, c->m_unk0x0c) > FUN_inline_ContactDot(c->m_unk0x00, c->m_unk0x0c);
}

// The same for the edge contacts, where the original's inline budget has run out and the contact's own
// plane distance is the out-of-line dot product 0x431ef0 ((x + y) + z).
static inline void FUN_inline_StoreContactCall(cContactBuffer* p_buf, const sContact* p_src, const float* p_pos)
{
	p_buf->m_contacts[p_buf->m_count] = *p_src;
	sContact* c = &p_buf->m_contacts[p_buf->m_count];
	float d = FUN_inline_ContactDot(*(const sVec3*) p_pos, c->m_unk0x0c);
	((sContactSide*) &p_buf->m_contacts[p_buf->m_count].m_unk0x4a)->m_side = d > c->m_unk0x00.FUN_00431ef0(c->m_unk0x0c);
}

// FUNCTION: LEGORACERS2 0x4f97f0
int cUnk0x4f9100::FUN_004f97f0(sSphere* p_sphere)
{
	sHullHits hits;
	int result = 0;
	int i;

	if (m_unk0x10) {
		sSphere* s = (sSphere*) m_unk0x08;
		sSphere* end = s + m_unk0x10;
		for (; s != end; s++) {
			if (s->FUN_00509600(p_sphere)) {
				result = 1;
			}
		}
	}

	if (m_unk0x14) {
		cUnk0x505300* b = m_unk0x0c;
		cUnk0x505300* end = b + m_unk0x14;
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
		int found;
		if (m_unk0x00) {
			found = m_unk0x00->FUN_00509c40((float*) p_sphere, &hits);
		}
		else {
			found = m_unk0x04->FUN_004fae70((float*) p_sphere, (int) &hits);
		}
		if (found) {
			result = 1;
			cContactBuffer* buf = pCollisionManager;
			int* count = &pCollisionManager->m_count;
			int total = hits.m_numC + hits.m_numB + hits.m_numA;
			if (total == 0) {
				goto done;
			}
			int base = *count;
			if (total + base > 0x100) {
				goto done;
			}
			const float* pos = (const float*) p_sphere;

			int added;

			if (hits.m_numA) {
				for (i = 0, added = 0; added < hits.m_numA; i++) {
					if (i >= 0x10) {
						break;
					}
					if ((int) hits.m_tris[i] > 0x10) {
						FUN_inline_StoreContact(buf, &hits.m_recsA[i], pos);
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
						FUN_inline_StoreContact(buf, &hits.m_recsB[i], pos);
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
						if (hits.m_edges[i].FUN_005071c0(hits.m_box, &hits.m_recsC[i])) {
							FUN_inline_StoreContactCall(buf, &hits.m_recsC[i], pos);
							(*count)++;
						}
						added++;
					}
				}
			}

			int num = *count - base;
			FUN_004f9cb0(&buf->m_contacts[base], &num);
			*count = num + base;
		}
	}

// match-only: the early exits jump into the tail of this return with eax = 1 already set (S14).
done:
	return result;
}

// Removes the contacts that start on the "in front" side (bit 0 set) and have another contact
// behind them whose normal opposes theirs.
static inline float FUN_inline_NormalDot(const sVec3& p_a, const sVec3& p_b)
{
	return (p_a.m_z * p_b.m_z + p_b.m_x * p_a.m_x) + p_a.m_y * p_b.m_y;
}

// FUNCTION: LEGORACERS2 0x4f9cb0
void __stdcall FUN_004f9cb0(sContact* p_contacts, int* p_count)
{
	int i = 0;
	while (i < *p_count) {
		if (p_contacts[i].m_unk0x4a & 1) {
			const sVec3& a = p_contacts[i].m_unk0x0c;
			int n = *p_count;
			for (int j = 0; j < n; j++) {
				if (!(p_contacts[j].m_unk0x4a & 1)) {
					float dot = FUN_inline_NormalDot(a, p_contacts[j].m_unk0x0c);
					if (dot < 0.0f) {
						for (int k = i; k < *p_count - 1; k++) {
							p_contacts[k] = p_contacts[k + 1];
						}
						(*p_count)--;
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
int cUnk0x4f9100::FUN_004f9d50(cUnk0x505300* p_box)
{
	sHullHits hits;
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
		cUnk0x505300* b = m_unk0x0c;
		cUnk0x505300* end = b + m_unk0x14;
		for (; b != end; b++) {
			if (b->FUN_005066f0(p_box)) {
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
		int found;
		if (m_unk0x00) {
			found = m_unk0x00->FUN_00509a90(p_box, &hits);
		}
		else {
			found = m_unk0x04->FUN_004faea0((sUnk0x5069e0Obj*) p_box, (int) &hits);
		}
		if (found) {
			result = 1;
			cContactBuffer* buf = pCollisionManager;
			int* count = &pCollisionManager->m_count;
			int total = hits.m_numC + hits.m_numB + hits.m_numA;
			if (total == 0) {
				goto done;
			}
			int base = *count;
			if (total + base > 0x100) {
				goto done;
			}
			const float* pos = (const float*) p_box;

			int added;

			if (hits.m_numA) {
				for (i = 0, added = 0; added < hits.m_numA; i++) {
					if (i >= 0x10) {
						break;
					}
					if ((int) hits.m_tris[i] > 0x10) {
						FUN_inline_StoreContact(buf, &hits.m_recsA[i], pos);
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
						FUN_inline_StoreContact(buf, &hits.m_recsB[i], pos);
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
						if (hits.m_edges[i].FUN_005071c0(hits.m_box, &hits.m_recsC[i])) {
							FUN_inline_StoreContactCall(buf, &hits.m_recsC[i], pos);
							(*count)++;
						}
						added++;
					}
				}
			}

			int num = *count - base;
			FUN_004f9cb0(&buf->m_contacts[base], &num);
			*count = num + base;
		}
	}

// match-only: as in FUN_004f97f0 (S14).
done:
	return result;
}

// Ray test against the spheres and the hull.
// FUNCTION: LEGORACERS2 0x4fa210
int cUnk0x4f9100::FUN_004fa210(sVec3* p_start, sVec3* p_dir, sUnk0x4d81b0* p_out)
{
	int hit = 0;
	int i = 0;
	if (m_unk0x10 > 0) {
		do {
			if (((sSphere*) &m_unk0x08[i])->FUN_00509760(p_start, p_dir, (sContact*) p_out)) {
				hit = 1;
			}
			i++;
		} while (i < m_unk0x10);
	}

	if (m_unk0x00 || m_unk0x04) {
		int r;
		if (m_unk0x00) {
			r = m_unk0x00->FUN_0050ad20(p_start, p_dir, (sUnk0x50b380*) p_out);
		}
		else {
			r = m_unk0x04->FUN_004faf60((float*) p_start, (float*) p_dir, (sRayHit*) p_out);
		}
		if (r) {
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

// The sphere around a segment that starts at p_start and runs p_length along p_dir.
static inline void FUN_inline_SweepSphere(sSphere* p_sphere, const sVec3* p_start, const sVec3* p_dir, const cUnk0x505300* p_box)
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
int cUnk0x4f9100::FUN_004fa2b0(cUnk0x505300* p_box, sContact* p_out)
{
	int hit = 0;
	float* box = (float*) p_box;
	float len = p_box->m_half.m_x;
	sVec3* dir = &p_box->m_axis[0];
	sVec3 sweep = *dir;
	p_out->m_unk0x24 = 1.0f;
	sweep *= len;

	if (m_unk0x10) {
		sSphere* s = (sSphere*) m_unk0x08;
		sSphere* end = s + m_unk0x10;
		for (; s != end; s++) {
			if (s->FUN_00509760(&p_box->m_centre, &sweep, p_out)) {
				hit = 1;
			}
		}
	}

	// The boxes of the model are walked without doing anything.
	if (m_unk0x14) {
		cUnk0x505300* b = m_unk0x0c;
		cUnk0x505300* end = b + m_unk0x14;
		for (; b != end; b++) {
		}
	}

	if (m_unk0x00 == 0 && m_unk0x04 == 0) {
		return hit;
	}

	if (m_unk0x00 != 0) {
		float ax = FUN_inline_AbsCopy(dir->m_x);
		float bx = FUN_inline_AbsCopy(p_box->m_axis[1].m_x);
		float ex = (ax * p_box->m_half.m_x + FUN_inline_AbsCopy(p_box->m_axis[2].m_x) * p_box->m_half.m_z) + bx * p_box->m_half.m_y;
		float ay = FUN_inline_AbsCopy(dir->m_y);
		float by = FUN_inline_AbsCopy(p_box->m_axis[1].m_y);
		float ey = (ay * p_box->m_half.m_x + FUN_inline_AbsCopy(p_box->m_axis[2].m_y) * p_box->m_half.m_z) + by * p_box->m_half.m_y;
		float az = FUN_inline_AbsCopy(dir->m_z);
		float bz = FUN_inline_AbsCopy(p_box->m_axis[1].m_z);
		float ez = (az * p_box->m_half.m_x + FUN_inline_AbsCopy(p_box->m_axis[2].m_z) * p_box->m_half.m_z) + bz * p_box->m_half.m_y;
		sVec3 hi = p_box->m_centre;
		sVec3 lo = p_box->m_centre;
		lo.m_x -= ex;
		lo.m_y -= ey;
		lo.m_z -= ez;
		hi.m_x += ex;
		hi.m_y += ey;
		hi.m_z += ez;
		if (m_unk0x00->FUN_00509d00((float*) &lo, (float*) &hi) && m_unk0x00->m_mesh.FUN_004fb3e0(box, &sweep, p_out, &g_unk0x6fdfd8)) {
			hit = 1;
		}
	}

	if (m_unk0x04 != 0) {
		sSphere probe;
		FUN_inline_SweepSphere(&probe, &p_box->m_centre, dir, p_box);
		if (m_unk0x04->FUN_004fae40(&probe) && m_unk0x04->m_mesh.FUN_004fb460(box, &sweep, p_out)) {
			return 1;
		}
	}

	return hit;
}
