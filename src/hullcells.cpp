#include "maths.h"
#include "hullmodel.h"
#include "collisionbody.h"

// Compilation unit 0x509a70 - 0x50ad00: queries of a hull's cell tree (the packed tree cUnk0x4fa9a0
// ::m_unk0x00 holds) with a box or a sphere's bounds. It opens with the maths.h initialiser
// (0x509a70 jmp -> 0x509a80, copy at 0x6fdffc, pi at 0x5375f4). The tree is a list of u16 nodes: a
// node whose first word is 0 is a leaf (count, then triangle ids); any other node's first word is a
// bit mask of the children it has (2 per axis for one long axis, 4 for two, 8 for three), followed
// by the u16 offset of each child from this node. The search keeps a queue of the nodes whose bounds
// reach the query box and collects the triangle ids of the leaves it reaches in g_unk0x6fdfd8.

// A float's absolute value by masking the sign bit through an unsigned copy.
inline float FUN_inline_AbsBits(float p_x)
{
	unsigned int bits = *(unsigned int*) &p_x & 0x7fffffff;
	return *(float*) &bits;
}

// One list node of g_unk0x6fdfd8's pool.
struct sTriNode {
	unsigned short m_id;
	unsigned short m_next;
};

// The node queues of the one, two and three axis searches.
// GLOBAL: LEGORACERS2 0x6ff540
sNodeQueue g_unk0x6ff540;
// GLOBAL: LEGORACERS2 0x700560
sNodeQueue g_unk0x700560;
// GLOBAL: LEGORACERS2 0x701580
sNodeQueue g_unk0x701580;

// FUNCTION: LEGORACERS2 0x509a90
int cUnk0x4fa9a0::FUN_00509a90(cUnk0x505300* p_box, void* p_out)
{
	float ex = FUN_inline_AbsBits(p_box->m_axis[1].m_x) * p_box->m_half.m_y + (FUN_inline_AbsBits(p_box->m_axis[0].m_x) * p_box->m_half.m_x + FUN_inline_AbsBits(p_box->m_axis[2].m_x) * p_box->m_half.m_z);
	float ey = FUN_inline_AbsBits(p_box->m_axis[1].m_y) * p_box->m_half.m_y + (FUN_inline_AbsBits(p_box->m_axis[0].m_y) * p_box->m_half.m_x + FUN_inline_AbsBits(p_box->m_axis[2].m_y) * p_box->m_half.m_z);
	float ez = FUN_inline_AbsBits(p_box->m_axis[1].m_z) * p_box->m_half.m_y + (FUN_inline_AbsBits(p_box->m_axis[0].m_z) * p_box->m_half.m_x + FUN_inline_AbsBits(p_box->m_axis[2].m_z) * p_box->m_half.m_z);

	sVec3 hi = p_box->m_centre;
	sVec3 lo = p_box->m_centre;
	lo.m_x -= ex;
	lo.m_y -= ey;
	lo.m_z -= ez;
	hi.m_x += ex;
	hi.m_y += ey;
	hi.m_z += ez;

	if (!FUN_00509d00((float*) &lo, (float*) &hi)) {
		return 0;
	}

	return m_mesh.FUN_004fb240(p_box, &g_unk0x6fdfd8, (int) p_out);
}

// FUNCTION: LEGORACERS2 0x509c40
int cUnk0x4fa9a0::FUN_00509c40(float* p_sphere, void* p_out)
{
	sVec3 hi = *(sVec3*) p_sphere;
	sVec3 lo = *(sVec3*) p_sphere;
	lo.m_x -= p_sphere[3];
	lo.m_y -= p_sphere[3];
	lo.m_z -= p_sphere[3];
	hi.m_x += p_sphere[3];
	hi.m_y += p_sphere[3];
	hi.m_z += p_sphere[3];

	if (!FUN_00509d00((float*) &lo, (float*) &hi)) {
		return 0;
	}

	return m_mesh.FUN_004fb180(p_sphere, &g_unk0x6fdfd8, (int) p_out);
}

