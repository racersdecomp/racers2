// One compilation unit (0x5072f0 - 0x507790): pooled pointer lists. It opens with the
// compiler-generated dynamic initialiser of maths.h's DOUBLE_PI (0x5072f0 jmp -> 0x507300, this
// unit's copy at 0x6fc5b4, pi at 0x537524), so the unit includes maths.h first.
#include "maths.h"
#include "ptrlist.h"

#include "memmanager.h"

// FUNCTION: LEGORACERS2 0x507310
scNodePtr::scNodePtr()
{
	m_data = 0;
	m_next = 0;
	m_prev = 0;
}

// FUNCTION: LEGORACERS2 0x507320
void scNodePtr::InsertBefore(int p_data, scNodePtr* p_next)
{
	m_data = p_data;
	scNodePtr* prev = !p_next ? 0 : p_next->m_prev;
	m_next = p_next;
	m_prev = prev;

	if (p_next) {
		p_next->m_prev = this;
	}

	if (prev) {
		prev->m_next = this;
	}
}

// FUNCTION: LEGORACERS2 0x507350
void scNodePtr::InsertAfter(int p_data, scNodePtr* p_prev)
{
	m_data = p_data;
	scNodePtr* next = !p_prev ? 0 : p_prev->m_next;
	m_next = next;
	m_prev = p_prev;

	if (next) {
		next->m_prev = this;
	}

	if (p_prev) {
		p_prev->m_next = this;
	}
}

// FUNCTION: LEGORACERS2 0x507380
void scNodePtr::Unlink()
{
	if (m_prev) {
		m_prev->m_next = m_next;
	}

	if (m_next) {
		m_next->m_prev = m_prev;
	}
}

// FUNCTION: LEGORACERS2 0x5073a0
scNodeBuffer::scNodeBuffer(int p_capacity)
{
	m_capacity = p_capacity;
	m_nodes = new scNodePtr[p_capacity];
	Reset();
}

// FUNCTION: LEGORACERS2 0x507410
void scNodeBuffer::Reset()
{
	m_free = 0;
	m_used = 0;
}

// FUNCTION: LEGORACERS2 0x507420
scNodePtr* scNodeBuffer::New(void* p_data, scNodePtr* p_next)
{
	scNodePtr* node = m_free;

	if (node) {
		m_free = node->m_next;
	}
	else {
		if (m_used >= m_capacity) {
			return 0;
		}

		node = &m_nodes[m_used];
	}

	m_used++;
	node->InsertBefore((int) p_data, p_next);
	return node;
}

// FUNCTION: LEGORACERS2 0x507470
int scNodeBuffer::Remove(void* p_data, scNodePtr*& p_head)
{
	scNodePtr* node = Find((int) p_data, p_head);
	if (!node) {
		return 0;
	}

	if (node == p_head) {
		p_head = p_head->m_next;
	}

	return Free(node);
}

// FUNCTION: LEGORACERS2 0x5074b0
int scNodeBuffer::Free(scNodePtr*& p_node)
{
	if (p_node) {
		(p_node)->Unlink();
	}

	(p_node)->m_next = m_free;
	m_free = p_node;
	m_used--;

	if (m_used == 0) {
		m_free = 0;
	}

	p_node = 0;
	return 1;
}

// FUNCTION: LEGORACERS2 0x5074f0
int scNodeBuffer::IndexOf(scNodePtr* p_node)
{
	return p_node - m_nodes;
}

// FUNCTION: LEGORACERS2 0x507510
scNodePtr* scNodeBuffer::GetNode(int p_index)
{
	return &m_nodes[p_index];
}

// FUNCTION: LEGORACERS2 0x507520
int scNodeBuffer::GetData(int p_index)
{
	return GetNode(p_index)->m_data;
}

// FUNCTION: LEGORACERS2 0x507530
scNodePtr* scNodeBuffer::Find(int p_data, scNodePtr* p_node)
{
	for (; p_node; p_node = p_node->m_next) {
		if (p_node->m_data == p_data) {
			return p_node;
		}
	}

	return 0;
}

