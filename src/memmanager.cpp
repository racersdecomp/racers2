#include "memmanager.h"
#include "platform.h"
#include "app.h"
#include "maths.h"
#include "debug.h"

#include <stdlib.h>

// Free list, sorted by address.
// GLOBAL: LEGORACERS2 0x578c58
sMemBlock* gpHeaders;

// GLOBAL: LEGORACERS2 0x578c5c
sMemBlock* gpHighHeaders;

// UNSURE-NAME
// GLOBAL: LEGORACERS2 0x578c64
sMemBlock* g_lastAllocatedBlock;

// GLOBAL: LEGORACERS2 0x578c68
unsigned int g_memoryHighWater;

// Next-fit search position in the free list.
// GLOBAL: LEGORACERS2 0x578c98
sMemBlock* gpCurr;

// GLOBAL: LEGORACERS2 0x578c9c
int cMemorySystem::MemorySystemOK;

// GLOBAL: LEGORACERS2 0x578ca0
cMemorySystem* g_memManager;

// FUNCTION: LEGORACERS2 0x4a3ed0
cMemorySystem* cMemorySystem::GetMemorySys()
{
	if (!g_memManager) {
		static cMemorySystem MemSys;
		g_memManager = &MemSys;
	}

	return g_memManager;
}

// 0x4a3f20: compiler-generated destructor thunk for MemSys, registered with atexit.

// FUNCTION: LEGORACERS2 0x4a3f30
void cMemorySystem::EnterFunction()
{
	if (m_busy == 1) {
		Fatal("Thread overlap, make this wait till its ok");
	}

	m_busy = 1;
}

// FUNCTION: LEGORACERS2 0x4a3f60
void cMemorySystem::ExitFunction()
{
	if (m_busy == 0) {
		Fatal("Exiting function without entering???");
	}

	m_busy = 0;
}

// FUNCTION: LEGORACERS2 0x4a3f80
cMemorySystem::cMemorySystem()
{
	m_engineShutDown = 0;
	m_busy = 0;
	m_useCrt = 0;
	gpCurr = NULL;

	unsigned int size = cApplication::GetApp()->memGetHeapSize();

	m_heap = NULL;
	sMemBlock* mem;
	do {
		mem = (sMemBlock*) AllocAligned(size, 16);
		m_heap = mem;
		if (!mem) {
			size -= 0x2000;
		}
	} while (!mem);

	g_lastAllocatedBlock = mem;
	g_memoryHighWater = size;
	m_heapSize = size;
	m_heapStart = m_heap;
	m_numFreeBlocks = 1;
	m_heapEnd = (char*) m_heap + size;
	InitBlock(m_heap, m_heapEnd, size);

	sMemBlock* block = m_heap;
	gpHeaders = block;
	gpHighHeaders = block;
	gpCurr = block;
	block->m_next = NULL;
	block->m_prev = NULL;
	m_freeUnits = block->m_size;

	void* test = InternalMalloc(size - 0x810, 1);
	if (test) {
		InternalFree(test);
		MemorySystemOK = 1;
	}
}

// FUNCTION: LEGORACERS2 0x4a4040
void cMemorySystem::SetEngineShutDown()
{
	m_engineShutDown = 1;
}

// FUNCTION: LEGORACERS2 0x4a4050
void* cMemorySystem::GetMemory(size_t p_size, char* p_tag)
{
	if (m_useCrt) {
		return malloc(p_size);
	}

	EnterFunction();

	size_t size = (p_size + 15) & ~15;
	void* ptr = InternalMalloc(size, 1);

	if (cApplication::GetApp()->IsEditor()) {
		if (!ptr) {
			Fatal("Out of memory");
		}
	}

	if (!ptr) {
		MyPrintf("Out of memory mallocing:%d bytes", size);
	}

	ExitFunction();
	return ptr;
}

// FUNCTION: LEGORACERS2 0x4a40d0
void* cMemorySystem::GetMemoryHigh(size_t p_size, char* p_tag)
{
	if (m_useCrt) {
		return malloc(p_size);
	}

	EnterFunction();

	size_t size = (p_size + 15) & ~15;
	void* ptr = InternalMalloc(size, 0);

	if (cApplication::GetApp()->IsEditor()) {
		if (!ptr) {
			Fatal("Out of memory");
		}
	}

	if (!ptr) {
		MyPrintf("Out of memory mallocing:%d bytes", size);
	}

	ExitFunction();
	return ptr;
}

