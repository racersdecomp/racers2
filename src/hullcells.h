#ifndef HULLCELLS_H
#define HULLCELLS_H

#include "hullmodel.h"

// Inline helpers of the hull cell searches (units 0x509a70 hullcells.cpp and 0x50ad00 hullquery.cpp): the
// triangle list inserts of scList16 and the node queue (PS2 scStack). They are kept out of hullmodel.h, which many
// other units include.

// The original defined these bodies under an inline depth of 1 (op67, plan 12-13b R5): each one is expanded where
// it is called directly, but a call INSIDE an expanded body stays a call, while the out-of-line copies expand
// their own callees. Evidence: the free 0x50a890 is a call inside every expanded 0x50a280 (0x50a470, 0x50a8b0,
// 0x50b090) and expanded in 0x50a280's own copy and at 0x50b090's direct site; 0x50a710 / 0x50a810 are calls inside
// every expanded 0x50a300 and expanded in its copy. No budget or nested share refuses a callee of <= 40 IL
// (notes/vc6_inlining.md), only the depth limit does.
#pragma inline_depth(1) // ORIGINAL-INLINE-DEPTH (op67, TRACKS HULL-INLINE-DEPTH): evidenced, not a match device

// Sorted insert of one id, starting from the cursor (which is moved along). Returns 1 when the id was added.
// FUNCTION: LEGORACERS2 0x50a710
inline int scList16::FUN_0050a710(int p_id, sTriNode** p_cursor)
{
	if (m_unk0x0c == 0) {
		if (m_unk0x10 <= 0) {
			return 0;
		}
		unsigned int oldFirst = m_first;
		m_first = (unsigned short) m_unk0x0c;
		((sTriNode*) m_pool)->m_next = (unsigned short) oldFirst;
		((sTriNode*) m_pool)[m_unk0x0c].m_id = (unsigned short) p_id;
		m_unk0x0c++;
		return 1;
	}

	// m_pool is read at every step: the out-of-line copy reloads it after the cursor store (which may alias it),
	// the copies expanded with a local cursor do not (0x50a110)
	sTriNode* node = &((sTriNode*) m_pool)[(*p_cursor)->m_next];
	int last;
	if (node != (sTriNode*) m_end) {
		while (1) {
			last = node->m_id;
			if (last >= p_id) {
				break;
			}

			*p_cursor = &((sTriNode*) m_pool)[(*p_cursor)->m_next];
			node = &((sTriNode*) m_pool)[node->m_next];
			if (node == (sTriNode*) m_end) {
				break;
			}
		}
	}

	// `last` is left unset when the list walk does not start (as in the original: an assignment there
	// would let c2 thread that edge past this compare, rule UNINIT-JOIN)
	if (last == p_id && m_unk0x14) {
		return 0;
	}

	if (m_unk0x0c >= m_unk0x10) {
		return 0;
	}

	sTriNode* cur = *p_cursor;
	unsigned int oldNext = cur->m_next;
	cur->m_next = (unsigned short) m_unk0x0c;
	((sTriNode*) m_pool)[m_unk0x0c].m_next = (unsigned short) oldNext;
	((sTriNode*) m_pool)[m_unk0x0c].m_id = (unsigned short) p_id;
	m_unk0x0c++;
	return 1;
}

// Appends p_count ids to the empty list (the last of them takes over the old head link).
// FUNCTION: LEGORACERS2 0x50a810
inline void scList16::FUN_0050a810(const unsigned short* p_src, int p_count, sTriNode** p_cursor)
{
	unsigned int oldNext = (*p_cursor)->m_next;
	(*p_cursor)->m_next = (unsigned short) m_unk0x0c;
	*p_cursor = &((sTriNode*) m_pool)[m_unk0x0c];
	const unsigned short* src = p_src;
	if (p_count > 1) {
		int remaining = p_count - 1;
		do {
			m_unk0x0c++;
			(*p_cursor)->m_id = *src;
			(*p_cursor)->m_next = (unsigned short) m_unk0x0c;
			(*p_cursor)++;
			src++;
			remaining--;
		} while (remaining != 0);
	}
	(*p_cursor)->m_id = *src;
	(*p_cursor)->m_next = (unsigned short) oldNext;
	m_unk0x0c++;
}