// FUNCTION: LEGORACERS2 0x507550
scNodePtr* scNodeBuffer::AllocAfter(int p_data, scNodePtr* p_prev)
{
	scNodePtr* node = m_free;

	if (node) {
		m_free = node->m_next;
	}
	else {
		if (m_used >= m_capacity) {
			return 0;
		}

		node = &m_nodes[m_used];
	}

	m_used++;
	node->InsertAfter(p_data, p_prev);
	return node;
}

// FUNCTION: LEGORACERS2 0x5075a0
scListPtr::scListPtr(scNodeBuffer* p_pool, tListCompare p_compare) : m_pool(p_pool), m_compare(p_compare)
{
	Init();
}

// FUNCTION: LEGORACERS2 0x5075d0
void scListPtr::Init()
{
	m_head = 0;
}

// FUNCTION: LEGORACERS2 0x5075e0
scNodePtr* scListPtr::Add(void* p_data)
{
	if (!m_compare || !m_head) {
		m_head = m_pool->New(p_data, m_head);
		return m_head;
	}

	if (m_compare(m_head->m_data, (int) p_data)) {
		m_head = m_pool->New(p_data, m_head);
		return m_head;
	}

	scNodePtr* prev = m_head;
	for (scNodePtr* node = prev->m_next; node; node = node->m_next) {
		if (m_compare(node->m_data, (int) p_data)) {
			break;
		}

		prev = node;
	}

	return m_pool->AllocAfter((int) p_data, prev);
}

// FUNCTION: LEGORACERS2 0x507670
void scListPtr::Update(scNodePtr* p_node)
{
	if (!m_compare) {
		return;
	}

	scNodePtr* next = p_node->m_next;
	if (next && m_compare(next->m_data, p_node->m_data)) {
		do {
			p_node->FUN_inline_SwapWithNext(next);

			scNodePtr* after = p_node->m_next;
			if (!after) {
				return;
			}

			after->m_prev = p_node;
			next = after;
		} while (m_compare(next->m_data, p_node->m_data));
	}
	else {
		scNodePtr* prev = p_node->m_prev;
		if (prev && m_compare(p_node->m_data, prev->m_data)) {
			do {
				p_node->FUN_inline_SwapWithPrev(prev);

				scNodePtr* before = p_node->m_prev;
				if (!before) {
					return;
				}

				before->m_next = p_node;
				prev = before;
			} while (m_compare(p_node->m_data, prev->m_data));
		}
	}
}

// FUNCTION: LEGORACERS2 0x507720
int scListPtr::Remove(int p_data)
{
	return m_pool->Remove((void*) p_data, m_head);
}

// FUNCTION: LEGORACERS2 0x507740
int scListPtr::RemoveNode(scNodePtr* p_node)
{
	if (!m_head) {
		return 0;
	}

	if (p_node == m_head) {
		m_head = m_head->m_next;
	}

	return m_pool->Free(p_node);
}

// FUNCTION: LEGORACERS2 0x507770
int scListPtr::IndexOf(scNodePtr* p_node)
{
	return m_pool->IndexOf(p_node);
}

// FUNCTION: LEGORACERS2 0x507780
int scListPtr::GetData(int p_index)
{
	return m_pool->GetData(p_index);
}

// UNVERIFIED owner: an unreferenced 0x1000-byte file-scope object. In the original it sits at 0x6fc5b8 right after
// DOUBLE_PI (0x6fc5b4) of this unit and before the next unit's DOUBLE_PI (0x6fd5b8); nothing in .text or .data refers to
// it and nothing writes it at runtime (lay9, notes/layout_rules.md 8). It could equally be the next unit's (hashed
// before its DOUBLE_PI); only the size and position are reproduced (lay11).
// UNSURE-NAME
char g_nodePoolData[0x1000];