// FUNCTION: LEGORACERS2 0x4a4150
void cMemorySystem::FreeMemory(void* p_ptr)
{
	if (m_useCrt) {
		free(p_ptr);
		return;
	}

	EnterFunction();
	InternalFree(p_ptr);
	ExitFunction();
}

// FUNCTION: LEGORACERS2 0x4a4190
void* operator new(size_t p_size)
{
	return cMemorySystem::GetMemorySys()->GetMemory(p_size, "Memory for New");
}

// FUNCTION: LEGORACERS2 0x4a41b0
void operator delete(void* p_ptr)
{
	cMemorySystem::GetMemorySys()->FreeMemory(p_ptr);
}

// FUNCTION: LEGORACERS2 0x4a41d0
void* cMemorySystem::InternalMalloc(unsigned int p_size, unsigned int p_front)
{
	unsigned int units = ((p_size + 15) >> 4) + 1;
	sMemBlock* block;

	if (p_front) {
		block = FindBestBlock(&gpCurr, units);
	}
	else {
		block = FindFromEnd(&gpHighHeaders, units);
	}

	if (!block) {
		return NULL;
	}

	unsigned int blockSize = block->m_size;
	unsigned int remain = blockSize - units;

	if (remain <= 1) {
		// Use the whole block.
		if (p_front) {
			gpCurr = gpCurr->m_next;
			if (!gpCurr) {
				gpCurr = gpHeaders;
			}
		}
		else {
			InternalFixgpCurr();
		}

		if (block->m_prev) {
			block->m_prev->m_next = block->m_next;
		}
		else {
			gpHeaders = block->m_next;
		}

		if (block->m_next) {
			block->m_next->m_prev = block->m_prev;
		}
		else {
			gpHighHeaders = block->m_prev;
		}

		block->m_next = NULL;
		block->m_prev = NULL;

		if (block == gpCurr) {
			InternalFixgpCurr();
		}

		m_numFreeBlocks--;
		m_freeUnits -= blockSize;
		return block + 1;
	}

	sMemBlock* alloc;

	if (p_front) {
		// Take the front of the block, the rest stays in the free list.
		alloc = block;
		block += units;
		block->m_size = alloc->m_size - units;
		block->m_next = alloc->m_next;
		block->m_prev = alloc->m_prev;
		alloc->m_size = units;
		alloc->m_next = NULL;
		alloc->m_prev = NULL;

		if (!block->m_prev) {
			gpHeaders = block;
		}
		else {
			block->m_prev->m_next = block;
		}

		if (block->m_next) {
			block->m_next->m_prev = block;
		}
		else {
			gpHighHeaders = block;
		}

		gpCurr = block;
		gpCurr = gpCurr->m_next;
		if (!gpCurr) {
			gpCurr = gpHeaders;
		}
	}
	else {
		// Take the end of the block.
		alloc = block + remain;
		block->m_size = remain;
		alloc->m_size = units;
		alloc->m_next = NULL;
		alloc->m_prev = NULL;
	}

	m_freeUnits -= units;
	return alloc + 1;
}

// FUNCTION: LEGORACERS2 0x4a4350
void cMemorySystem::InternalFree(void* p_ptr)
{
	sMemBlock* block = (sMemBlock*) p_ptr - 1;
	sMemBlock* prev = gpHeaders;
	sMemBlock* next = prev->m_next;
	sMemBlock** link = &gpHeaders;

	m_freeUnits += block->m_size;

	while (1) {
		if (block >= next && next) {
			link = &prev->m_next;
			prev = prev->m_next;
			next = prev->m_next;
		}
		else {
			break;
		}
	}

	if (block > prev) {
		block->m_prev = prev;
		block->m_next = next;
		prev->m_next = block;

		if (next) {
			next->m_prev = block;
		}
		else {
			gpHighHeaders = block;
		}
	}
	else {
		block->m_prev = prev->m_prev;
		block->m_next = prev;
		*link = block;
		prev->m_prev = block;
	}

	m_numFreeBlocks++;

	sMemBlock* prevEnd = prev + prev->m_size;
	sMemBlock* blockEnd = block + block->m_size;

	if (prevEnd == block) {
		if (blockEnd == next) {
			prev->m_next = next->m_next;
			if (next->m_next) {
				next->m_next->m_prev = prev;
			}

			prev->m_size += next->m_size + block->m_size;
			m_numFreeBlocks -= 2;
			if (!prev->m_next) {
				gpHighHeaders = prev;
				InternalFixgpCurr();
				return;
			}
		}
		else {
			prev->m_next = block->m_next;
			if (block->m_next) {
				block->m_next->m_prev = prev;
			}

			prev->m_size += block->m_size;
			m_numFreeBlocks--;
			if (!prev->m_next) {
				gpHighHeaders = prev;
				InternalFixgpCurr();
				return;
			}
		}
	}
	else if (blockEnd == next) {
		block->m_next = next->m_next;
		if (next->m_next) {
			next->m_next->m_prev = block;
		}
		else {
			gpHighHeaders = block;
		}

		block->m_size += next->m_size;
		m_numFreeBlocks--;
	}
	else if (blockEnd == prev) {
		block->m_next = prev->m_next;
		if (prev->m_next) {
			prev->m_next->m_prev = block;
		}
		else {
			gpHighHeaders = block;
		}

		block->m_size += prev->m_size;
		m_numFreeBlocks--;
	}

	InternalFixgpCurr();
}

