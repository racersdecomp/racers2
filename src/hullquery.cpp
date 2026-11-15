// One compilation unit (0x50ad00 - 0x50b480): hull queries against a triangle cell. It opens with
// the maths.h initialiser (0x50ad00 jmp -> 0x50ad10, copy at 0x6fdfd8+, pi at its own constant).
// 0x50ad60 is a slab test of a ray against a box; 0x50b090 the search that fills g_unk0x6fdfd8.
#include "maths.h"
#include "hullquery.h"

// A float's absolute value by masking the sign bit through an unsigned copy.
inline float FUN_inline_AbsBits(float p_x)
{
	unsigned int bits = *(unsigned int*) &p_x & 0x7fffffff;
	return *(float*) &bits;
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

// Slab test of the ray p_origin + t * p_dir against the box p_centre +- p_half for t from 0 to
// *p_tmax. Returns whether the ray reaches the box.
// FUNCTION: LEGORACERS2 0x50ad60
int FUN_0050ad60(float* p_origin, float* p_dir, float* p_tmax, float* p_centre, float* p_half)
{
	float tmax = *p_tmax;
	float tmin = 0.0f;

	for (int i = 0; i < 3; i++) {
		float d = p_dir[i];
		float o = p_origin[i];
		if (FUN_inline_AbsBits(d) >= g_hullEpsilon) {
			float t1 = ((p_centre[i] - p_half[i]) - o) / d;
			float t2 = ((p_centre[i] + p_half[i]) - o) / d;
			if (t2 < t1) {
				float t = t1;
				t1 = t2;
				t2 = t;
			}

			if (tmax < t1) {
				return 0;
			}

			if (t2 < tmin) {
				return 0;
			}

			if (tmin < t1) {
				tmin = t1;
			}

			if (t2 < tmax) {
				tmax = t2;
			}
		}
		else {
			if (o <= p_centre[i] - p_half[i]) {
				return 0;
			}

			if (p_centre[i] + p_half[i] <= o) {
				return 0;
			}
		}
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

	g_unk0x6fe000.m_ring[0].m_pos[0] = m_unk0x18.m_x;
	g_unk0x6fe000.m_ring[0].m_pos[1] = m_unk0x18.m_y;
	g_unk0x6fe000.m_ring[0].m_pos[2] = m_unk0x18.m_z;
	g_unk0x6fe000.m_tail = 0;
	g_unk0x6fe000.m_head = 0;
	g_unk0x6fe000.m_unk0x1010 = 0;
	g_unk0x6fe000.m_next = g_unk0x6fe000.m_ring;
	g_unk0x6fe000.m_cur = g_unk0x6fe000.m_ring;
	g_unk0x6fe000.m_ring[0].m_node = 0;
	g_unk0x6fe000.m_ring[0].m_scale = 1;
	g_unk0x6fe000.FUN_0050a890();

	sNodeEntry* e = g_unk0x6fe000.m_cur;
	while (g_unk0x6fe000.m_head != g_unk0x6fe000.m_tail) {
		unsigned int node = e->m_node;
		if (m_unk0x00[node] == 0) {
			unsigned short* ids = &m_unk0x00[node + 2];
			int count = m_unk0x00[node + 1];
			if (g_unk0x6fdfd8.m_unk0x0c + count > g_unk0x6fdfd8.m_unk0x10) {
				count = g_unk0x6fdfd8.m_unk0x10 - g_unk0x6fdfd8.m_unk0x0c;
				if (count <= 0) {
					goto next;
				}
			}

			if (count != 0) {
				unsigned short* cursor = (unsigned short*) &g_unk0x6fdfd8;
				if (g_unk0x6fdfd8.m_unk0x0c == 0) {
					g_unk0x6fdfd8.FUN_0050a810(ids, count, &cursor);
				}
				else {
					cursor = (unsigned short*) &g_unk0x6fdfd8;
					for (; count > 0; count--) {
						g_unk0x6fdfd8.FUN_0050a710(*ids, &cursor);
						ids++;
					}
				}
			}
		}
		else {
			if ((g_unk0x6fe000.m_tail - g_unk0x6fe000.m_head) + 8 > 0x100) {
				return;
			}

			unsigned int mask = m_unk0x00[node];
			unsigned short* childOffset = &m_unk0x00[node + 1];
			unsigned short scale = e->m_scale;
			float step = 1.0f / (float) (scale << 1);
			float half[3];
			((sUnk0x50b380*) this)->FUN_0050b380(step, (sVec3*) half);
			sVec3* corner = m_unk0x30;
			sNodeEntry* out = g_unk0x6fe000.m_next;
			unsigned int bit = 1;
			for (int c = m_unk0x90; c > 0; c--) {
				if (bit & mask) {
					out->m_pos[0] = e->m_pos[0];
					out->m_pos[1] = e->m_pos[1];
					out->m_pos[2] = e->m_pos[2];
					out->m_pos[0] = step * corner->m_x + out->m_pos[0];
					out->m_pos[1] = step * corner->m_y + out->m_pos[1];
					out->m_pos[2] = step * corner->m_z + out->m_pos[2];
					if (FUN_0050ad60((float*) p_a, (float*) p_b, &tmax, out->m_pos, half)) {
						out->m_scale = (unsigned short) (scale << 1);
						out->m_node = *childOffset + e->m_node;
						g_unk0x6fe000.m_tail++;
						g_unk0x6fe000.m_next = &g_unk0x6fe000.m_ring[g_unk0x6fe000.m_tail & 0xff];
						out = g_unk0x6fe000.m_next;
					}

					childOffset++;
				}

				corner++;
				bit <<= 1;
			}
		}

	next:
		g_unk0x6fe000.FUN_0050a2e0();
		e = g_unk0x6fe000.m_cur;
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