// The bounds p_min .. p_max against the cells: fills g_unk0x6fdfd8 with the triangle ids of the
// cells they reach and returns 1, or returns 0 when they miss the box.
// FUNCTION: LEGORACERS2 0x509d00
int cUnk0x4fa9a0::FUN_00509d00(float* p_min, float* p_max)
{
	g_unk0x6fdfd8.m_unk0x0c = 0;
	g_unk0x6fdfd8.m_first = 0xffff;

	float minX = p_min[0];
	if (minX > m_unk0xa8.m_x) {
		return 0;
	}
	float maxX = p_max[0];
	if (m_unk0x9c.m_x > maxX) {
		return 0;
	}
	float minY = p_min[1];
	if (minY > m_unk0xa8.m_y) {
		return 0;
	}
	float maxY = p_max[1];
	if (m_unk0x9c.m_y > maxY) {
		return 0;
	}
	float minZ = p_min[2];
	if (minZ > m_unk0xa8.m_z) {
		return 0;
	}
	float maxZ = p_max[2];
	if (m_unk0x9c.m_z > maxZ) {
		return 0;
	}

	switch (m_unk0x94_mask) {
	case 4: {
		float c = m_unk0x18.m_x;
		float hi = p_max[0];
		float lo = p_min[0];
		if (*m_unk0x00 == 0) {
			g_unk0x6fdfd8.FUN_0050a110(m_unk0x00 + 2, m_unk0x00[1]);
			return 1;
		}
		g_unk0x701580.FUN_0050a280(c, 0, 0);
		sNodeEntry* e = g_unk0x701580.m_cur;
		while (g_unk0x701580.m_head != g_unk0x701580.m_tail) {
			if (m_unk0x00[e->m_node] == 0) {
				g_unk0x6fdfd8.FUN_0050a110(&m_unk0x00[e->m_node + 2], m_unk0x00[e->m_node + 1]);
			} else {
				if ((g_unk0x701580.m_tail - g_unk0x701580.m_head) + 8 > 0x100) {
					return 1;
				}
				FUN_0050abf0(lo, hi, e, &g_unk0x701580);
			}
			e = g_unk0x701580.FUN_0050a2e0();
		}
		return 1;
	}
	case 2: {
		float c = m_unk0x18.m_y;
		float hi = p_max[1];
		float lo = p_min[1];
		if (*m_unk0x00 == 0) {
			g_unk0x6fdfd8.FUN_0050a110(m_unk0x00 + 2, m_unk0x00[1]);
			return 1;
		}
		g_unk0x701580.FUN_0050a280(c, 0, 0);
		sNodeEntry* e = g_unk0x701580.m_cur;
		while (g_unk0x701580.m_head != g_unk0x701580.m_tail) {
			if (m_unk0x00[e->m_node] == 0) {
				FUN_0050a300(&m_unk0x00[e->m_node + 1], &g_unk0x6fdfd8);
			} else {
				if ((g_unk0x701580.m_tail - g_unk0x701580.m_head) + 8 > 0x100) {
					return 1;
				}
				FUN_0050abf0(lo, hi, e, &g_unk0x701580);
			}
			e = g_unk0x701580.FUN_0050a2e0();
		}
		return 1;
	}
	case 1: {
		float c = m_unk0x18.m_y;
		float hi = p_max[2];
		float lo = p_min[2];
		if (*m_unk0x00 == 0) {
			FUN_0050a300(m_unk0x00 + 1, &g_unk0x6fdfd8);
			return 1;
		}
		g_unk0x701580.FUN_0050a280(c, 0, 0);
		sNodeEntry* e = g_unk0x701580.m_cur;
		while (g_unk0x701580.m_head != g_unk0x701580.m_tail) {
			if (m_unk0x00[e->m_node] == 0) {
				FUN_0050a300(&m_unk0x00[e->m_node + 1], &g_unk0x6fdfd8);
			} else {
				if ((g_unk0x701580.m_tail - g_unk0x701580.m_head) + 8 > 0x100) {
					return 1;
				}
				FUN_0050abf0(lo, hi, e, &g_unk0x701580);
			}
			e = g_unk0x701580.FUN_0050a2e0();
		}
		return 1;
	}
	case 6:
		if (FUN_0050a470(minX, minY, maxX, maxY, m_unk0x18.m_x, m_unk0x18.m_y)) {
			return 1;
		}
		return 0; // match-only: cases 5 / 3 end in `break;` - this arm's own `return 0` scores higher (89.5 vs 88.1); the original keeps one shared `return 0` block right after this case
	case 5:
		if (FUN_0050a470(minX, minZ, maxX, maxZ, m_unk0x18.m_x, m_unk0x18.m_z)) {
			return 1;
		}
		break;
	case 3:
		if (FUN_0050a470(minY, minZ, maxY, maxZ, m_unk0x18.m_y, m_unk0x18.m_z)) {
			return 1;
		}
		break;
	case 7:
		if (!FUN_0050a8b0(minX, minY, minZ, maxX, maxY, maxZ)) {
			break;
		}
		return 1;
	}

	return 0;
}

