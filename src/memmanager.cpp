#include "memmanager.h"

#include "stubs.h"

#include <stdlib.h>

// Free list, sorted by address.
// GLOBAL: LEGORACERS2 0x578c58
sMemBlock* g_freeHead;

// GLOBAL: LEGORACERS2 0x578c5c
sMemBlock* g_freeTail;

// GLOBAL: LEGORACERS2 0x578c64
sMemBlock* g_unk0x578c64;

// GLOBAL: LEGORACERS2 0x578c68
unsigned int g_unk0x578c68;

// Next-fit search position in the free list.
// GLOBAL: LEGORACERS2 0x578c98
sMemBlock* g_freeRover;

// GLOBAL: LEGORACERS2 0x578c9c
int cMemManager::g_unk0x578c9c;

// GLOBAL: LEGORACERS2 0x578ca0
cMemManager* g_memManager;

// FUNCTION: LEGORACERS2 0x4a3ed0
cMemManager* cMemManager::GetInstance()
{
	if (!g_memManager) {
		// GLOBAL: LEGORACERS2 0x578c70
		static cMemManager s_memManager;
		g_memManager = &s_memManager;
	}

	return g_memManager;
}

// 0x4a3f20: compiler-generated destructor thunk for s_memManager, registered with atexit.

// FUNCTION: LEGORACERS2 0x4a3f30
void cMemManager::Enter()
{
	if (m_busy == 1) {
		FUN_004ab2a0("Thread overlap, make this wait till its ok");
	}

	m_busy = 1;
}

// FUNCTION: LEGORACERS2 0x4a3f60
void cMemManager::Leave()
{
	if (m_busy == 0) {
		FUN_004ab2a0("Exiting function without entering???");
	}

	m_busy = 0;
}

// FUNCTION: LEGORACERS2 0x4a3f80
cMemManager::cMemManager()
{
	m_unk0x0c = 0;
	m_busy = 0;
	m_useCrt = 0;
	g_freeRover = NULL;

	unsigned int size = FUN_0049a760()->VTable0x4c();

	m_heap = NULL;
	sMemBlock* mem;
	do {
		mem = (sMemBlock*) FUN_004e7b90(size, 16);
		m_heap = mem;
		if (!mem) {
			size -= 0x2000;
		}
	} while (!mem);

	g_unk0x578c64 = mem;
	g_unk0x578c68 = size;
	m_heapSize = size;
	m_heapStart = m_heap;
	m_numFreeBlocks = 1;
	m_heapEnd = (char*) m_heap + size;
	InitBlock(m_heap, m_heapEnd, size);

	sMemBlock* block = m_heap;
	g_freeHead = block;
	g_freeTail = block;
	g_freeRover = block;
	block->m_next = NULL;
	block->m_prev = NULL;
	m_freeUnits = block->m_size;

	void* test = AllocBlock(size - 0x810, 1);
	if (test) {
		FreeBlock(test);
		g_unk0x578c9c = 1;
	}
}

// FUNCTION: LEGORACERS2 0x4a4040
void cMemManager::FUN_004a4040()
{
	m_unk0x0c = 1;
}

// FUNCTION: LEGORACERS2 0x4a4050
void* cMemManager::Alloc(size_t p_size, const char* p_tag)
{
	if (m_useCrt) {
		return malloc(p_size);
	}

	Enter();

	size_t size = (p_size + 15) & ~15;
	void* ptr = AllocBlock(size, 1);

	if (FUN_0049a760()->VTable0x14()) {
		if (!ptr) {
			FUN_004ab2a0("Out of memory");
		}
	}

	if (!ptr) {
		FUN_004ab3b0("Out of memory mallocing:%d bytes", size);
	}

	Leave();
	return ptr;
}

// FUNCTION: LEGORACERS2 0x4a40d0
void* cMemManager::FUN_004a40d0(size_t p_size, const char* p_tag)
{
	if (m_useCrt) {
		return malloc(p_size);
	}

	Enter();

	size_t size = (p_size + 15) & ~15;
	void* ptr = AllocBlock(size, 0);

	if (FUN_0049a760()->VTable0x14()) {
		if (!ptr) {
			FUN_004ab2a0("Out of memory");
		}
	}

	if (!ptr) {
		FUN_004ab3b0("Out of memory mallocing:%d bytes", size);
	}

	Leave();
	return ptr;
}

