#ifndef HULLCELLS_H
#define HULLCELLS_H

#include "hullmodel.h"

// Inline helpers of the hull cell searches (units 0x509a70 hullcells.cpp and 0x50ad00 hullquery.cpp): the
// triangle list inserts of scList16 and the node queue (PS2 scStack). They are kept out of hullmodel.h, which many
// other units include.

// These bodies are defined under an inline depth of 1: each is expanded where it is called directly, but a call
// inside an expanded body stays a call (as in the original).
#pragma inline_depth(1) // ORIGINAL-INLINE-DEPTH (op67, TRACKS HULL-INLINE-DEPTH): evidenced, not a match device

// Sorted insert of one id, starting from the cursor (which is moved along). Returns 1 when the id was added.
// FUNCTION: LEGORACERS2 0x50a710
inline int scList16::InsertSortedId(int p_id, sTriNode** p_cursor)
{
	if (m_Count == 0) {
		if (m_Capacity <= 0) {
			return 0;
		}
		unsigned int oldFirst = m_First;
		m_First = (unsigned short) m_Count;
		((sTriNode*) m_pPool)->m_Next = (unsigned short) oldFirst;
		((sTriNode*) m_pPool)[m_Count].m_Id = (unsigned short) p_id;
		m_Count++;
		return 1;
	}

	// m_pool is read at every step: the out-of-line copy reloads it after the cursor store (which may alias it),
	// the copies expanded with a local cursor do not (0x50a110)
	sTriNode* node = &((sTriNode*) m_pPool)[(*p_cursor)->m_Next];
	int last;
	if (node != (sTriNode*) m_pEnd) {
		while (1) {
			last = node->m_Id;
			if (last >= p_id) {
				break;
			}

			*p_cursor = &((sTriNode*) m_pPool)[(*p_cursor)->m_Next];
			node = &((sTriNode*) m_pPool)[node->m_Next];
			if (node == (sTriNode*) m_pEnd) {
				break;
			}
		}
	}

	// `last` is left unset when the list walk does not start (as in the original: an assignment there
	// would let c2 thread that edge past this compare, rule UNINIT-JOIN)
	if (last == p_id && m_Unique) {
		return 0;
	}

	if (m_Count >= m_Capacity) {
		return 0;
	}

	sTriNode* cur = *p_cursor;
	unsigned int oldNext = cur->m_Next;
	cur->m_Next = (unsigned short) m_Count;
	((sTriNode*) m_pPool)[m_Count].m_Next = (unsigned short) oldNext;
	((sTriNode*) m_pPool)[m_Count].m_Id = (unsigned short) p_id;
	m_Count++;
	return 1;
}

// Appends p_count ids to the empty list (the last of them takes over the old head link).
// FUNCTION: LEGORACERS2 0x50a810
inline void scList16::AppendToEmpty(const unsigned short* p_src, int p_count, sTriNode** p_cursor)
{
	unsigned int oldNext = (*p_cursor)->m_Next;
	(*p_cursor)->m_Next = (unsigned short) m_Count;
	*p_cursor = &((sTriNode*) m_pPool)[m_Count];
	const unsigned short* src = p_src;
	if (p_count > 1) {
		int remaining = p_count - 1;
		do {
			m_Count++;
			(*p_cursor)->m_Id = *src;
			(*p_cursor)->m_Next = (unsigned short) m_Count;
			(*p_cursor)++;
			src++;
			remaining--;
		} while (remaining != 0);
	}
	(*p_cursor)->m_Id = *src;
	(*p_cursor)->m_Next = (unsigned short) oldNext;
	m_Count++;
}