// Sorted insert of p_count ids into the list; ids that are already in it are skipped when the list
// is a set (m_unk0x14).
// FUNCTION: LEGORACERS2 0x50a110
void sTriCell::FUN_0050a110(unsigned short* p_items, int p_count)
{
	int count = p_count;
	int used = m_unk0x0c;
	int last = p_count;
	sTriNode* pool;

	if (used + count > m_unk0x10) {
		count = m_unk0x10 - used;
		if (count <= 0) {
			return;
		}
	}
	if (count == 0) {
		return;
	}

	if (m_unk0x0c == 0) {
		unsigned short oldFirst = m_first;
		m_first = (unsigned short) m_unk0x0c;
		sTriNode* node = (sTriNode*) m_pool;
		if (count > 1) {
			int k = count - 1;
			do {
				m_unk0x0c++;
				node->m_id = *p_items;
				node->m_next = (unsigned short) m_unk0x0c;
				node++;
				p_items++;
				k--;
			} while (k != 0);
		}
		node->m_id = *p_items;
		node->m_next = oldFirst;
		m_unk0x0c++;
		return;
	}

	if (count > 0) {
		sTriNode* cur = (sTriNode*) this;
		int k = count;
		do {
			unsigned short item = *p_items;
			if (m_unk0x0c == 0) {
				if (m_unk0x10 > 0) {
					unsigned short oldFirst = m_first;
					m_first = (unsigned short) m_unk0x0c;
					((sTriNode*) m_pool)->m_next = oldFirst;
					((sTriNode*) m_pool)[m_unk0x0c].m_id = item;
					m_unk0x0c++;
				}
			} else {
				pool = (sTriNode*) m_pool;
				sTriNode* node = &pool[cur->m_next];
				if (node != (sTriNode*) m_end) {
					do {
						last = node->m_id;
						if (last >= item) {
							break;
						}
						cur = &pool[cur->m_next];
						node = &pool[node->m_next];
					} while (node != (sTriNode*) m_end);
				}
				if ((last != item || !m_unk0x14) && m_unk0x0c < m_unk0x10) {
					unsigned short oldNext = cur->m_next;
					cur->m_next = (unsigned short) m_unk0x0c;
					((sTriNode*) m_pool)[m_unk0x0c].m_next = oldNext;
					((sTriNode*) m_pool)[m_unk0x0c].m_id = item;
					m_unk0x0c++;
				}
			}
			p_items++;
			k--;
		} while (k != 0);
	}
}