// FUNCTION: LEGORACERS2 0x4a4480
void cMemorySystem::InternalFixgpCurr()
{
	sMemBlock* block = gpHeaders;
	sMemBlock* last;

	do {
		if (block->m_next) {
			if (gpCurr >= block && gpCurr < block->m_next) {
				gpCurr = block;
				return;
			}
		}
		else if (block >= gpCurr) {
			gpCurr = block;
			return;
		}

		last = block;
		block = block->m_next;
	} while (block);

	gpCurr = last;
}

// FUNCTION: LEGORACERS2 0x4a44c0
sMemBlock* cMemorySystem::FindBestBlock(sMemBlock** p_start, unsigned int p_units)
{
	sMemBlock* block = *p_start;

	do {
		if (block->m_size < p_units) {
			block = block->m_next;
			if (!block) {
				block = gpHeaders;
			}
		}
		else {
			return block;
		}
	} while (block != *p_start);

	return NULL;
}

// FUNCTION: LEGORACERS2 0x4a44f0
sMemBlock* cMemorySystem::FindFromEnd(sMemBlock** p_start, unsigned int p_units)
{
	sMemBlock* block = *p_start;

	do {
		if (block->m_size < p_units) {
			block = block->m_prev;
		}
		else {
			break;
		}
	} while (block);

	return block;
}

// FUNCTION: LEGORACERS2 0x4a4510
void cMemorySystem::InitBlock(sMemBlock* p_block, void* p_end, unsigned int p_size)
{
	p_block->m_size = p_size >> 4;
	p_block->m_next = NULL;
	p_block->m_prev = NULL;
}

// Walks the heap forwards and backwards twice, touching every byte. The original body tested
// each byte with both arms advancing the pointer: that keeps the pointer increments in the
// counted loops (a plain p++ is folded to a closed form), and the test itself is merged away.
// FUNCTION: LEGORACERS2 0x4a4530
int cMemorySystem::FreeSpaceRemaining()
{
	char* p;

	for (int pass = 0; pass < 2; pass++) {
		p = (char*) m_heap + 1;
		for (unsigned int i = 1; i < m_heapSize; i++) {
			if (*p) {
				p++;
			}
			else {
				p++;
			}
		}

		p = m_heapEnd - 1;
		for (unsigned int j = 1; j < m_heapSize; j++) {
			if (*p) {
				p--;
			}
			else {
				p--;
			}
		}
	}

	return (int) p;
}

// Makes this list a copy of p_other with storage of its own. Nothing calls it, so the link drops the
// code; its allocation tag stays in this unit's pooled strings.
void cSimpleList::CopyElements(const cSimpleList& p_other)
{
	cMemorySystem* mm = cMemorySystem::GetMemorySys();
	if (m_data != 0) {
		mm->FreeMemory(m_data);
	}

	m_elemSize = p_other.m_elemSize;
	m_count = p_other.m_count;
	m_capacity = p_other.m_capacity;
	m_data = (char*) mm->GetMemory(m_elemSize * m_capacity, "Elements in a cSimpleList");

	int bytes = m_elemSize * m_count;
	for (int i = 0; i < bytes; i++) {
		m_data[i] = p_other.m_data[i];
	}
}
