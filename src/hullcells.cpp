#include "speedconv.h"
#include "maths.h"
#include "hullcells.h"
#include "collisionbody.h"
#include "sphere.h"

// Compilation unit 0x509a70 - 0x50ad00: queries of a hull's cell tree (the packed tree scAABBtree
// ::m_unk0x00 holds) with a box or a sphere's bounds. It opens with the maths.h initialiser
// (0x509a70 jmp -> 0x509a80, copy at 0x6fdffc, pi at 0x5375f4). The tree is a list of u16 nodes: a
// node whose first word is 0 is a leaf (count, then triangle ids); any other node's first word is a
// bit mask of the children it has (2 per axis for one long axis, 4 for two, 8 for three), followed
// by the u16 offset of each child from this node. The search keeps a queue of the nodes whose bounds
// reach the query box and collects the triangle ids of the leaves it reaches in TriList.

// The node queues of the one, two and three axis searches.
// GLOBAL: LEGORACERS2 0x6ff540
sNodeQueue StackSpace3D;
// GLOBAL: LEGORACERS2 0x700560
sNodeQueue StackSpace2D;
// GLOBAL: LEGORACERS2 0x701580
sNodeQueue StackSpace1D;

// FUNCTION: LEGORACERS2 0x509a90
int scAABBtree::Intersect(scOBox& p_box, scColl& p_coll)
{
	float ex = AbsBits(p_box.m_axis[0].m_x) * p_box.m_half.m_x + AbsBits(p_box.m_axis[1].m_x) * p_box.m_half.m_y + AbsBits(p_box.m_axis[2].m_x) * p_box.m_half.m_z;
	float ey = AbsBits(p_box.m_axis[0].m_y) * p_box.m_half.m_x + AbsBits(p_box.m_axis[1].m_y) * p_box.m_half.m_y + AbsBits(p_box.m_axis[2].m_y) * p_box.m_half.m_z;
	float ez = AbsBits(p_box.m_axis[0].m_z) * p_box.m_half.m_x + AbsBits(p_box.m_axis[1].m_z) * p_box.m_half.m_y + AbsBits(p_box.m_axis[2].m_z) * p_box.m_half.m_z;

	Vector hi = p_box.m_centre;
	Vector lo = p_box.m_centre;
	lo.m_x -= ex;
	lo.m_y -= ey;
	lo.m_z -= ez;
	hi.m_x += ex;
	hi.m_y += ey;
	hi.m_z += ez;

	if (!Intersect(lo, hi)) {
		return 0;
	}

	return m_mesh.Intersect(p_box, TriList, p_coll);
}

// FUNCTION: LEGORACERS2 0x509c40
int scAABBtree::Intersect(scSphere& p_sphere, scColl& p_coll)
{
	Vector hi = p_sphere.m_centre;
	Vector lo = p_sphere.m_centre;
	lo.m_x -= p_sphere.m_radius;
	lo.m_y -= p_sphere.m_radius;
	lo.m_z -= p_sphere.m_radius;
	hi.m_x += p_sphere.m_radius;
	hi.m_y += p_sphere.m_radius;
	hi.m_z += p_sphere.m_radius;

	if (!Intersect(lo, hi)) {
		return 0;
	}

	return m_mesh.Intersect(p_sphere, TriList, p_coll);
}

