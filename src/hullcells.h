#ifndef HULLCELLS_H
#define HULLCELLS_H

#include "hullmodel.h"

// Inline forms of the triangle list and node queue helpers of the hull cell searches (units
// 0x509a70 hullcells.cpp and 0x50ad00 hullquery.cpp). They are kept out of hullmodel.h, which many
// other units include.

// One list node of sTriCell's pool.
struct sTriNode {
	unsigned short m_id;
	unsigned short m_next;
};

// A position in a sTriCell's list while ids are inserted: the node whose link is rewritten next.
// It starts at the cell itself, whose first two words are laid out like a node (the head link).
struct sTriCursor {
	sTriCursor(sTriCell* p_cell) { m_node = (sTriNode*) p_cell; }

	sTriNode* m_node;
};

// Sorted insert of one id, starting from the cursor (which is moved along). Returns 1 when the id
// was added. The original expands this in 0x50a110 / 0x50a300; out of line it is 0x50a710.
inline int FUN_inline_Insert(sTriCell* p_cell, int p_id, sTriCursor* p_cursor)
{
	if (p_cell->m_unk0x0c == 0) {
		if (p_cell->m_unk0x10 <= 0) {
			return 0;
		}
		unsigned short oldFirst = p_cell->m_first;
		p_cell->m_first = (unsigned short) p_cell->m_unk0x0c;
		((sTriNode*) p_cell->m_pool)->m_next = oldFirst;
		((sTriNode*) p_cell->m_pool)[p_cell->m_unk0x0c].m_id = (unsigned short) p_id;
		p_cell->m_unk0x0c++;
		return 1;
	}

	sTriNode* pool = (sTriNode*) p_cell->m_pool;
	sTriNode* node = &pool[p_cursor->m_node->m_next];
	int last;
	if (node == (sTriNode*) p_cell->m_end) {
		last = p_id;
	} else {
		do {
			last = node->m_id;
			if (p_id <= last) {
				break;
			}
			p_cursor->m_node = &pool[p_cursor->m_node->m_next];
			pool = (sTriNode*) p_cell->m_pool;
			node = &pool[node->m_next];
		} while (node != (sTriNode*) p_cell->m_end);
	}

	if (last == p_id && p_cell->m_unk0x14) {
		return 0;
	}
	if (p_cell->m_unk0x0c < p_cell->m_unk0x10) {
		sTriNode* cur = p_cursor->m_node;
		unsigned short oldNext = cur->m_next;
		cur->m_next = (unsigned short) p_cell->m_unk0x0c;
		((sTriNode*) p_cell->m_pool)[p_cell->m_unk0x0c].m_next = oldNext;
		((sTriNode*) p_cell->m_pool)[p_cell->m_unk0x0c].m_id = (unsigned short) p_id;
		p_cell->m_unk0x0c++;
		return 1;
	}
	return 0;
}

// Appends p_count ids to the empty list (the last of them takes over the old head link); out of
// line it is 0x50a810.
inline void FUN_inline_Append(sTriCell* p_cell, unsigned short* p_src, int p_count, sTriCursor* p_cursor)
{
	unsigned short oldNext = p_cursor->m_node->m_next;
	p_cursor->m_node->m_next = (unsigned short) p_cell->m_unk0x0c;
	p_cursor->m_node = &((sTriNode*) p_cell->m_pool)[p_cell->m_unk0x0c];
	unsigned short* src = p_src;
	if (p_count > 1) {
		int k = p_count - 1;
		do {
			src++;
			p_cell->m_unk0x0c++;
			p_cursor->m_node->m_id = src[-1];
			p_cursor->m_node->m_next = (unsigned short) p_cell->m_unk0x0c;
			p_cursor->m_node++;
			k--;
		} while (k != 0);
	}
	p_cursor->m_node->m_id = *src;
	p_cursor->m_node->m_next = oldNext;
	p_cell->m_unk0x0c++;
}

// match-only: 0x50a300 as the searches (0x50a470, 0x50a8b0, 0x50b090) expand it: the original's
// inliner expanded 0x50a300 there and the two list helpers inside it stayed calls of 0x50a810 /
// 0x50a710 (nested share). Our build would expand everything, so the cut is written by hand.
inline void FUN_inline_AddLeaf(unsigned short* p_items, sTriCell* p_cell)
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

	if (p_cell->m_unk0x0c == 0) {
		p_cell->FUN_0050a810(items, count, (unsigned short**) &sTriCursor(p_cell));
	}
	else {
		sTriCursor cursor(p_cell);
		for (; count > 0; count--) {
			p_cell->FUN_0050a710(*items, (unsigned short**) &cursor);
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

inline void FUN_inline_Advance(sNodeQueue* p_queue)
{
	p_queue->m_tail++;
	p_queue->m_next = &p_queue->m_ring[p_queue->m_tail & 0xff];
}

#endif // HULLCELLS_H
