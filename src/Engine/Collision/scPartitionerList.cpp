// One compilation unit (0x5072f0 - 0x507790): pooled pointer lists. It opens with the
// compiler-generated dynamic initialiser of maths.h's TWOPI (0x5072f0 jmp -> 0x507300, this
// unit's copy at 0x6fc5b4, pi at 0x537524), so the unit includes maths.h first.
#include "Engine/Core/maths.h"
#include "Engine/Collision/scPartitionerList.h"

#include "Engine/Core/Memory.h"

// FUNCTION: LEGORACERS2 0x507310
scNodePtr::scNodePtr()
{
	m_Data = 0;
	m_pNext = 0;
	m_pPrev = 0;
}

// FUNCTION: LEGORACERS2 0x507320
void scNodePtr::InsertBefore(int p_data, scNodePtr* p_next)
{
	m_Data = p_data;
	scNodePtr* prev = !p_next ? 0 : p_next->m_pPrev;
	m_pNext = p_next;
	m_pPrev = prev;

	if (p_next) {
		p_next->m_pPrev = this;
	}

	if (prev) {
		prev->m_pNext = this;
	}
}

// FUNCTION: LEGORACERS2 0x507350
void scNodePtr::InsertAfter(int p_data, scNodePtr* p_prev)
{
	m_Data = p_data;
	scNodePtr* next = !p_prev ? 0 : p_prev->m_pNext;
	m_pNext = next;
	m_pPrev = p_prev;

	if (next) {
		next->m_pPrev = this;
	}

	if (p_prev) {
		p_prev->m_pNext = this;
	}
}

// FUNCTION: LEGORACERS2 0x507380
void scNodePtr::Unlink()
{
	if (m_pPrev) {
		m_pPrev->m_pNext = m_pNext;
	}

	if (m_pNext) {
		m_pNext->m_pPrev = m_pPrev;
	}
}

// FUNCTION: LEGORACERS2 0x5073a0
scNodeBuffer::scNodeBuffer(int p_capacity)
{
	m_Capacity = p_capacity;
	m_pNodes = new scNodePtr[p_capacity];
	Reset();
}

// STAND-IN (op304): PS2 scNodePtr::Delete is dead-stripped there and uncalled here, so /OPT:REF discards it.
// Name and parameters are PS2's, the body is a reconstruction. Its place agrees with the order of PS2's list of
// unreferenced symbols; within that it is fitted to the ICF fold survivors, which is not evidence
// (notes/layout_rules.md section 12).
// Size evidence: none.
void scNodePtr::Delete()
{
	Unlink();
	m_Data = 0;
	m_pPrev = 0;
	m_pNext = 0;
}

// STAND-IN (op304): PS2 scNodeBuffer::GetTag is dead-stripped there and uncalled here, so /OPT:REF discards it.
// Name and parameters are PS2's, the body is a reconstruction. Its place agrees with the order of PS2's list of
// unreferenced symbols; within that it is fitted to the ICF fold survivors, which is not evidence
// (notes/layout_rules.md section 12).
// Size evidence: none.
int scNodeBuffer::GetTag(scNodePtr* p_node) const
{
	return p_node - m_pNodes;
}

// FUNCTION: LEGORACERS2 0x507410
void scNodeBuffer::Reset()
{
	m_pFree = 0;
	m_Used = 0;
}

// FUNCTION: LEGORACERS2 0x507420
scNodePtr* scNodeBuffer::New(void* p_data, scNodePtr* p_next)
{
	scNodePtr* node = m_pFree;

	if (node) {
		m_pFree = node->m_pNext;
	}
	else {
		if (m_Used >= m_Capacity) {
			return 0;
		}

		node = &m_pNodes[m_Used];
	}

	m_Used++;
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
		p_head = p_head->m_pNext;
	}

	return Free(node);
}

// FUNCTION: LEGORACERS2 0x5074b0
int scNodeBuffer::Free(scNodePtr*& p_node)
{
	if (p_node) {
		(p_node)->Unlink();
	}

	(p_node)->m_pNext = m_pFree;
	m_pFree = p_node;
	m_Used--;

	if (m_Used == 0) {
		m_pFree = 0;
	}

	p_node = 0;
	return 1;
}

// FUNCTION: LEGORACERS2 0x5074f0
int scNodeBuffer::IndexOf(scNodePtr* p_node)
{
	return p_node - m_pNodes;
}