// The bounds p_min .. p_max against the cells: fills TriList with the triangle ids of the
// cells they reach and returns 1, or returns 0 when they miss the box.
// The original compiled this search with inlining off (op67): it calls every helper, even the 30-byte queue pop,
// and those copies are emitted right after it; the searches after it expand the same helpers. Nothing else
// refuses a callee of <= 40 IL at the top level of a function (notes/vc6_inlining.md).
#pragma inline_depth(0)
// FUNCTION: LEGORACERS2 0x509d00
int scAABBtree::Intersect(const Vector& p_min, const Vector& p_max) const
{
	TriList.m_unk0x0c = 0;
	TriList.m_first = 0xffff;

	float minX = p_min.m_x;
	if (minX > m_unk0xa8.m_x) {
		return 0;
	}
	float maxX = p_max.m_x;
	if (m_unk0x9c.m_x > maxX) {
		return 0;
	}
	float minY = p_min.m_y;
	if (minY > m_unk0xa8.m_y) {
		return 0;
	}
	float maxY = p_max.m_y;
	if (m_unk0x9c.m_y > maxY) {
		return 0;
	}
	float minZ = p_min.m_z;
	if (minZ > m_unk0xa8.m_z) {
		return 0;
	}
	float maxZ = p_max.m_z;
	if (m_unk0x9c.m_z > maxZ) {
		return 0;
	}

	switch (m_unk0x94_mask) {
	case 4: {
		float c = m_unk0x18.m_x;
		float hi = p_max.m_x;
		float lo = p_min.m_x;
		if (*m_unk0x00 == 0) {
			TriList.InsertSortedArray(m_unk0x00 + 2, m_unk0x00[1]);
			return 1;
		}
		StackSpace1D.FUN_0050a280(c, 0, 0);
		sNodeEntry* e = StackSpace1D.m_cur;
		while (StackSpace1D.m_head != StackSpace1D.m_tail) {
			if (m_unk0x00[e->m_node] == 0) {
				TriList.InsertSortedArray(&m_unk0x00[e->m_node + 2], m_unk0x00[e->m_node + 1]);
			} else {
				if ((StackSpace1D.m_tail - StackSpace1D.m_head) + 8 > 0x100) {
					return 1;
				}
				Subdivide1D(lo, hi, e, &StackSpace1D);
			}
			e = StackSpace1D.FUN_0050a2e0();
		}
		return 1;
	}
	case 2: {
		float c = m_unk0x18.m_y;
		float hi = p_max.m_y;
		float lo = p_min.m_y;
		if (*m_unk0x00 == 0) {
			TriList.InsertSortedArray(m_unk0x00 + 2, m_unk0x00[1]);
			return 1;
		}
		StackSpace1D.FUN_0050a280(c, 0, 0);
		sNodeEntry* e = StackSpace1D.m_cur;
		while (StackSpace1D.m_head != StackSpace1D.m_tail) {
			if (m_unk0x00[e->m_node] == 0) {
				FUN_0050a300(&m_unk0x00[e->m_node + 1], &TriList);
			} else {
				if ((StackSpace1D.m_tail - StackSpace1D.m_head) + 8 > 0x100) {
					return 1;
				}
				Subdivide1D(lo, hi, e, &StackSpace1D);
			}
			e = StackSpace1D.FUN_0050a2e0();
		}
		return 1;
	}
	case 1: {
		float c = m_unk0x18.m_y;
		// UNSURE-INIT (KILLED-DEF-KEY)
		float lo = 0.0f, hi = p_max.m_z;
		lo = p_min.m_z;
		if (*m_unk0x00 == 0) {
			FUN_0050a300(m_unk0x00 + 1, &TriList);
			return 1;
		}
		StackSpace1D.FUN_0050a280(c, 0, 0);
		sNodeEntry* e = StackSpace1D.m_cur;
		while (StackSpace1D.m_head != StackSpace1D.m_tail) {
			if (m_unk0x00[e->m_node] == 0) {
				FUN_0050a300(&m_unk0x00[e->m_node + 1], &TriList);
			} else {
				if ((StackSpace1D.m_tail - StackSpace1D.m_head) + 8 > 0x100) {
					return 1;
				}
				Subdivide1D(lo, hi, e, &StackSpace1D);
			}
			e = StackSpace1D.FUN_0050a2e0();
		}
		return 1;
	}
	case 6:
		if (FUN_0050a470(minX, minY, maxX, maxY, m_unk0x18.m_x, m_unk0x18.m_y)) {
			break;
		}
		return 0;
	case 5:
		if (FUN_0050a470(minX, minZ, maxX, maxZ, m_unk0x18.m_x, m_unk0x18.m_z)) {
			break;
		}
		return 0;
	case 3:
		if (FUN_0050a470(minY, minZ, maxY, maxZ, m_unk0x18.m_y, m_unk0x18.m_z)) {
			break;
		}
		return 0;
	case 7:
		if (FUN_0050a8b0(minX, minY, minZ, maxX, maxY, maxZ)) {
			break;
		}
		return 0;
	default:
		return 0;
	}

	return 1;
}
#pragma inline_depth()

