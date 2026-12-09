#include "speedconv.h"
#include "maths.h"
#include "anmcache.h"

#include "file.h"
#include "memmanager.h"

#include <string.h>

// Compilation unit 0x4f63a0 - 0x4f6820. 0x4f63a0 (jmp thunk) / 0x4f63b0: compiler-generated
// dynamic initialiser of this unit's copy of DOUBLE_PI (0x6e4e94), from maths.h. Not annotated.

// GLOBAL: LEGORACERS2 0x6e4e98
int cAnimHandler::m_ActiveHandlers;

// GLOBAL: LEGORACERS2 0x6e4e9c
cAnimHandler* cAnimHandler::m_pHandler;

// FUNCTION: LEGORACERS2 0x4f63c0
cAnimHandler* cAnimHandler::GetHandler()
{
	if (!cAnimHandler::m_ActiveHandlers) {
		cAnimHandler::m_pHandler = new cAnimHandler();
		cAnimHandler::m_ActiveHandlers++;
		return cAnimHandler::m_pHandler;
	}

	cAnimHandler::m_ActiveHandlers++;
	return cAnimHandler::m_pHandler;
}

// FUNCTION: LEGORACERS2 0x4f6410
void cAnimHandler::FreeHandler()
{
	if (--cAnimHandler::m_ActiveHandlers == 0) {
		delete cAnimHandler::m_pHandler;
	}
}

// FUNCTION: LEGORACERS2 0x4f6440
cAnimHandler::cAnimHandler()
{
	m_count = 0;
	for (int i = 0; i < 0x80; i++) {
		m_entries[i].m_used = 0;
		m_entries[i].m_refCount = 0;
	}
}

// FUNCTION: LEGORACERS2 0x4f6490
cAnimHandler::~cAnimHandler()
{
	for (int i = 0x80; i > 0; i--) {
		if (m_entries[i - 1].m_used && m_entries[i - 1].m_refCount) {
			FreeAnim(i - 1);
		}
	}
}

// FUNCTION: LEGORACERS2 0x4f64d0
int cAnimHandler::SetupAnimation(const char* p_path, const String24* p_name, int p_load)
{
	int i;
	sAnmEntry* entry = m_entries;
	for (i = 0; i < 0x80; i++, entry++) {
		if (entry->m_used && !strcmp(p_path, entry->m_path) && p_name->FUN_inline_Equals(&entry->m_name)) {
			if (p_load) {
				ActivateAnim(i);
			}
			return i;
		}
	}

	entry = m_entries;
	for (i = 0; i < 0x80; i++, entry++) {
		if (!entry->m_used) {
			goto found;
		}
	}

	return -1;

found:
	entry->m_name = *p_name;
	strcpy(entry->m_path, p_path);
	entry->m_used = 1;
	entry->m_refCount = 0;

	if (p_load) {
		ActivateAnim(i);
	}

	m_count++;
	return i;
}

// FUNCTION: LEGORACERS2 0x4f6610
void cAnimHandler::ActivateAnim(int p_index)
{
	sAnmEntry* entry = &m_entries[p_index];
	if (entry->m_refCount) {
		entry->m_refCount++;
		return;
	}

	entry->m_refCount = 1;

	char fileName[0x100];
	strcpy(fileName, entry->m_path);
	strcpy(fileName + strlen(fileName), entry->m_name.m_name);
	strcpy(fileName + strlen(fileName), ".bsa");

	cFile file(fileName, 0, 0);
	int size = file.FUN_004a22c0();

	sAnmHeader* header = (sAnmHeader*) cMemorySystem::GetMemorySys()->GetMemoryHigh(0x20, "ANM Header");
	entry->m_data = cMemorySystem::GetMemorySys()->GetMemory(size - 0x20, "ANM Body");
	file.FUN_004a2290(header, 0x20, 1);
	file.FUN_004a2290(entry->m_data, size - 0x20, 1);

	entry->m_unk0x12c = header->m_unk0x10;
	entry->m_unk0x124 = header->m_unk0x12;
	int tracks = header->m_unk0x18;
	entry->m_unk0x128 = tracks;
	float rate = header->m_unk0x14;
	entry->m_unk0x138 = rate;
	float unk0x1c = header->m_unk0x1c;
	entry->m_unk0x140 = unk0x1c;
	entry->m_unk0x130 = (float) entry->m_unk0x12c;
	entry->m_unk0x134 = entry->m_unk0x128 * 16 + 0x18;
	entry->m_unk0x13c = 1.0f / entry->m_unk0x138;
	entry->m_unk0x144 = entry->m_unk0x13c * entry->m_unk0x130;

	cMemorySystem::GetMemorySys()->Free(header);
}

// FUNCTION: LEGORACERS2 0x4f67e0
void cAnimHandler::FreeAnim(int p_index)
{
	sAnmEntry* entry = &m_entries[p_index];
	if (--entry->m_refCount == 0) {
		cMemorySystem* mm = cMemorySystem::GetMemorySys();
		mm->Free(entry->m_data);
	}
}