// FUNCTION: LEGORACERS2 0x507510
scNodePtr* scNodeBuffer::GetNode(int p_index)
{
	return &m_pNodes[p_index];
}

// STAND-IN (op304): PS2 scNodeBuffer::GetItem is dead-stripped there and uncalled here, so /OPT:REF discards it.
// Name and parameters are PS2's, the body is a reconstruction. Its place agrees with the order of PS2's list of
// unreferenced symbols; within that it is fitted to the ICF fold survivors, which is not evidence
// (notes/layout_rules.md section 12).
// Size evidence: none.
int scNodeBuffer::GetItem(int p_index) const
{
	if (p_index < 0 || p_index >= m_Capacity) {
		return 0;
	}

	return m_pNodes[p_index].m_Data;
}

// FUNCTION: LEGORACERS2 0x507520
int scNodeBuffer::GetData(int p_index)
{
	return GetNode(p_index)->m_Data;
}

// STAND-IN (op304): PS2 scNodeBuffer::CheckValidNode is dead-stripped there and uncalled here, so /OPT:REF discards it.
// Name and parameters are PS2's, the body is a reconstruction. Its place agrees with the order of PS2's list of
// unreferenced symbols; within that it is fitted to the ICF fold survivors, which is not evidence
// (notes/layout_rules.md section 12).
// Size evidence: none.
int scNodeBuffer::CheckValidNode(scNodePtr* p_node) const
{
	if (p_node < m_pNodes || p_node >= m_pNodes + m_Capacity) {
		return 0;
	}

	return !CheckDeletedNode(p_node);
}

// FUNCTION: LEGORACERS2 0x507530
scNodePtr* scNodeBuffer::Find(int p_data, scNodePtr* p_node)
{
	for (; p_node; p_node = p_node->m_pNext) {
		if (p_node->m_Data == p_data) {
			return p_node;
		}
	}

	return 0;
}

// FUNCTION: LEGORACERS2 0x507550
scNodePtr* scNodeBuffer::AllocAfter(int p_data, scNodePtr* p_prev)
{
	scNodePtr* node = m_pFree;

	if (node) {
		m_pFree = node->m_pNext;
	}
	else {
		if (m_Used >= m_Capacity) {
			return 0;
		}

		node = &m_pNodes[m_Used];
	}

	m_Used++;
	node->InsertAfter(p_data, p_prev);
	return node;
}

// STAND-IN (op304): PS2 scNodeBuffer::CheckDeletedNode is dead-stripped there and uncalled here, so /OPT:REF discards it.
// Name and parameters are PS2's, the body is a reconstruction. Its place agrees with the order of PS2's list of
// unreferenced symbols; within that it is fitted to the ICF fold survivors, which is not evidence
// (notes/layout_rules.md section 12).
// Size evidence: none.
int scNodeBuffer::CheckDeletedNode(scNodePtr* p_node) const
{
	for (scNodePtr* node = m_pFree; node; node = node->m_pNext) {
		if (node == p_node) {
			return 1;
		}
	}

	return 0;
}

// FUNCTION: LEGORACERS2 0x5075a0
scListPtr::scListPtr(scNodeBuffer* p_pool, tListCompare p_compare) : m_pPool(p_pool), m_Compare(p_compare)
{
	Init();
}

// FUNCTION: LEGORACERS2 0x5075d0 FOLDED
void scListPtr::Init()
{
	m_pHead = 0;
}

// FUNCTION: LEGORACERS2 0x5075e0
scNodePtr* scListPtr::Add(void* p_data)
{
	if (!m_Compare || !m_pHead) {
		m_pHead = m_pPool->New(p_data, m_pHead);
		return m_pHead;
	}

	if (m_Compare(m_pHead->m_Data, (int) p_data)) {
		m_pHead = m_pPool->New(p_data, m_pHead);
		return m_pHead;
	}

	scNodePtr* prev = m_pHead;
	for (scNodePtr* node = prev->m_pNext; node; node = node->m_pNext) {
		if (m_Compare(node->m_Data, (int) p_data)) {
			break;
		}

		prev = node;
	}

	return m_pPool->AllocAfter((int) p_data, prev);
}

