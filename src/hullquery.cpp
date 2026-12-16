// One compilation unit (0x50ad00 - 0x50b480): hull queries against a triangle cell. It opens with
// the maths.h initialiser (0x50ad00 jmp -> 0x50ad10, copy at 0x6fdfd8+, pi at its own constant).
// 0x50ad60 is a slab test of a ray against a box; 0x50b090 the search that fills TriList.
#include "speedconv.h"
#include "maths.h"
#include "hullquery.h"
#include "collisiongrid.h" // cCollisionInfo
#include "hullcells.h"

// Exchanges two floats through their bit patterns (three exclusive ors).
inline void SwapFloatBits(float& p_a, float& p_b)
{
	*(int*) &p_a ^= *(int*) &p_b;
	*(int*) &p_b ^= *(int*) &p_a;
	*(int*) &p_a ^= *(int*) &p_b;
}

// Constant of this unit: the smallest ray direction component that is not treated as parallel.
// GLOBAL: LEGORACERS2 0x53760c
const float g_hullEpsilon = 1e-5f;

// The node queue of the ray search (its ring is at 0x6fe000, the queue fields at 0x6ff000).
// GLOBAL: LEGORACERS2 0x6fe000
sNodeQueue RayStackSpace;

// FUNCTION: LEGORACERS2 0x50ad20
int scAABBtree::RayIntersect(const Vector& p_a, const Vector& p_b, cCollisionInfo& p_c)
{
	Intersect(p_a, p_b, p_c);
	return m_mesh.RayIntersect(p_a, p_b, p_c, TriList);
}

// One axis of the slab test below: narrows p_tmin .. p_tmax to the part of the ray inside
// p_lo .. p_hi; 0 when nothing is left.
inline int ClipSlab(float p_o, float p_d, float p_lo, float p_hi, float& p_tmin, float& p_tmax)
{
	if (AbsBits(p_d) < g_hullEpsilon) {
		if (p_o > p_lo && p_o < p_hi) {
			return 1;
		}

		return 0;
	}
	else {
		float t1 = (p_lo - p_o) / p_d;
		float t2 = (p_hi - p_o) / p_d;
		if (t1 > t2) {
			SwapFloatBits(t1, t2);
		}

		if (t1 > p_tmax) {
			return 0;
		}

		if (t2 < p_tmin) {
			return 0;
		}

		if (t1 > p_tmin) {
			p_tmin = t1;
		}

		if (t2 < p_tmax) {
			p_tmax = t2;
		}
	}

	return 1;
}

// Slab test of the ray p_origin + t * p_dir against the box p_centre +- p_half for t from 0 to
// *p_tmax, one axis after the other. Returns whether the ray reaches the box.
// FUNCTION: LEGORACERS2 0x50ad60
int RayCubeIntersect(const Vector& p_origin, const Vector& p_dir, float& p_tmax, const Vector& p_centre, const Vector& p_half)
{
	const float* half = &p_half.m_x;
	float tmax = p_tmax;
	float tmin = 0.0f;
	if (!ClipSlab(p_origin.m_x, p_dir.m_x, p_centre.m_x - half[0], p_centre.m_x + half[0], tmin, tmax)) {
		return 0;
	}

	if (!ClipSlab(p_origin.m_y, p_dir.m_y, p_centre.m_y - half[1], p_centre.m_y + half[1], tmin, tmax)) {
		return 0;
	}

	if (!ClipSlab(p_origin.m_z, p_dir.m_z, p_centre.m_z - half[2], p_centre.m_z + half[2], tmin, tmax)) {
		return 0;
	}

	if (tmax < tmin) {
		return 0;
	}

	return 1;
}

// Walks the cell tree for the ray p_a + t * p_b (t up to the first float of p_c) and collects the
// triangle ids of the leaves the ray reaches in TriList. This object's box centre (0x18), half
// extents (0x24), corner offsets (0x30) and axis mask (0x94) drive the descent.
// FUNCTION: LEGORACERS2 0x50b090
void scAABBtree::Intersect(const Vector& p_a, const Vector& p_b, cCollisionInfo& p_c)
{
	TriList.m_unk0x0c = 0;
	TriList.m_first = 0xffff;
	float tmax = p_c.m_unk0x24;
	if (*m_unk0x00 == 0) {
		TriList.InsertSortedArray(m_unk0x00 + 2, m_unk0x00[1]);
		return;
	}

	RayStackSpace.FUN_0050a280(m_unk0x18.m_x, m_unk0x18.m_y, m_unk0x18.m_z);

	// e follows the queue's current entry (carried round the loop from the pop); the body also
	// reads the entry through the queue itself (fx47: that split is what gives the original's slots).
	sNodeEntry* e = RayStackSpace.m_cur;
	while (RayStackSpace.m_head != RayStackSpace.m_tail) {
		sNodeEntry* cur = RayStackSpace.m_cur;
		unsigned short node = cur->m_node;
		if (m_unk0x00[RayStackSpace.m_cur->m_node] == 0) {
			FUN_0050a300(&m_unk0x00[node + 1], &TriList);
		}
		else {
			if ((RayStackSpace.m_tail - RayStackSpace.m_head) + 8 > 0x100) {
				return;
			}

			Vector* corner = m_unk0x30;
			Vector* pos = &RayStackSpace.m_cur->m_pos;
			int scale = RayStackSpace.m_cur->m_scale << 1;
			unsigned int mask = m_unk0x00[node];
			float step = 1.0f / (float) scale;
			unsigned short* child = &m_unk0x00[node + 1];
			Vector half;
			FindBranchScale(step, half);
			sNodeEntry* out = RayStackSpace.m_next;
			unsigned int bit = 1;
			for (int c = m_unk0x90; c > 0; c--) {
				if (bit & mask) {
					Vector* o = &out->m_pos;
					*o = *pos;
					o->m_x = step * corner->m_x + o->m_x;
					o->m_y = step * corner->m_y + o->m_y;
					o->m_z = step * corner->m_z + o->m_z;
					if (RayCubeIntersect(p_a, p_b, tmax, *o, half)) {
						out->m_scale = (unsigned short) scale;
						out->m_node = *child + e->m_node;
						out = RayStackSpace.FUN_0050a890();
					}

					child++;
				}

				corner++;
				bit <<= 1;
			}
		}

		e = RayStackSpace.FUN_0050a2e0();
	}
}

// FUNCTION: LEGORACERS2 0x50b380
void scAABBtree::FindBranchScale(float p_scale, Vector& p_out) const
{
	const Vector* v = &m_unk0x24;
	switch (m_unk0x94_mask) {
	case 0:
		p_out = *v;
		return;
	case eLongAxisX:
		p_out.m_x = p_scale * v->m_x;
		return;
	case eLongAxisY:
		p_out.m_y = p_scale * v->m_y;
		return;
	case eLongAxisZ:
		p_out.m_z = p_scale * v->m_z;
		return;
	case eLongAxisX | eLongAxisY:
		p_out.m_x = p_scale * v->m_x;
		p_out.m_y = p_scale * v->m_y;
		return;
	case eLongAxisX | eLongAxisZ:
		p_out.m_x = p_scale * v->m_x;
		p_out.m_z = p_scale * v->m_z;
		return;
	case eLongAxisY | eLongAxisZ:
		p_out.m_y = p_scale * v->m_y;
		p_out.m_z = p_scale * v->m_z;
		return;
	case eLongAxisX | eLongAxisY | eLongAxisZ:
		p_out.m_x = p_scale * v->m_x;
		p_out.m_y = p_scale * v->m_y;
		p_out.m_z = p_scale * v->m_z;
	}
}