// As FUN_0050a110, written out again for an array whose first word is the count (p_items points
// at that word).
// FUNCTION: LEGORACERS2 0x50a300
void FUN_0050a300(unsigned short* p_items, sTriCell* p_cell)
{
	int count = *p_items;
	unsigned short* items = p_items + 1;
	int used = p_cell->m_unk0x0c;
	unsigned int last = (unsigned int) p_cell;
	sTriNode* pool;

	if (used + count > p_cell->m_unk0x10) {
		count = p_cell->m_unk0x10 - used;
		if (count <= 0) {
			return;
		}
	}
	if (count == 0) {
		return;
	}

	if (p_cell->m_unk0x0c == 0) {
		unsigned short oldFirst = p_cell->m_first;
		p_cell->m_first = (unsigned short) p_cell->m_unk0x0c;
		sTriNode* node = (sTriNode*) p_cell->m_pool;
		if (count > 1) {
			int k = count - 1;
			do {
				p_cell->m_unk0x0c++;
				node->m_id = *items;
				node->m_next = (unsigned short) p_cell->m_unk0x0c;
				node++;
				items++;
				k--;
			} while (k != 0);
		}
		node->m_id = *items;
		node->m_next = oldFirst;
		p_cell->m_unk0x0c++;
		return;
	}

	if (count > 0) {
		sTriNode* cur = (sTriNode*) p_cell;
		int k = count;
		do {
			unsigned short item = *items;
			if (p_cell->m_unk0x0c == 0) {
				if (p_cell->m_unk0x10 > 0) {
					unsigned short oldFirst = p_cell->m_first;
					p_cell->m_first = (unsigned short) p_cell->m_unk0x0c;
					((sTriNode*) p_cell->m_pool)->m_next = oldFirst;
					((sTriNode*) p_cell->m_pool)[p_cell->m_unk0x0c].m_id = item;
					p_cell->m_unk0x0c++;
				}
			} else {
				pool = (sTriNode*) p_cell->m_pool;
				sTriNode* node = &pool[cur->m_next];
				if (node != (sTriNode*) p_cell->m_end) {
					do {
						last = node->m_id;
						if (last >= item) {
							break;
						}
						cur = &pool[cur->m_next];
						node = &pool[node->m_next];
					} while (node != (sTriNode*) p_cell->m_end);
				}
				if ((last != item || !p_cell->m_unk0x14) && p_cell->m_unk0x0c < p_cell->m_unk0x10) {
					unsigned short oldNext = cur->m_next;
					cur->m_next = (unsigned short) p_cell->m_unk0x0c;
					((sTriNode*) p_cell->m_pool)[p_cell->m_unk0x0c].m_next = oldNext;
					((sTriNode*) p_cell->m_pool)[p_cell->m_unk0x0c].m_id = item;
					p_cell->m_unk0x0c++;
				}
			}
			items++;
			k--;
		} while (k != 0);
	}
}

// Sorted insert of one id, starting from the list node *p_cursor (which is moved along). Returns 1
// when the id was added.
// FUNCTION: LEGORACERS2 0x50a710
int sTriCell::FUN_0050a710(int p_id, unsigned short** p_cursor)
{
	if (m_unk0x0c == 0) {
		if (m_unk0x10 <= 0) {
			return 0;
		}
		unsigned short oldFirst = m_first;
		m_first = (unsigned short) m_unk0x0c;
		((sTriNode*) m_pool)->m_next = oldFirst;
		((sTriNode*) m_pool)[m_unk0x0c].m_id = (unsigned short) p_id;
		m_unk0x0c++;
		return 1;
	}

	sTriNode* pool = (sTriNode*) m_pool;
	sTriNode* node = &pool[((sTriNode*) *p_cursor)->m_next];
	int last;
	if (node == (sTriNode*) m_end) {
		last = p_id;
	} else {
		do {
			last = node->m_id;
			if (p_id <= last) {
				break;
			}
			*p_cursor = (unsigned short*) &pool[((sTriNode*) *p_cursor)->m_next];
			pool = (sTriNode*) m_pool;
			node = &pool[node->m_next];
		} while (node != (sTriNode*) m_end);
	}

	if (last == p_id && m_unk0x14) {
		return 0;
	}
	if (m_unk0x0c < m_unk0x10) {
		sTriNode* cur = (sTriNode*) *p_cursor;
		unsigned short oldNext = cur->m_next;
		cur->m_next = (unsigned short) m_unk0x0c;
		((sTriNode*) m_pool)[m_unk0x0c].m_next = oldNext;
		((sTriNode*) m_pool)[m_unk0x0c].m_id = (unsigned short) p_id;
		m_unk0x0c++;
		return 1;
	}
	return 0;
}

