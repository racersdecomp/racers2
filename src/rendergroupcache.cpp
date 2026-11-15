#include "rendergroupcache.h"

#include "memmanager.h"
#include "model.h"

// The unit starts with the maths.h 2 pi initialiser (0x4bd5d0/0x4bd5e0, g_twoPi at 0x67a3cc).

// FUNCTION: LEGORACERS2 0x4bd5f0
void cRenderGroupCache::FUN_004bd5f0(int p_tableSize, int p_capacity, int p_shift, int p_unk0x10)
{
	m_capacity = p_capacity;
	m_tableSize = p_tableSize;
	m_shift = p_shift;
	m_unk0x10 = p_unk0x10;
	m_entries = new sRenderGroupEntry[p_capacity];

	cMemManager* mm = cMemManager::GetInstance();
	m_order = (sRenderGroupEntry**) mm->Alloc((m_tableSize + 1) * 4, "Render group cache order table");
	mm = cMemManager::GetInstance();
	m_lookup = (sRenderGroupEntry**) mm->Alloc((m_tableSize + 1) * 4, "Render group cache lookup table");

	FUN_inline_ZeroMemory(m_order, (m_tableSize + 1) * 4);
	FUN_inline_ZeroMemory(m_lookup, (m_tableSize + 1) * 4);

	m_count = 1;
	FUN_004bd710();
}

// FUNCTION: LEGORACERS2 0x4bd6d0
void cRenderGroupCache::FUN_004bd6d0()
{
	cMemManager* mm = cMemManager::GetInstance();
	mm->Free(m_lookup);
	mm = cMemManager::GetInstance();
	mm->Free(m_order);
	delete m_entries;
}

// FUNCTION: LEGORACERS2 0x4bd710
void cRenderGroupCache::FUN_004bd710()
{
	if (m_count > 0) {
		FUN_inline_ZeroMemory(m_lookup, m_tableSize * 4);
		m_count = 0;
		m_orderCount = 0;
		m_order[0] = 0;
	}
}

// FUNCTION: LEGORACERS2 0x4bd770
void cRenderGroupCacheA::VTable0x00(void* p_a, void* p_b, void* p_c, int p_key)
{
	sRenderGroupEntry* entry = &m_entries[m_count];
	m_count++;
	sRenderGroupEntry** bucket = &m_lookup[p_key >> m_shift];
	entry->m_unk0x00 = p_a;
	entry->m_next = *bucket;
	entry->m_unk0x08 = p_c;
	entry->m_unk0x0c = p_b;
	*bucket = entry;
}

// FUNCTION: LEGORACERS2 0x4bd7c0
void cRenderGroupCacheB::VTable0x00(void* p_a, void* p_b, void* p_c, int p_key)
{
	if (m_count >= m_capacity) {
		VTable0x04();
	}

	sRenderGroupEntry* entry = &m_entries[m_count];
	m_count++;
	sRenderGroupEntry*** bucket = (sRenderGroupEntry***) &m_lookup[p_key + 1];
	sRenderGroupEntry** head = *bucket;
	if (head == 0) {
		head = &m_order[m_orderCount];
		m_orderCount++;
		head[1] = 0;
		*bucket = head;
	}

	entry->m_unk0x00 = p_a;
	entry->m_next = *head;
	entry->m_unk0x08 = p_c;
	entry->m_unk0x0c = p_b;
	*head = entry;
}

// FUNCTION: LEGORACERS2 0x4bd830
void cRenderGroupCacheC::VTable0x00(void* p_a, void* p_b, void* p_c, int p_key)
{
	sRenderGroupEntry* entry = &m_entries[m_count];
	m_count++;
	entry->m_unk0x00 = p_a;
	entry->m_next = m_order[0];
	entry->m_unk0x08 = p_c;
	entry->m_unk0x0c = p_b;
	m_order[0] = entry;
}

// FUNCTION: LEGORACERS2 0x4bd870
void cRenderGroupCacheA::VTable0x04()
{
	sRenderGroupEntry** bucket = &m_lookup[m_tableSize - 1];
	if (m_count > 0) {
		for (; bucket >= m_lookup; bucket--) {
			for (sRenderGroupEntry* entry = *bucket; entry; entry = entry->m_next) {
				((cUnk0x549dfcRenderGroupView*) g_unk0x549dfc)->FUN_004bda20(entry);
			}
		}
	}
}

// FUNCTION: LEGORACERS2 0x4bd8c0
void cRenderGroupCacheB::VTable0x04()
{
	sRenderGroupEntry** head = m_order;
	if (m_count > 0) {
		for (sRenderGroupEntry* entry = *head; entry; entry = *++head) {
			do {
				((cUnk0x549dfcRenderGroupView*) g_unk0x549dfc)->FUN_004bda20(entry);
				entry = entry->m_next;
			} while (entry);
		}

		FUN_004bd710();
	}
}

// Create a material from compact parameters (see sMaterialInfo::FUN_004c11e0); returns its id.
// FUNCTION: LEGORACERS2 0x4be050
int cUnk0x549dfcView::FUN_004be050(sMaterialParams* p_params, int p_shared)
{
	sMaterialInfo desc;
	desc.FUN_004c11e0(*p_params);
	return FUN_004c0770(&desc, p_shared);
}