// FUNCTION: LEGORACERS2 0x4a4150
void cMemManager::Free(void* p_ptr)
{
	if (m_useCrt) {
		free(p_ptr);
		return;
	}

	Enter();
	FreeBlock(p_ptr);
	Leave();
}

// FUNCTION: LEGORACERS2 0x4a4190
void* operator new(size_t p_size)
{
	return cMemManager::GetInstance()->Alloc(p_size, "Memory for New");
}

// FUNCTION: LEGORACERS2 0x4a41b0
void operator delete(void* p_ptr)
{
	cMemManager::GetInstance()->Free(p_ptr);
}

// FUNCTION: LEGORACERS2 0x4a41d0
void* cMemManager::AllocBlock(unsigned int p_size, int p_front)
{
	unsigned int units = ((p_size + 15) >> 4) + 1;
	sMemBlock* block;

	if (p_front) {
		block = FindNextFit(&g_freeRover, units);
	}
	else {
		block = FindFromEnd(&g_freeTail, units);
	}

	if (!block) {
		return NULL;
	}

	unsigned int blockSize = block->m_size;
	unsigned int remain = blockSize - units;

	if (remain <= 1) {
		// Use the whole block.
		if (p_front) {
			g_freeRover = g_freeRover->m_next;
			if (!g_freeRover) {
				g_freeRover = g_freeHead;
			}
		}
		else {
			UpdateRover();
		}

		if (block->m_prev) {
			block->m_prev->m_next = block->m_next;
		}
		else {
			g_freeHead = block->m_next;
		}

		if (block->m_next) {
			block->m_next->m_prev = block->m_prev;
		}
		else {
			g_freeTail = block->m_prev;
		}

		block->m_next = NULL;
		block->m_prev = NULL;

		if (block == g_freeRover) {
			UpdateRover();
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
			g_freeHead = block;
		}
		else {
			block->m_prev->m_next = block;
		}

		if (block->m_next) {
			block->m_next->m_prev = block;
		}
		else {
			g_freeTail = block;
		}

		g_freeRover = block;
		g_freeRover = g_freeRover->m_next;
		if (!g_freeRover) {
			g_freeRover = g_freeHead;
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
void cMemManager::FreeBlock(void* p_ptr)
{
	sMemBlock* block = (sMemBlock*) p_ptr - 1;
	sMemBlock* prev = g_freeHead;
	sMemBlock* next = prev->m_next;
	sMemBlock** link = &g_freeHead;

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
			g_freeTail = block;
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
				g_freeTail = prev;
				UpdateRover();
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
				g_freeTail = prev;
				UpdateRover();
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
			g_freeTail = block;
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
			g_freeTail = block;
		}

		block->m_size += prev->m_size;
		m_numFreeBlocks--;
	}

	UpdateRover();
}

// FUNCTION: LEGORACERS2 0x4a4480
void cMemManager::UpdateRover()
{
	sMemBlock* block = g_freeHead;
	sMemBlock* last;

	do {
		if (block->m_next) {
			if (g_freeRover >= block && g_freeRover < block->m_next) {
				g_freeRover = block;
				return;
			}
		}
		else if (block >= g_freeRover) {
			g_freeRover = block;
			return;
		}

		last = block;
		block = block->m_next;
	} while (block);

	g_freeRover = last;
}

// FUNCTION: LEGORACERS2 0x4a44c0
sMemBlock* cMemManager::FindNextFit(sMemBlock** p_start, unsigned int p_units)
{
	sMemBlock* block = *p_start;

	do {
		if (block->m_size < p_units) {
			block = block->m_next;
			if (!block) {
				block = g_freeHead;
			}
		}
		else {
			return block;
		}
	} while (block != *p_start);

	return NULL;
}

// FUNCTION: LEGORACERS2 0x4a44f0
sMemBlock* cMemManager::FindFromEnd(sMemBlock** p_start, unsigned int p_units)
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
void cMemManager::InitBlock(sMemBlock* p_block, void* p_end, unsigned int p_size)
{
	p_block->m_size = p_size >> 4;
	p_block->m_next = NULL;
	p_block->m_prev = NULL;
}

// Walks the heap forwards and backwards twice, touching every byte. The original body tested
// each byte with both arms advancing the pointer: that keeps the pointer increments in the
// counted loops (a plain p++ is folded to a closed form), and the test itself is merged away.
// FUNCTION: LEGORACERS2 0x4a4530
int cMemManager::FUN_004a4530()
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