// Appends p_count ids to the empty list (the first of them takes over the old head link).
// FUNCTION: LEGORACERS2 0x50a810
void sTriCell::FUN_0050a810(unsigned short* p_src, int p_count, unsigned short** p_cursor)
{
	unsigned short oldNext = ((sTriNode*) *p_cursor)->m_next;
	((sTriNode*) *p_cursor)->m_next = (unsigned short) m_unk0x0c;
	*p_cursor = (unsigned short*) &((sTriNode*) m_pool)[m_unk0x0c];
	unsigned short* src = p_src;
	if (p_count > 1) {
		int k = p_count - 1;
		do {
			src++;
			m_unk0x0c++;
			*(*p_cursor) = src[-1];
			(*p_cursor)[1] = (unsigned short) m_unk0x0c;
			*p_cursor += 2;
			k--;
		} while (k != 0);
	}
	**p_cursor = *src;
	(*p_cursor)[1] = oldNext;
	m_unk0x0c++;
}

// Resets the queue and pushes the root node (node 0, scale 1) at p_a, p_b, p_c.
// FUNCTION: LEGORACERS2 0x50a280
void sNodeQueue::FUN_0050a280(float p_a, float p_b, float p_c)
{
	m_tail = 0;
	m_head = 0;
	m_unk0x1010 = 0;
	m_cur = m_ring;
	m_ring[0].m_node = 0;
	m_ring[0].m_pos[0] = p_a;
	m_ring[0].m_pos[1] = p_b;
	m_ring[0].m_pos[2] = p_c;
	m_ring[0].m_scale = 1;
	FUN_0050a890();
}

// FUNCTION: LEGORACERS2 0x50a2e0
sNodeEntry* sNodeQueue::FUN_0050a2e0()
{
	m_head++;
	return m_cur = &m_ring[m_head & 0xff];
}

// FUNCTION: LEGORACERS2 0x50a890
void sNodeQueue::FUN_0050a890()
{
	m_tail++;
	m_next = &m_ring[m_tail & 0xff];
}

// Two long axes: the same walk as FUN_00509d00 with entries that carry two coordinates. p_c1 and
// p_c2 are the root node's position.
// FUNCTION: LEGORACERS2 0x50a470
int cUnk0x4fa9a0::FUN_0050a470(float p_min1, float p_min2, float p_max1, float p_max2, float p_c1, float p_c2)
{
	if (*m_unk0x00 == 0) {
		g_unk0x6fdfd8.FUN_0050a110(m_unk0x00 + 2, m_unk0x00[1]);
		return 1;
	}

	g_unk0x700560.m_tail = 0;
	g_unk0x700560.m_head = 0;
	g_unk0x700560.m_unk0x1010 = 0;
	g_unk0x700560.m_ring[0].m_node = 0;
	g_unk0x700560.m_ring[0].m_pos[0] = p_c1;
	g_unk0x700560.m_next = g_unk0x700560.m_ring;
	g_unk0x700560.m_cur = g_unk0x700560.m_ring;
	g_unk0x700560.m_ring[0].m_pos[1] = p_c2;
	g_unk0x700560.m_ring[0].m_pos[2] = 0;
	g_unk0x700560.m_ring[0].m_scale = 1;
	g_unk0x700560.FUN_0050a890();

	while (g_unk0x700560.m_head != g_unk0x700560.m_tail) {
		sNodeEntry* e = g_unk0x700560.m_cur;
		unsigned short* tree = m_unk0x00;
		unsigned int node = e->m_node;
		unsigned int bits = tree[node];

		if (bits == 0) {
			unsigned short* items = &tree[node + 2];
			int n = tree[node + 1];
			if (g_unk0x6fdfd8.m_unk0x10 < g_unk0x6fdfd8.m_unk0x0c + n) {
				n = g_unk0x6fdfd8.m_unk0x10 - g_unk0x6fdfd8.m_unk0x0c;
				if (n <= 0) {
					goto next;
				}
			}
			if (n != 0) {
				if (g_unk0x6fdfd8.m_unk0x0c == 0) {
					unsigned short* cursor = (unsigned short*) &g_unk0x6fdfd8;
					g_unk0x6fdfd8.FUN_0050a810(items, n, &cursor);
				} else {
					unsigned short* cursor = (unsigned short*) &g_unk0x6fdfd8;
					if (n > 0) {
						do {
							g_unk0x6fdfd8.FUN_0050a710(*items, &cursor);
							items++;
							n--;
						} while (n != 0);
					}
				}
			}
		} else {
			if ((g_unk0x700560.m_tail - g_unk0x700560.m_head) + 8 > 0x100) {
				return 1;
			}

			unsigned int mask = 0x1f;
			if (e->m_pos[0] < p_min1) {
				mask = 0x1a;
			} else if (e->m_pos[0] > p_max1) {
				mask = 0x15;
			}
			if (e->m_pos[1] < p_min2) {
				mask &= 0x1c;
			} else if (e->m_pos[1] > p_max2) {
				mask &= 0x13;
			}
			unsigned int hit = bits;
			mask &= hit;
			if (mask != 0) {
				float* off = m_unk0xb4[0];
				unsigned short scale = e->m_scale;
				unsigned short* child = &tree[node + 1];
				int bit = 1;
				int k = 4;
				float factor = 1.0f / (float) (scale << 1);
				sNodeEntry* out = g_unk0x700560.m_next;
				do {
					if (hit & bit) {
						if (mask & bit) {
							out->m_pos[0] = factor * off[0] + e->m_pos[0];
							out->m_pos[1] = factor * off[1] + e->m_pos[1];
							out->m_scale = (unsigned short) (scale << 1);
							out->m_node = *child + e->m_node;
							g_unk0x700560.FUN_0050a890();
							out = g_unk0x700560.m_next;
						}
						child++;
					}
					off += 2;
					bit <<= 1;
					k--;
				} while (k != 0);
			}
		}
	next:
		g_unk0x700560.m_head++;
		g_unk0x700560.m_cur = &g_unk0x700560.m_ring[g_unk0x700560.m_head & 0xff];
	}

	return 1;
}