// Adds a leaf's triangle ids (count first, then the ids) to the list. It repeats the body of
// scList16::InsertSortedArray instead of calling it: the searches call that out of line at their root leaf but
// expand this at the leaves of the walk. PC-only; PS2 calls InsertSortedArray at every leaf.
// FUNCTION: LEGORACERS2 0x50a300
inline void InsertSortedLeaf(unsigned short* p_items, scList16* p_cell)
{
	// items is read before count: the other order changes the register allocation.
	const unsigned short* items = p_items + 1;
	int count = *p_items;
	if (p_cell->m_Count + count > p_cell->m_Capacity) {
		count = p_cell->m_Capacity - p_cell->m_Count;
		if (count <= 0) {
			return;
		}
	}

	if (count == 0) {
		return;
	}

	// The empty-list branch has a cursor of its own (separate stack slot from the other one).
	sTriNode* cursor;
	if (p_cell->m_Count == 0) {
		sTriNode* first = (sTriNode*) p_cell;
		p_cell->AppendToEmpty(items, count, &first);
	}
	else {
		cursor = (sTriNode*) p_cell;
		// `it` must be its own loop pointer, defined before the loop guard. The up-counting index is PS2's.
		const unsigned short* it = items;
		for (int i = 0; i < count; i++) {
			p_cell->InsertSortedId(*it, &cursor);
			it++;
		}
	}
}

// Pop: the next entry becomes the current one (returned).
// FUNCTION: LEGORACERS2 0x50a2e0
inline sNodeEntry* sNodeQueue::Pop()
{
	m_Head++;
	return m_pCur = &m_Ring[m_Head & 0xff];
}

// The entry just written is complete: advance (returns the next entry to write).
// FUNCTION: LEGORACERS2 0x50a890
inline sNodeEntry* sNodeQueue::Advance()
{
	m_Tail++;
	return m_pNext = &m_Ring[m_Tail & 0xff];
}

// Resets the queue and pushes the root node (node 0, scale 1) at p_x, p_y, p_z.
// FUNCTION: LEGORACERS2 0x50a280
inline void sNodeQueue::Reset(float p_x, float p_y, float p_z)
{
	m_Tail = 0;
	m_Head = 0;
	m_unk0x1010 = 0;
	m_pNext = m_Ring;
	m_pCur = m_Ring;
	sNodeEntry* entry = m_pNext;
	entry->m_Node = 0;
	entry->m_Pos.m_X = p_x;
	entry->m_Pos.m_Y = p_y;
	entry->m_Pos.m_Z = p_z;
	entry->m_Scale = 1;
	Advance();
}

// Two long axes: queues the children of p_entry whose quarter of the node can reach the box p_min .. p_max.
// PS2 scAABBtree::Subdivide2D(float, float, float, float, const scBranch*, scStack*) const (multidef = inline).
inline void scAABBtree::Subdivide2D(float p_min1, float p_min2, float p_max1, float p_max2, const sNodeEntry* p_entry, sNodeQueue* p_queue) const
{
	// PS2 order: the mask first, then the node's child bits; the tree is read directly, without node locals. PC keeps
	// the masked bits in a separate `both` (as CollectTriangles3D and Subdivide1D).
	unsigned int hit = 0; // UNSURE-INIT (KILLED-DEF-KEY)
	int mask = 0x1f;
	if (p_entry->m_Pos.m_X < p_min1) {
		mask = 0x1a;
	}
	else if (p_entry->m_Pos.m_X > p_max1) {
		mask = 0x15;
	}

	if (p_entry->m_Pos.m_Y < p_min2) {
		mask &= 0x1c;
	}
	else if (p_entry->m_Pos.m_Y > p_max2) {
		mask &= 0x13;
	}

	hit = m_pNodes[p_entry->m_Node];
	unsigned int both = hit & mask;
	if (both != 0) {
		const sPoint* off = m_FlatCorners;
		int scale = p_entry->m_Scale << 1;
		sNodeEntry* out = p_queue->m_pNext;
		unsigned short* child = &m_pNodes[p_entry->m_Node + 1];
		int bit = 1;
		float factor = 1.0f / (float) scale;
		for (int k = 4; k != 0; k--) {
			if (hit & bit) {
				if (both & bit) {
					sVec3* pos = &out->m_Pos;
					pos->m_X = factor * off->m_X + p_entry->m_Pos.m_X;
					pos->m_Y = factor * off->m_Y + p_entry->m_Pos.m_Y;
					out->m_Scale = (unsigned short) scale;
					out->m_Node = *child + p_entry->m_Node;
					out = p_queue->Advance();
				}

				child++;
			}

			off++;
			bit <<= 1;
		}
	}
}

#pragma inline_depth()

#endif // HULLCELLS_H
