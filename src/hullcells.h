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