// Three long axes: the same walk with entries that carry all three coordinates (the child offsets
// are m_unk0x30, the box corners).
// FUNCTION: LEGORACERS2 0x50a8b0
int cUnk0x4fa9a0::FUN_0050a8b0(float p_minx, float p_miny, float p_minz, float p_maxx, float p_maxy, float p_maxz)
{
	if (*m_unk0x00 == 0) {
		g_unk0x6fdfd8.FUN_0050a110(m_unk0x00 + 2, m_unk0x00[1]);
		return 1;
	}

	g_unk0x6ff540.m_ring[0].m_pos[2] = m_unk0x18.m_z;
	g_unk0x6ff540.m_ring[0].m_pos[1] = m_unk0x18.m_y;
	g_unk0x6ff540.m_ring[0].m_pos[0] = m_unk0x18.m_x;
	g_unk0x6ff540.m_tail = 0;
	g_unk0x6ff540.m_head = 0;
	g_unk0x6ff540.m_unk0x1010 = 0;
	g_unk0x6ff540.m_next = g_unk0x6ff540.m_ring;
	g_unk0x6ff540.m_cur = g_unk0x6ff540.m_ring;
	g_unk0x6ff540.m_ring[0].m_node = 0;
	g_unk0x6ff540.m_ring[0].m_scale = 1;
	g_unk0x6ff540.FUN_0050a890();

	while (g_unk0x6ff540.m_head != g_unk0x6ff540.m_tail) {
		sNodeEntry* e = g_unk0x6ff540.m_cur;
		unsigned short* tree = m_unk0x00;
		unsigned int node = e->m_node;

		if (tree[node] != 0) {
			if ((g_unk0x6ff540.m_tail - g_unk0x6ff540.m_head) + 8 > 0x100) {
				return 1;
			}

			unsigned int mask = FUN_0050ab60(e->m_pos, p_minx, p_maxx, p_miny, p_maxy, p_minz, p_maxz);
			unsigned int hit = tree[e->m_node];
			mask &= hit;
			if (mask != 0) {
				unsigned short* child = &tree[e->m_node + 1];
				unsigned short scale = e->m_scale;
				sVec3* off = m_unk0x30;
				int bit = 1;
				int k = 8;
				float factor = 1.0f / (float) (scale << 1);
				sNodeEntry* out = g_unk0x6ff540.m_next;
				do {
					if (hit & bit) {
						if (mask & bit) {
							out->m_pos[0] = factor * off->m_x + e->m_pos[0];
							out->m_pos[1] = factor * off->m_y + e->m_pos[1];
							out->m_pos[2] = factor * off->m_z + e->m_pos[2];
							out->m_scale = (unsigned short) (scale << 1);
							out->m_node = *child + e->m_node;
							g_unk0x6ff540.m_tail++;
							out = &g_unk0x6ff540.m_ring[g_unk0x6ff540.m_tail & 0xff];
							g_unk0x6ff540.m_next = out;
						}
						child++;
					}
					off++;
					bit <<= 1;
					k--;
				} while (k != 0);
			}
		} else {
			unsigned short* items = &tree[node + 2];
			int n = tree[node + 1];
			if (g_unk0x6fdfd8.m_unk0x10 < g_unk0x6fdfd8.m_unk0x0c + n) {
				n = g_unk0x6fdfd8.m_unk0x10 - g_unk0x6fdfd8.m_unk0x0c;
				if (n <= 0) {
					goto next;
				}
			}
			if (n != 0) {
				if (g_unk0x6fdfd8.m_unk0x0c == 0) {
					unsigned short* cursor = (unsigned short*) &g_unk0x6fdfd8;
					g_unk0x6fdfd8.FUN_0050a810(items, n, &cursor);
				} else {
					unsigned short* cursor = (unsigned short*) &g_unk0x6fdfd8;
					if (n > 0) {
						do {
							g_unk0x6fdfd8.FUN_0050a710(*items, &cursor);
							items++;
							n--;
						} while (n != 0);
					}
				}
			}
		}
	next:
		g_unk0x6ff540.m_head++;
		g_unk0x6ff540.m_cur = &g_unk0x6ff540.m_ring[g_unk0x6ff540.m_head & 0xff];
	}

	return 1;
}

