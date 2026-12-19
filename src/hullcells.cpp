#include "speedconv.h"
#include "maths.h"
#include "hullcells.h"
#include "collisionbody.h"
#include "sphere.h"

// Compilation unit 0x509a70 - 0x50ad00: queries of a hull's cell tree (the packed tree scAABBtree
// ::m_nodes holds) with a box or a sphere's bounds. It opens with the maths.h initialiser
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
	float ex = AbsBits(p_box.m_Axis[0].m_x) * p_box.m_Half.m_x + AbsBits(p_box.m_Axis[1].m_x) * p_box.m_Half.m_y + AbsBits(p_box.m_Axis[2].m_x) * p_box.m_Half.m_z;
	float ey = AbsBits(p_box.m_Axis[0].m_y) * p_box.m_Half.m_x + AbsBits(p_box.m_Axis[1].m_y) * p_box.m_Half.m_y + AbsBits(p_box.m_Axis[2].m_y) * p_box.m_Half.m_z;
	float ez = AbsBits(p_box.m_Axis[0].m_z) * p_box.m_Half.m_x + AbsBits(p_box.m_Axis[1].m_z) * p_box.m_Half.m_y + AbsBits(p_box.m_Axis[2].m_z) * p_box.m_Half.m_z;

	Vector hi = p_box.m_Centre;
	Vector lo = p_box.m_Centre;
	lo.m_x -= ex;
	lo.m_y -= ey;
	lo.m_z -= ez;
	hi.m_x += ex;
	hi.m_y += ey;
	hi.m_z += ez;

	if (!Intersect(lo, hi)) {
		return 0;
	}

	return m_Mesh.Intersect(p_box, TriList, p_coll);
}

// FUNCTION: LEGORACERS2 0x509c40
int scAABBtree::Intersect(scSphere& p_sphere, scColl& p_coll)
{
	Vector hi = p_sphere.m_Centre;
	Vector lo = p_sphere.m_Centre;
	lo.m_x -= p_sphere.m_Radius;
	lo.m_y -= p_sphere.m_Radius;
	lo.m_z -= p_sphere.m_Radius;
	hi.m_x += p_sphere.m_Radius;
	hi.m_y += p_sphere.m_Radius;
	hi.m_z += p_sphere.m_Radius;

	if (!Intersect(lo, hi)) {
		return 0;
	}

	return m_Mesh.Intersect(p_sphere, TriList, p_coll);
}

