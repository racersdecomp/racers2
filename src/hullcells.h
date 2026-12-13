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

// match-only: 0x50a300 as the searches (0x50a470, 0x50a8b0, 0x50b090) expand it: the original's
// inliner expanded 0x50a300 there and the two list helpers inside it stayed calls of 0x50a810 /
// 0x50a710 (nested share). Our build would expand everything, so the cut is written by hand.
inline void FUN_inline_AddLeaf(unsigned short* p_items, scList16* p_cell)
{
	int count = *p_items;
	unsigned short* items = p_items + 1;
	if (p_cell->m_unk0x0c + count > p_cell->m_unk0x10) {
		count = p_cell->m_unk0x10 - p_cell->m_unk0x0c;
		if (count <= 0) {
			return;
		}
	}

	if (count == 0) {
		return;
	}

	unsigned short* cursor;
	if (p_cell->m_unk0x0c == 0) {
		p_cell->FUN_0050a810(items, count, (unsigned short**) &sTriCursor(p_cell));
	}
	else {
		cursor = (unsigned short*) p_cell;
		for (; count > 0; count--) {
			p_cell->FUN_0050a710(*items, &cursor);
			items++;
		}
	}
}

// match-only: 0x50a2e0 / 0x50a890 where the original expands them (the loops of 0x50a470,
// 0x50a8b0, 0x50b090, and 0x50a280); elsewhere it calls the out-of-line copies.
inline sNodeEntry* FUN_inline_Pop(sNodeQueue* p_queue)
{
	p_queue->m_head++;
	return p_queue->m_cur = &p_queue->m_ring[p_queue->m_head & 0xff];
}

inline sNodeEntry* FUN_inline_Advance(sNodeQueue* p_queue)
{
	p_queue->m_tail++;
	return p_queue->m_next = &p_queue->m_ring[p_queue->m_tail & 0xff];
}

// match-only: 0x50a280 (reset the queue and push the root entry) as the searches expand it: the
// advance inside it stayed a call of 0x50a890 there (nested share), which keeps the m_next store.
inline void FUN_inline_Reset(sNodeQueue* p_queue, float p_a, float p_b, float p_c)
{
	p_queue->m_tail = 0;
	p_queue->m_head = 0;
	p_queue->m_unk0x1010 = 0;
	p_queue->m_next = p_queue->m_ring;
	p_queue->m_cur = p_queue->m_ring;
	sNodeEntry* e = p_queue->m_next;
	e->m_node = 0;
	e->m_pos.m_x = p_a;
	e->m_pos.m_y = p_b;
	e->m_pos.m_z = p_c;
	e->m_scale = 1;
	p_queue->FUN_0050a890();
}

#endif // HULLCELLS_H