// Which children of a node at p_pos can reach the box p_x0 .. p_x1 etc.: a mask of the eight
// octants (bit 0 = the low side on every axis).
// FUNCTION: LEGORACERS2 0x50ab60
unsigned int cUnk0x4fa9a0::FUN_0050ab60(float* p_pos, float p_x0, float p_x1, float p_y0, float p_y1, float p_z0, float p_z1)
{
	unsigned int mask = 0x1ff;
	if (p_pos[0] < p_x0) {
		mask = 0x1aa;
	} else if (p_pos[0] > p_x1) {
		mask = 0x155;
	}
	if (p_pos[1] < p_y0) {
		mask &= 0x1cc;
	} else if (p_pos[1] > p_y1) {
		mask &= 0x133;
	}
	if (p_pos[2] < p_z0) {
		mask &= 0x1f0;
	} else if (p_pos[2] > p_z1) {
		mask &= 0x10f;
	}
	return mask;
}

// One long axis: queues the children of the entry that reach p_lo .. p_hi.
// FUNCTION: LEGORACERS2 0x50abf0
void cUnk0x4fa9a0::FUN_0050abf0(float p_lo, float p_hi, sNodeEntry* p_entry, sNodeQueue* p_queue)
{
	unsigned int mask = 7;
	if (p_entry->m_pos[0] < p_lo) {
		mask = 6;
	} else if (p_entry->m_pos[0] > p_hi) {
		mask = 5;
	}

	unsigned short* tree = m_unk0x00;
	unsigned int hit = tree[p_entry->m_node];
	mask &= hit;
	if (mask != 0) {
		unsigned short scale = p_entry->m_scale;
		unsigned short* child = &tree[p_entry->m_node + 1];
		float* off = m_unk0xd4;
		int bit = 1;
		int k = 2;
		float factor = 1.0f / (float) (scale << 1);
		sNodeEntry* out = p_queue->m_next;
		do {
			if (hit & bit) {
				if (mask & bit) {
					out->m_pos[0] = factor * off[0] + p_entry->m_pos[0];
					out->m_scale = (unsigned short) (scale << 1);
					out->m_node = p_entry->m_node + *child;
					p_queue->m_tail++;
					out = &p_queue->m_ring[p_queue->m_tail & 0xff];
					p_queue->m_next = out;
				}
				child++;
			}
			off++;
			bit <<= 1;
			k--;
		} while (k != 0);
	}
}