// Adds a leaf's triangle ids (count first, then the ids) to the list: the sorted insert of
// scList16::InsertSortedArray written out again (not a call of it: the searches call InsertSortedArray out of line
// at their root leaf and expand this body at the leaves of the walk, which no single inline body can give).
// PC-only (op84): PS2 has no such function, its searches call InsertSortedArray(&tree[node + 2], tree[node + 1]) at
// every leaf. One text serves both units: the expansions in hullcells.cpp (0x50a470) and hullquery.cpp (0x50b090)
// show the same allocation, which differs only from this out-of-line copy (see the `it` note below).
// FUNCTION: LEGORACERS2 0x50a300
inline void FUN_0050a300(unsigned short* p_items, scList16* p_cell)
{
	// items before count (op85): read in this order the leaf's base and index stay live past the items lea, so in
	// every expansion items cannot share their registers and takes its loop copy's register (one register, as the
	// original); with count read first the lea is their last use and items takes ecx (then `mov edi,ecx`).
	const unsigned short* items = p_items + 1;
	int count = *p_items;
	if (p_cell->m_unk0x0c + count > p_cell->m_unk0x10) {
		count = p_cell->m_unk0x10 - p_cell->m_unk0x0c;
		if (count <= 0) {
			return;
		}
	}

	if (count == 0) {
		return;
	}

	// The empty-list branch hands 0x50a810 a cursor of its own (op79): the original keeps the two cursors in
	// different stack slots in every search that expands this (0x50a470 / 0x50a8b0 / 0x50b090 frames 4 bytes
	// larger than with one shared cursor; 0x50b090: 0x50a810's in the dead p_c slot, 0x50a710's at [esp+0x24]).
	sTriNode* cursor;
	if (p_cell->m_unk0x0c == 0) {
		sTriNode* first = (sTriNode*) p_cell;
		p_cell->FUN_0050a810(items, count, &first);
	}
	else {
		cursor = (sTriNode*) p_cell;
		// `it`: this copy's loop pointer is a separate object defined before the loop guard (the p_items slot); without
		// it 0x50a300 drops to 80.61. The expansions do not merge it with items either (c2 copy coalescing needs items'
		// only definition right before the copy): they give both one register through the items-before-count order
		// above (op85).
		// The up-counting index is PS2's (byte-identical to a countdown here).
		const unsigned short* it = items;
		for (int i = 0; i < count; i++) {
			p_cell->FUN_0050a710(*it, &cursor);
			it++;
		}
	}
}

// Pop: the next entry becomes the current one (returned).
// FUNCTION: LEGORACERS2 0x50a2e0
inline sNodeEntry* sNodeQueue::FUN_0050a2e0()
{
	m_head++;
	return m_cur = &m_ring[m_head & 0xff];
}

// The entry just written is complete: advance (returns the next entry to write).
// FUNCTION: LEGORACERS2 0x50a890
inline sNodeEntry* sNodeQueue::FUN_0050a890()
{
	m_tail++;
	return m_next = &m_ring[m_tail & 0xff];
}

// Resets the queue and pushes the root node (node 0, scale 1) at p_x, p_y, p_z.
// FUNCTION: LEGORACERS2 0x50a280
inline void sNodeQueue::FUN_0050a280(float p_x, float p_y, float p_z)
{
	m_tail = 0;
	m_head = 0;
	m_unk0x1010 = 0;
	m_next = m_ring;
	m_cur = m_ring;
	sNodeEntry* entry = m_next;
	entry->m_node = 0;
	entry->m_pos.m_x = p_x;
	entry->m_pos.m_y = p_y;
	entry->m_pos.m_z = p_z;
	entry->m_scale = 1;
	FUN_0050a890();
}

// Two long axes: queues the children of p_entry whose quarter of the node can reach the box p_min .. p_max.
// PS2 scAABBtree::Subdivide2D(float, float, float, float, const scBranch*, scStack*) const (multidef = inline).
inline void scAABBtree::Subdivide2D(float p_min1, float p_min2, float p_max1, float p_max2, const sNodeEntry* p_entry, sNodeQueue* p_queue) const
{
	// PS2 order (op134): the mask first, then the node's child bits and `mask &= hit` (the original's `and ebx,edx` on
	// mask's register); the tree read written as m_unk0x00[p_entry->m_node] here and at the caller's leaf test (81.70 ->
	// 83.73; with tree / node locals on either side 70.56). Open: the original shares the caller's leaf-test load
	// (`mov dx; test dx,dx`) with this read, ours reloads it (no caller spelling changes that, 7 tried).
	int mask = 0x1f;
	if (p_entry->m_pos.m_x < p_min1) {
		mask = 0x1a;
	}
	else if (p_entry->m_pos.m_x > p_max1) {
		mask = 0x15;
	}

	if (p_entry->m_pos.m_y < p_min2) {
		mask &= 0x1c;
	}
	else if (p_entry->m_pos.m_y > p_max2) {
		mask &= 0x13;
	}

	unsigned int hit = m_unk0x00[p_entry->m_node];
	mask &= hit;
	if (mask != 0) {
		const float* off = m_unk0xb4[0];
		int scale = p_entry->m_scale << 1;
		sNodeEntry* out = p_queue->m_next;
		unsigned short* child = &m_unk0x00[p_entry->m_node + 1];
		int bit = 1;
		float factor = 1.0f / (float) scale;
		for (int k = 4; k != 0; k--) {
			if (hit & bit) {
				if (mask & bit) {
					Vector* pos = &out->m_pos;
					pos->m_x = factor * off[0] + p_entry->m_pos.m_x;
					pos->m_y = factor * off[1] + p_entry->m_pos.m_y;
					out->m_scale = (unsigned short) scale;
					out->m_node = *child + p_entry->m_node;
					out = p_queue->FUN_0050a890();
				}

				child++;
			}

			off += 2;
			bit <<= 1;
		}
	}
}

#pragma inline_depth()

#endif // HULLCELLS_H
