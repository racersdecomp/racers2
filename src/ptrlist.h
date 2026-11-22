#ifndef PTRLIST_H
#define PTRLIST_H

// Doubly linked list of pointers whose nodes come from a fixed pool (0x5072f0 - 0x507790).
// Names are guesses: the unit references no strings. Used by the collision code
// (sclist32.cpp, collisiongrid.cpp and the unit at 0x4f5120).

// SIZE 0x0c
struct sListNode {
	sListNode();                                          // 0x507310
	void InsertBefore(int p_data, sListNode* p_next);   // 0x507320
	void InsertAfter(int p_data, sListNode* p_prev);    // 0x507350
	void Unlink();                                        // 0x507380

	// Swap places with the neighbour; the second fix-up writes the wrong node (original bug).
	void FUN_inline_SwapWithNext(sListNode* p_next)
	{
		p_next->m_prev = m_prev;
		m_next = p_next->m_next;
		p_next->m_next = this;
		m_prev = p_next;

		if (m_prev) {
			m_prev->m_next = p_next;
		}
	}

	void FUN_inline_SwapWithPrev(sListNode* p_prev)
	{
		m_prev = p_prev->m_prev;
		p_prev->m_next = m_next;
		p_prev->m_prev = this;
		m_next = p_prev;

		if (m_next) {
			m_next->m_prev = p_prev;
		}
	}

	int m_data;         // 0x00 the payload, usually a pointer
	sListNode* m_prev;  // 0x04
	sListNode* m_next;  // 0x08
};

// Fixed pool of list nodes with a free list.
// SIZE 0x10
class cListPool {
public:
	cListPool(int p_capacity);                                      // 0x5073a0
	void Reset();                                                   // 0x507410
	sListNode* AllocBefore(int p_data, sListNode* p_next);        // 0x507420
	int Remove(int p_data, sListNode** p_head);                   // 0x507470
	int Free(sListNode** p_node);                                   // 0x5074b0
	int IndexOf(sListNode* p_node);                                 // 0x5074f0
	sListNode* GetNode(int p_index);                                // 0x507510
	int GetData(int p_index);                                     // 0x507520
	sListNode* Find(int p_data, sListNode* p_node);               // 0x507530
	sListNode* AllocAfter(int p_data, sListNode* p_prev);         // 0x507550

	sListNode* m_nodes;  // 0x00
	sListNode* m_free;   // 0x04
	int m_used;          // 0x08
	int m_capacity;      // 0x0c
};

// Returns non-zero when p_b belongs before p_a.
typedef int (*tListCompare)(int p_a, int p_b);

// List head; kept sorted when it has a compare function.
// SIZE 0x10
// VTABLE: LEGORACERS2 0x537528
class scListPtr {
public:
	scListPtr(cListPool* p_pool, tListCompare p_compare); // 0x5075a0
	void Init();                                         // 0x5075d0
	virtual sListNode* Insert(int p_data);             // 0x5075e0
	virtual void Resort(sListNode* p_node);              // 0x507670
	int Remove(int p_data);                            // 0x507720
	int RemoveNode(sListNode* p_node);                   // 0x507740
	int IndexOf(sListNode* p_node);                      // 0x507770
	int GetData(int p_index);                          // 0x507780

	sListNode* m_head;       // 0x04
	cListPool* m_pool;       // 0x08
	tListCompare m_compare;  // 0x0c
};

#endif // PTRLIST_H
