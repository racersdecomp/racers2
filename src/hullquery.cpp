// One compilation unit (0x50ad00 - 0x50b480): hull queries against a triangle cell. It opens with
// the maths.h initialiser (0x50ad00 jmp -> 0x50ad10, copy at 0x6fdfd8+, pi at its own constant).
// 0x50ad60 is a slab test of a ray against a box; 0x50b090 the search that fills g_unk0x6fdfd8.
#include "maths.h"
#include "hullquery.h"
#include "hullcells.h"

// A float's absolute value by masking the sign bit through an unsigned copy.
inline float FUN_inline_AbsBits(float p_x)
{
	unsigned int bits = *(unsigned int*) &p_x & 0x7fffffff;
	return *(float*) &bits;
}

// Exchanges two floats through their bit patterns (three exclusive ors).
inline void FUN_inline_SwapBits(float& p_a, float& p_b)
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
sNodeQueue g_unk0x6fe000;

// FUNCTION: LEGORACERS2 0x50ad20
int cUnk0x4fa9a0::FUN_0050ad20(void* p_a, void* p_b, sUnk0x50b380* p_c)
{
	FUN_0050b090(p_a, p_b, p_c);
	return m_mesh.FUN_004fb3e0(p_a, p_b, p_c, &g_unk0x6fdfd8);
}

// One axis of the slab test below: narrows p_tmin .. p_tmax to the part of the ray inside
// p_lo .. p_hi; 0 when nothing is left.
inline int FUN_inline_Slab(float p_o, float p_d, float p_lo, float p_hi, float& p_tmin, float& p_tmax)
{
	if (FUN_inline_AbsBits(p_d) < g_hullEpsilon) {
		if (p_o > p_lo && p_o < p_hi) {
			return 1;
		}

		return 0;
	}
	else {
		float t1 = (p_lo - p_o) / p_d;
		float t2 = (p_hi - p_o) / p_d;
		if (t1 > t2) {
			FUN_inline_SwapBits(t1, t2);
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
int FUN_0050ad60(float* p_origin, float* p_dir, float* p_tmax, float* p_centre, float* p_half)
{
	float tmax = *p_tmax;
	float tmin = 0.0f;
	if (!FUN_inline_Slab(p_origin[0], p_dir[0], p_centre[0] - p_half[0], p_centre[0] + p_half[0], tmin, tmax)) {
		return 0;
	}

	if (!FUN_inline_Slab(p_origin[1], p_dir[1], p_centre[1] - p_half[1], p_centre[1] + p_half[1], tmin, tmax)) {
		return 0;
	}

	if (!FUN_inline_Slab(p_origin[2], p_dir[2], p_centre[2] - p_half[2], p_centre[2] + p_half[2], tmin, tmax)) {
		return 0;
	}

	if (tmax < tmin) {
		return 0;
	}

	return 1;
}

// Walks the cell tree for the ray p_a + t * p_b (t up to the first float of p_c) and collects the
// triangle ids of the leaves the ray reaches in g_unk0x6fdfd8. This object's box centre (0x18), half
// extents (0x24), corner offsets (0x30) and axis mask (0x94) drive the descent.
// FUNCTION: LEGORACERS2 0x50b090
void cUnk0x4fa9a0::FUN_0050b090(void* p_a, void* p_b, sUnk0x50b380* p_c)
{
	g_unk0x6fdfd8.m_unk0x0c = 0;
	g_unk0x6fdfd8.m_first = 0xffff;
	float tmax = p_c->m_unk0x24.m_x;
	if (*m_unk0x00 == 0) {
		g_unk0x6fdfd8.FUN_0050a110(m_unk0x00 + 2, m_unk0x00[1]);
		return;
	}

	g_unk0x6fe000.m_tail = 0;
	g_unk0x6fe000.m_head = 0;
	g_unk0x6fe000.m_unk0x1010 = 0;
	g_unk0x6fe000.m_next = g_unk0x6fe000.m_ring;
	g_unk0x6fe000.m_cur = g_unk0x6fe000.m_ring;
	g_unk0x6fe000.m_ring[0].m_node = 0;
	g_unk0x6fe000.m_ring[0].m_pos.FUN_inline_Set(m_unk0x18.m_x, m_unk0x18.m_y, m_unk0x18.m_z);
	g_unk0x6fe000.m_ring[0].m_scale = 1;
	g_unk0x6fe000.FUN_0050a890();

	sNodeEntry* e = g_unk0x6fe000.m_cur;
	while (g_unk0x6fe000.m_head != g_unk0x6fe000.m_tail) {
		if (m_unk0x00[e->m_node] == 0) {
			FUN_inline_AddLeaf(&m_unk0x00[e->m_node + 1], &g_unk0x6fdfd8);
		}
		else {
			if ((g_unk0x6fe000.m_tail - g_unk0x6fe000.m_head) + 8 > 0x100) {
				return;
			}

			sVec3* pos = &e->m_pos;
			int scale = e->m_scale << 1;
			unsigned int mask = m_unk0x00[e->m_node];
			unsigned short* child = &m_unk0x00[e->m_node + 1];
			sVec3* corner = m_unk0x30;
			sVec3 half;
			float step = 1.0f / (float) scale;
			((sUnk0x50b380*) this)->FUN_0050b380(step, &half);
			sNodeEntry* out = g_unk0x6fe000.m_next;
			unsigned int bit = 1;
			for (int c = m_unk0x90; c > 0; c--) {
				if (bit & mask) {
					out->m_pos = *pos;
					out->m_pos.m_x = step * corner->m_x + out->m_pos.m_x;
					out->m_pos.m_y = step * corner->m_y + out->m_pos.m_y;
					out->m_pos.m_z = step * corner->m_z + out->m_pos.m_z;
					if (FUN_0050ad60((float*) p_a, (float*) p_b, &tmax, &out->m_pos.m_x, &half.m_x)) {
						out->m_scale = (unsigned short) scale;
						out->m_node = *child + e->m_node;
						FUN_inline_Advance(&g_unk0x6fe000);
						out = g_unk0x6fe000.m_next;
					}

					child++;
				}

				corner++;
				bit <<= 1;
			}
		}

		e = FUN_inline_Pop(&g_unk0x6fe000);
	}
}

// FUNCTION: LEGORACERS2 0x50b380
void sUnk0x50b380::FUN_0050b380(float p_scale, sVec3* p_out)
{
	sVec3* v = &m_unk0x24;
	switch (m_unk0x94) {
	case 0:
		*p_out = *v;
		return;
	case 4:
		p_out->m_x = p_scale * v->m_x;
		return;
	case 2:
		p_out->m_y = p_scale * v->m_y;
		return;
	case 1:
		p_out->m_z = p_scale * v->m_z;
		return;
	case 6:
		p_out->m_x = p_scale * v->m_x;
		p_out->m_y = p_scale * v->m_y;
		return;
	case 5:
		p_out->m_x = p_scale * v->m_x;
		p_out->m_z = p_scale * v->m_z;
		return;
	case 3:
		p_out->m_y = p_scale * v->m_y;
		p_out->m_z = p_scale * v->m_z;
		return;
	case 7:
		p_out->m_x = p_scale * v->m_x;
		p_out->m_y = p_scale * v->m_y;
		p_out->m_z = p_scale * v->m_z;
	}
}
