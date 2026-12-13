#ifndef HULLCELLS_H
#define HULLCELLS_H

#include "hullmodel.h"

// Inline forms of the triangle list and node queue helpers of the hull cell searches (units
// 0x509a70 hullcells.cpp and 0x50ad00 hullquery.cpp). They are kept out of hullmodel.h, which many
// other units include.

// One list node of scList16's pool.
struct sTriNode {
	unsigned short m_id;
	unsigned short m_next;
};

// A position in a scList16's list while ids are inserted: the node whose link is rewritten next.
// It starts at the cell itself, whose first two words are laid out like a node (the head link).
struct sTriCursor {
	sTriCursor(scList16* p_cell) { m_node = (sTriNode*) p_cell; }

	sTriNode* m_node;
};

// Header inlines of scList16 (op64: were the out-of-line definitions in hullcells.cpp).
// Sorted insert of one id, starting from the cursor (which is moved along). Returns 1 when the id
// was added.
// FUNCTION: LEGORACERS2 0x50a710
inline int scList16::FUN_0050a710(int p_id, unsigned short** p_cursor)
{
	sTriCursor* cursor = (sTriCursor*) p_cursor;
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

	sTriNode* pool = (sTriNode*) m_pool;
	sTriNode* node = &pool[cursor->m_node->m_next];
	int last;
	if (node != (sTriNode*) m_end) {
		while (1) {
			last = node->m_id;
			if (last >= p_id) {
				break;
			}

			cursor->m_node = &pool[cursor->m_node->m_next];
			pool = (sTriNode*) m_pool;
			node = &pool[node->m_next];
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

	sTriNode* cur = cursor->m_node;
	unsigned int oldNext = cur->m_next;
	cur->m_next = (unsigned short) m_unk0x0c;
	((sTriNode*) m_pool)[m_unk0x0c].m_next = (unsigned short) oldNext;
	((sTriNode*) m_pool)[m_unk0x0c].m_id = (unsigned short) p_id;
	m_unk0x0c++;
	return 1;
}

// Appends p_count ids to the empty list (the last of them takes over the old head link).
// FUNCTION: LEGORACERS2 0x50a810
inline void scList16::FUN_0050a810(const unsigned short* p_src, int p_count, unsigned short** p_cursor)
{
	sTriCursor* cursor = (sTriCursor*) p_cursor;
	unsigned int oldNext = cursor->m_node->m_next;
	cursor->m_node->m_next = (unsigned short) m_unk0x0c;
	cursor->m_node = &((sTriNode*) m_pool)[m_unk0x0c];
	const unsigned short* src = p_src;
	if (p_count > 1) {
		int remaining = p_count - 1;
		do {
			m_unk0x0c++;
			cursor->m_node->m_id = *src;
			cursor->m_node->m_next = (unsigned short) m_unk0x0c;
			cursor->m_node++;
			src++;
			remaining--;
		} while (remaining != 0);
	}
	cursor->m_node->m_id = *src;
	cursor->m_node->m_next = (unsigned short) oldNext;
	m_unk0x0c++;
}

// Sorted insert of p_count ids into the list; ids that are already in it are skipped when the list is a set
// (m_unk0x14). PS2 scList16::InsertSortedArray(const unsigned short*, int), multidef in the two AABB-tree
// intersection units = a header inline (op64: was hullcells.cpp's InsertSortedArrayBody with file-local twins of
// 0x50a810 / 0x50a710). 0x50a110 is its out-of-line copy.
// FUNCTION: LEGORACERS2 0x50a110
inline void scList16::InsertSortedArray(const unsigned short* p_items, int p_count)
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
		FUN_0050a810(p_items, p_count, (unsigned short**) &cursor);
	}
	else {
		cursor = (sTriNode*) this;
		const unsigned short* items = p_items;
		for (int remaining = p_count; remaining > 0; remaining--) {
			FUN_0050a710(*items, (unsigned short**) &cursor);
			items++;
		}
	}
}

// The search helpers (PS2: scStack members and the leaf insert, never emitted out of line there = inline). The
// original expands them in some searches and calls the out-of-line copies in others (0x509d00 calls all four).
// op66 (plan 12-13 decision 3): these replace the hand-expanded match-only twins FUN_inline_AddLeaf / Pop / Advance /
// Reset; where our inliner now expands what the original calls, the difference is an unexplained inline cut
// (tools/expected_drops/op66.tsv).
// FUNCTION: LEGORACERS2 0x50a300
inline void FUN_0050a300(unsigned short* p_items, scList16* p_cell)
{
	p_cell->InsertSortedArray(p_items + 1, *p_items);
}

// FUNCTION: LEGORACERS2 0x50a2e0
inline sNodeEntry* sNodeQueue::FUN_0050a2e0()
{
	m_head++;
	return m_cur = &m_ring[m_head & 0xff];
}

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

#endif // HULLCELLS_H