// Sorted insert of p_count ids into the list; ids that are already in it are skipped when the list is a set
// (m_unk0x14). PS2 scList16::InsertSortedArray(const unsigned short*, int). An ordinary function here (op67): every
// search calls it out of line at its root leaf while expanding FUN_0050a300's copy of the same insert in its walk,
// which no inline body can give (a site refused at the start of a function is refused at every later one).
// FUNCTION: LEGORACERS2 0x50a110
void scList16::InsertSortedArray(const unsigned short* p_items, int p_count)
{
	if (m_unk0x0c + p_count > m_unk0x10) {
		p_count = m_unk0x10 - m_unk0x0c;
		if (p_count <= 0) {
			return;
		}
	}

	if (p_count == 0) {
		return;
	}

	sTriNode* cursor;
	if (m_unk0x0c == 0) {
		cursor = (sTriNode*) this;
		FUN_0050a810(p_items, p_count, &cursor);
	}
	else {
		cursor = (sTriNode*) this;
		const unsigned short* items = p_items;
		for (int remaining = p_count; remaining > 0; remaining--) {
			FUN_0050a710(*items, &cursor);
			items++;
		}
	}
}

// Which children of a node at p_pos can reach the box: the two-axis twin of FUN_0050ab60.
static inline int ChildMask2D(const Vector& p_pos, float p_min1, float p_min2, float p_max1, float p_max2)
{
	int mask = 0x1f;
	if (p_pos.m_x < p_min1) {
		mask = 0x1a;
	}
	else if (p_pos.m_x > p_max1) {
		mask = 0x15;
	}

	if (p_pos.m_y < p_min2) {
		mask &= 0x1c;
	}
	else if (p_pos.m_y > p_max2) {
		mask &= 0x13;
	}
	return mask;
}

// Two long axes: the same walk as Intersect with entries that carry two coordinates. p_c1 and
// p_c2 are the root node's position.
// FUNCTION: LEGORACERS2 0x50a470
int scAABBtree::FUN_0050a470(float p_min1, float p_min2, float p_max1, float p_max2, float p_c1, float p_c2) const
{
	if (*m_unk0x00 == 0) {
		TriList.InsertSortedArray(m_unk0x00 + 2, m_unk0x00[1]);
		return 1;
	}

	StackSpace2D.FUN_0050a280(p_c1, p_c2, 0.0f);

	sNodeEntry* e = StackSpace2D.m_cur;
	while (StackSpace2D.m_head != StackSpace2D.m_tail) {
		unsigned short* tree = m_unk0x00;
		unsigned int node = e->m_node;
		unsigned short bits = tree[node];
		if (bits == 0) {
			FUN_0050a300(&tree[node + 1], &TriList);
		}
		else {
			if ((StackSpace2D.m_tail - StackSpace2D.m_head) + 8 > 0x100) {
				return 1;
			}

			unsigned int mask = ChildMask2D(e->m_pos, p_min1, p_min2, p_max1, p_max2);

			unsigned int hit = bits;
			unsigned int visit = mask & hit;
			if (visit != 0) {
				const float* off = m_unk0xb4[0];
				int scale = e->m_scale << 1;
				sNodeEntry* out = StackSpace2D.m_next;
				unsigned short* child = &tree[node + 1];
				int bit = 1;
				float factor = 1.0f / (float) scale;
				for (int k = 4; k != 0; k--) {
					if (hit & bit) {
						if (visit & bit) {
							Vector* pos = &out->m_pos;
							pos->m_x = factor * off[0] + e->m_pos.m_x;
							pos->m_y = factor * off[1] + e->m_pos.m_y;
							out->m_scale = (unsigned short) scale;
							out->m_node = *child + e->m_node;
							out = StackSpace2D.FUN_0050a890();
						}

						child++;
					}

					off += 2;
					bit <<= 1;
				}
			}
		}

		e = StackSpace2D.FUN_0050a2e0();
	}

	return 1;
}