// FUNCTION: LEGORACERS2 0x507670
void scListPtr::Update(scNodePtr* p_node)
{
	if (!m_Compare) {
		return;
	}

	scNodePtr* next = p_node->m_pNext;
	if (next && m_Compare(next->m_Data, p_node->m_Data)) {
		do {
			p_node->FUN_inline_SwapWithNext(next);

			scNodePtr* after = p_node->m_pNext;
			if (!after) {
				return;
			}

			after->m_pPrev = p_node;
			next = after;
		} while (m_Compare(next->m_Data, p_node->m_Data));
	}
	else {
		scNodePtr* prev = p_node->m_pPrev;
		if (prev && m_Compare(p_node->m_Data, prev->m_Data)) {
			do {
				p_node->FUN_inline_SwapWithPrev(prev);

				scNodePtr* before = p_node->m_pPrev;
				if (!before) {
					return;
				}

				before->m_pNext = p_node;
				prev = before;
			} while (m_Compare(p_node->m_Data, prev->m_Data));
		}
	}
}

// STAND-IN (op304): PS2 scNodeBuffer::NewAfter is dead-stripped there and uncalled here, so /OPT:REF discards it.
// Name and parameters are PS2's, the body is a reconstruction. Its place agrees with the order of PS2's list of
// unreferenced symbols; within that it is fitted to the ICF fold survivors, which is not evidence
// (notes/layout_rules.md section 12).
// Size evidence: none.
void scNodeBuffer::NewAfter(void* p_data, scNodePtr* p_prev)
{
	scNodePtr* node = m_pFree;
	if (!node) {
		return;
	}

	m_pFree = node->m_pNext;
	node->InsertAfter((int) p_data, p_prev);
	m_Used++;
}

// FUNCTION: LEGORACERS2 0x507720
int scListPtr::Remove(int p_data)
{
	return m_pPool->Remove((void*) p_data, m_pHead);
}

// STAND-IN (op304): PS2 scListPtr::BuildPointerList is dead-stripped there and uncalled here, so /OPT:REF discards it.
// Name and parameters are PS2's, the body is a reconstruction. Its place agrees with the order of PS2's list of
// unreferenced symbols; within that it is fitted to the ICF fold survivors, which is not evidence
// (notes/layout_rules.md section 12).
// Size evidence: none. PS2's body owns one literal of unknown use that this one lacks.
int* scListPtr::BuildPointerList(int& p_count) const
{
	scNodePtr* node;
	p_count = 0;
	for (node = m_pHead; node; node = node->m_pNext) {
		p_count++;
	}

	if (!p_count) {
		return 0;
	}

	int* list = new int[p_count];
	int i = 0;
	for (node = m_pHead; node; node = node->m_pNext) {
		list[i++] = node->m_Data;
	}

	return list;
}

// FUNCTION: LEGORACERS2 0x507740
int scListPtr::RemoveNode(scNodePtr* p_node)
{
	if (!m_pHead) {
		return 0;
	}

	if (p_node == m_pHead) {
		m_pHead = m_pHead->m_pNext;
	}

	return m_pPool->Free(p_node);
}

// STAND-IN (op304): PS2 scListPtr::GetNode is dead-stripped there and uncalled here, so /OPT:REF discards it.
// Name and parameters are PS2's, the body is a reconstruction. Its place agrees with the order of PS2's list of
// unreferenced symbols; within that it is fitted to the ICF fold survivors, which is not evidence
// (notes/layout_rules.md section 12).
// Size evidence: none.
scNodePtr* scListPtr::GetNode(int p_index) const
{
	scNodePtr* node = m_pHead;
	while (node && p_index > 0) {
		node = node->m_pNext;
		p_index--;
	}

	return node;
}

// FUNCTION: LEGORACERS2 0x507770
int scListPtr::IndexOf(scNodePtr* p_node)
{
	return m_pPool->IndexOf(p_node);
}

// FUNCTION: LEGORACERS2 0x507780
int scListPtr::GetData(int p_index)
{
	return m_pPool->GetData(p_index);
}

// UNVERIFIED owner: an unreferenced 0x1000-byte file-scope object. In the original it sits at 0x6fc5b8 right after
// TWOPI (0x6fc5b4) of this unit and before the next unit's TWOPI (0x6fd5b8); nothing in .text or .data refers to
// it and nothing writes it at runtime. It could equally be the next unit's (hashed
// before its TWOPI); only the size and position are reproduced.
// UNSURE-NAME
char g_nodePoolData[0x1000];