// The bounds p_min .. p_max against the cells: fills TriList with the triangle ids of the
// cells they reach and returns 1, or returns 0 when they miss the box.
// Compiled with inlining off: it calls every helper, and those copies are emitted right after it.
#pragma inline_depth(0) // ORIGINAL-INLINE-DEPTH (op67, TRACKS HULL-INLINE-DEPTH): evidenced, not a match device
// FUNCTION: LEGORACERS2 0x509d00
int scAABBtree::Intersect(const Vector& p_min, const Vector& p_max) const
{
	TriList.m_Count = 0;
	TriList.m_First = 0xffff;

	float minX = p_min.m_x;
	if (minX > m_Max.m_x) {
		return 0;
	}
	float maxX = p_max.m_x;
	if (m_Min.m_x > maxX) {
		return 0;
	}
	float minY = p_min.m_y;
	if (minY > m_Max.m_y) {
		return 0;
	}
	float maxY = p_max.m_y;
	if (m_Min.m_y > maxY) {
		return 0;
	}
	float minZ = p_min.m_z;
	if (minZ > m_Max.m_z) {
		return 0;
	}
	float maxZ = p_max.m_z;
	if (m_Min.m_z > maxZ) {
		return 0;
	}

	switch (m_LongAxisMask) {
	case eLongAxisX: {
		float c = m_Box.m_Center.m_x;
		float hi = p_max.m_x;
		float lo = p_min.m_x;
		if (*m_pNodes == 0) {
			TriList.InsertSortedArray(m_pNodes + 2, m_pNodes[1]);
			return 1;
		}
		StackSpace1D.Reset(c, 0, 0);
		sNodeEntry* e = StackSpace1D.m_pCur;
		while (StackSpace1D.m_Head != StackSpace1D.m_Tail) {
			if (m_pNodes[e->m_Node] == 0) {
				TriList.InsertSortedArray(&m_pNodes[e->m_Node + 2], m_pNodes[e->m_Node + 1]);
			} else {
				if ((StackSpace1D.m_Tail - StackSpace1D.m_Head) + 8 > 0x100) {
					return 1;
				}
				Subdivide1D(lo, hi, e, &StackSpace1D);
			}
			e = StackSpace1D.Pop();
		}
		return 1;
	}
	case eLongAxisY: {
		float c = m_Box.m_Center.m_y;
		float hi = p_max.m_y;
		float lo = p_min.m_y;
		if (*m_pNodes == 0) {
			TriList.InsertSortedArray(m_pNodes + 2, m_pNodes[1]);
			return 1;
		}
		StackSpace1D.Reset(c, 0, 0);
		sNodeEntry* e = StackSpace1D.m_pCur;
		while (StackSpace1D.m_Head != StackSpace1D.m_Tail) {
			if (m_pNodes[e->m_Node] == 0) {
				InsertSortedLeaf(&m_pNodes[e->m_Node + 1], &TriList);
			} else {
				if ((StackSpace1D.m_Tail - StackSpace1D.m_Head) + 8 > 0x100) {
					return 1;
				}
				Subdivide1D(lo, hi, e, &StackSpace1D);
			}
			e = StackSpace1D.Pop();
		}
		return 1;
	}
	case eLongAxisZ: {
		float c = m_Box.m_Center.m_y;
		// UNSURE-INIT (KILLED-DEF-KEY)
		float lo = 0.0f, hi = p_max.m_z;
		lo = p_min.m_z;
		if (*m_pNodes == 0) {
			InsertSortedLeaf(m_pNodes + 1, &TriList);
			return 1;
		}
		StackSpace1D.Reset(c, 0, 0);
		sNodeEntry* e = StackSpace1D.m_pCur;
		while (StackSpace1D.m_Head != StackSpace1D.m_Tail) {
			if (m_pNodes[e->m_Node] == 0) {
				InsertSortedLeaf(&m_pNodes[e->m_Node + 1], &TriList);
			} else {
				if ((StackSpace1D.m_Tail - StackSpace1D.m_Head) + 8 > 0x100) {
					return 1;
				}
				Subdivide1D(lo, hi, e, &StackSpace1D);
			}
			e = StackSpace1D.Pop();
		}
		return 1;
	}
	case eLongAxisX | eLongAxisY:
		if (CollectTriangles2D(minX, minY, maxX, maxY, m_Box.m_Center.m_x, m_Box.m_Center.m_y)) {
			break;
		}
		return 0;
	case eLongAxisX | eLongAxisZ:
		if (CollectTriangles2D(minX, minZ, maxX, maxZ, m_Box.m_Center.m_x, m_Box.m_Center.m_z)) {
			break;
		}
		return 0;
	case eLongAxisY | eLongAxisZ:
		if (CollectTriangles2D(minY, minZ, maxY, maxZ, m_Box.m_Center.m_y, m_Box.m_Center.m_z)) {
			break;
		}
		return 0;
	case eLongAxisX | eLongAxisY | eLongAxisZ:
		if (CollectTriangles3D(minX, minY, minZ, maxX, maxY, maxZ)) {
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
// (m_unique). An ordinary function, not inline: every search calls it out of line at its root leaf.
// FUNCTION: LEGORACERS2 0x50a110
void scList16::InsertSortedArray(const unsigned short* p_items, int p_count)
{
	if (m_Count + p_count > m_Capacity) {
		p_count = m_Capacity - m_Count;
		if (p_count <= 0) {
			return;
		}
	}

	if (p_count == 0) {
		return;
	}

	sTriNode* cursor;
	if (m_Count == 0) {
		sTriNode* first = (sTriNode*) this;
		AppendToEmpty(p_items, p_count, &first);
	}
	else {
		cursor = (sTriNode*) this;
		const unsigned short* items = p_items;
		for (int i = 0; i < p_count; i++) {
			InsertSortedId(*items, &cursor);
			items++;
		}
	}
}

// Two long axes: the same walk as Intersect with entries that carry two coordinates. p_c1 and
// p_c2 are the root node's position.
// FUNCTION: LEGORACERS2 0x50a470
int scAABBtree::CollectTriangles2D(float p_min1, float p_min2, float p_max1, float p_max2, float p_c1, float p_c2) const
{
	if (*m_pNodes == 0) {
		TriList.InsertSortedArray(m_pNodes + 2, m_pNodes[1]);
		return 1;
	}

	StackSpace2D.Reset(p_c1, p_c2, 0.0f);

	sNodeEntry* e = StackSpace2D.m_pCur;
	while (StackSpace2D.m_Head != StackSpace2D.m_Tail) {
		if (m_pNodes[e->m_Node] == 0) {
			InsertSortedLeaf(&m_pNodes[e->m_Node + 1], &TriList);
		}
		else {
			if ((StackSpace2D.m_Tail - StackSpace2D.m_Head) + 8 > 0x100) {
				return 1;
			}

			Subdivide2D(p_min1, p_min2, p_max1, p_max2, e, &StackSpace2D);
		}

		e = StackSpace2D.Pop();
	}

	return 1;
}

// Three long axes: the same walk with entries that carry all three coordinates (the child offsets
// are m_corners, the box corners).
// FUNCTION: LEGORACERS2 0x50a8b0
int scAABBtree::CollectTriangles3D(float p_minx, float p_miny, float p_minz, float p_maxx, float p_maxy, float p_maxz) const
{
	unsigned short* root = m_pNodes;
	if (*root == 0) {
		TriList.InsertSortedArray(m_pNodes + 2, m_pNodes[1]);
		return 1;
	}

	StackSpace3D.Reset(m_Box.m_Center.m_x, m_Box.m_Center.m_y, m_Box.m_Center.m_z);

	sNodeEntry* e8;
	e8 = StackSpace3D.m_pCur;
	while (StackSpace3D.m_Head != StackSpace3D.m_Tail) {
		if (m_pNodes[e8->m_Node] == 0) {
			InsertSortedLeaf(&m_pNodes[e8->m_Node + 1], &TriList);
		}
		else {
			if ((StackSpace3D.m_Tail - StackSpace3D.m_Head) + 8 > 0x100) {
				return 1;
			}

			float* pos = &e8->m_Pos.m_X;
			unsigned int mask = GetOctantMask(pos, p_minx, p_maxx, p_miny, p_maxy, p_minz, p_maxz);
			unsigned int hit = m_pNodes[e8->m_Node];
			unsigned int both = hit & mask;
			if (both != 0) {
				int bit = 1;
				const Vector* off = m_Corners;
				unsigned short* child = &m_pNodes[e8->m_Node + 1];
				sNodeEntry* out = StackSpace3D.m_pNext;
				int scale = e8->m_Scale << 1;
				float factor = 1.0f / (float) scale;
				int k;
				// UNSURE-INIT (KILLED-DEF-KEY): bit keeps its initialiser and is set again here. The first value is
				// never read; it makes bit live from the top of the block, and the store that is emitted is this one.
				for (bit = 1, k = 8; k != 0; k--) {
					if (hit & bit) {
						if (both & bit) {
							// child cell origin: base + k * offset
							sVec3* o = &out->m_Pos; // own pointer: the position stores stay above the scale store
							o->m_X = factor * off->m_x + pos[0];
							o->m_Y = factor * off->m_y + pos[1];
							o->m_Z = factor * off->m_z + pos[2];
							out->m_Scale = (unsigned short) scale;
							out->m_Node = *child + e8->m_Node;
							out = StackSpace3D.Advance();
						}

						child++;
					}

					off++;
					bit <<= 1;
				}
			}
		}

		e8 = StackSpace3D.Pop();
	}

	return 1;
}

// Which children of a node at p_pos can reach the box p_x0 .. p_x1 etc.: a mask of the eight
// octants (bit 0 = the low side on every axis).
// FUNCTION: LEGORACERS2 0x50ab60
unsigned int scAABBtree::GetOctantMask(float* p_pos, float p_x0, float p_x1, float p_y0, float p_y1, float p_z0, float p_z1) const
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
	// UNSURE-INIT (KILLED-DEF-KEY): hit is declared first with an initialiser that is never read, and read from
	// the tree after the mask is known (as bit in CollectTriangles3D).
	unsigned int hit = 0;
	unsigned int mask = 7;
	float x = p_entry->m_Pos.m_X;
	if (x < p_lo) {
		mask = 6;
	} else if (x > p_hi) {
		mask = 5;
	}

	unsigned short* tree = m_pNodes;
	hit = tree[p_entry->m_Node];
	unsigned int both = hit & mask;
	if (both != 0) {
		// child is computed before scale (register order).
		unsigned short* child = &tree[p_entry->m_Node + 1];
		int scale = p_entry->m_Scale << 1;
		const float* off = m_unk0xd4;
		float factor = 1.0f / (float) scale;
		int bit = 1;
		int k = 2;
		sNodeEntry* out = p_queue->m_pNext;
		do {
			if (hit & bit) {
				if (both & bit) {
					sVec3* pos = &out->m_Pos;
					pos->m_X = off[0] * factor + p_entry->m_Pos.m_X;
					out->m_Scale = (unsigned short) scale;
					out->m_Node = p_entry->m_Node + *child;
					p_queue->m_Tail++;
					p_queue->m_pNext = &p_queue->m_Ring[p_queue->m_Tail & 0xff];
					out = p_queue->m_pNext;
				}
				child++;
			}
			off++;
			bit <<= 1;
			k--;
		} while (k != 0);
	}
}