// Three long axes: the same walk with entries that carry all three coordinates (the child offsets
// are m_unk0x30, the box corners).
// FUNCTION: LEGORACERS2 0x50a8b0
int scAABBtree::FUN_0050a8b0(float p_minx, float p_miny, float p_minz, float p_maxx, float p_maxy, float p_maxz) const
{
	unsigned short* root = m_unk0x00;
	if (*root == 0) {
		TriList.InsertSortedArray(m_unk0x00 + 2, m_unk0x00[1]);
		return 1;
	}

	StackSpace3D.FUN_0050a280(m_unk0x18.m_x, m_unk0x18.m_y, m_unk0x18.m_z);

	sNodeEntry* e8;
	e8 = StackSpace3D.m_cur;
	while (StackSpace3D.m_head != StackSpace3D.m_tail) {
		if (m_unk0x00[e8->m_node] == 0) {
			FUN_0050a300(&m_unk0x00[e8->m_node + 1], &TriList);
		}
		else {
			if ((StackSpace3D.m_tail - StackSpace3D.m_head) + 8 > 0x100) {
				return 1;
			}

			float* pos = &e8->m_pos.m_x;
			unsigned int mask = FUN_0050ab60(pos, p_minx, p_maxx, p_miny, p_maxy, p_minz, p_maxz);
			unsigned int hit = m_unk0x00[e8->m_node];
			unsigned int both = hit & mask;
			if (both != 0) {
				int bit = 1;
				const Vector* off = m_unk0x30;
				unsigned short* child = &m_unk0x00[e8->m_node + 1];
				sNodeEntry* out = StackSpace3D.m_next;
				int scale = e8->m_scale << 1;
				float factor = 1.0f / (float) scale;
				for (int k = 8; k != 0; k--) {
					if (hit & bit) {
						if (both & bit) {
							// child cell origin: base + k * offset
							out->m_pos.m_x = factor * off->m_x + pos[0];
							out->m_pos.m_y = factor * off->m_y + pos[1];
							out->m_pos.m_z = factor * off->m_z + pos[2];
							out->m_scale = (unsigned short) scale;
							out->m_node = *child + e8->m_node;
							out = StackSpace3D.FUN_0050a890();
						}

						child++;
					}

					off++;
					bit <<= 1;
				}
			}
		}

		e8 = StackSpace3D.FUN_0050a2e0();
	}

	return 1;
}

// Which children of a node at p_pos can reach the box p_x0 .. p_x1 etc.: a mask of the eight
// octants (bit 0 = the low side on every axis).
// FUNCTION: LEGORACERS2 0x50ab60
unsigned int scAABBtree::FUN_0050ab60(float* p_pos, float p_x0, float p_x1, float p_y0, float p_y1, float p_z0, float p_z1) const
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
void scAABBtree::Subdivide1D(float p_lo, float p_hi, sNodeEntry* p_entry, sNodeQueue* p_queue) const
{
	unsigned int mask = 7;
	float x = p_entry->m_pos.m_x;
	if (x < p_lo) {
		mask = 6;
	} else if (x > p_hi) {
		mask = 5;
	}

	unsigned short* tree = m_unk0x00;
	unsigned int hit = tree[p_entry->m_node];
	mask &= hit;
	if (mask != 0) {
		int scale = p_entry->m_scale << 1;
		unsigned short* child = &tree[p_entry->m_node + 1];
		const float* off = m_unk0xd4;
		float factor = 1.0f / (float) scale;
		int bit = 1;
		int k = 2;
		sNodeEntry* out = p_queue->m_next;
		do {
			if (hit & bit) {
				if (mask & bit) {
					Vector* pos = &out->m_pos;
					pos->m_x = off[0] * factor + p_entry->m_pos.m_x;
					out->m_scale = (unsigned short) scale;
					out->m_node = p_entry->m_node + *child;
					p_queue->m_tail++;
					p_queue->m_next = &p_queue->m_ring[p_queue->m_tail & 0xff];
					out = p_queue->m_next;
				}
				child++;
			}
			off++;
			bit <<= 1;
			k--;
		} while (k != 0);
	}
}
