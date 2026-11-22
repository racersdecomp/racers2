#ifndef RENDERGROUPCACHE_H
#define RENDERGROUPCACHE_H

#include "stubs.h"
#include "model.h"

// Render group caches (named after the allocation tags "Render group cache order table" /
// "Render group cache lookup table"): fixed-size pools of 16-byte entries that collect draw
// requests and hand them to the renderer (gpRenderer, 0x4bda20) when flushed. The unit starts
// at 0x4bd5d0 and runs past 0x4bd900 (cRenderGroupCacheC::VTable0x04 at 0x4bd900 and the renderer
// method 0x4bda20 are in it); this file holds the whole unit (0x4bd5d0 - 0x4becc0): the caches, the renderer's
// per-entry draw (0x4bda20) and the renderer's init / shutdown / shadow quad methods.

// SIZE 0x10
struct sRenderGroupEntry {
	void* m_unk0x00;           // 0x00
	sRenderGroupEntry* m_next; // 0x04
	void* m_unk0x08;           // 0x08
	void* m_unk0x0c;           // 0x0c
};

// Fills p_size bytes at p_dst with zero (hand-written, see 0x4bd67c).
inline void FUN_inline_ZeroMemory(void* p_dst, unsigned int p_size)
{
	__asm {
		mov edx, p_size
		mov eax, 0
		mov ecx, edx
		mov edi, p_dst
		shr ecx, 2
		jecxz zero_bytes
		rep stosd
	zero_bytes:
		mov ecx, edx
		and ecx, 3
		je zero_done
		rep stosb
	zero_done:
	}
}

// Base class; each derived class has its own vtable {add, flush} (0x5358c4, 0x5358cc, 0x5358d4,
// emitted by an earlier unit).
// SIZE 0x28
// VTABLE: LEGORACERS2 0x5358dc
class cRenderGroupCache {
public:
	// Inline: called for the first two caches of the display and expanded for the third (nested inline share).
	// Init list: the original stores the members before the vptr (K1); its vtable 0x5358dc is two _purecall slots.
	// FUNCTION: LEGORACERS2 0x4abdb0
	cRenderGroupCache() : m_lookup(0), m_order(0), m_entries(0), m_capacity(0), m_tableSize(0) {}

	virtual void VTable0x00(void* p_a, void* p_b, void* p_c, int p_key) = 0; // add
	virtual void VTable0x04() = 0;                                         // flush

	void FUN_004bd5f0(int p_tableSize, int p_capacity, int p_shift, int p_unk0x10);
	void FUN_004bd6d0();
	void FUN_004bd710();

	sRenderGroupEntry** m_lookup;  // 0x04 "lookup table", m_tableSize + 1 entries
	sRenderGroupEntry** m_order;   // 0x08 "order table", m_tableSize + 1 entries
	sRenderGroupEntry* m_entries;  // 0x0c m_capacity entries
	int m_unk0x10;                 // 0x10
	int m_shift;                   // 0x14
	int m_capacity;                // 0x18
	int m_tableSize;               // 0x1c
	int m_count;                   // 0x20 entries used
	int m_orderCount;              // 0x24 order table entries used
};

// Hashes the key (key >> m_shift) into the lookup table; flushes buckets from the last down.
// VTABLE: LEGORACERS2 0x5358d4
class cRenderGroupCacheA : public cRenderGroupCache {
public:
	void VTable0x00(void* p_a, void* p_b, void* p_c, int p_key); // 0x4bd770
	void VTable0x04();                                           // 0x4bd870
};

// Groups by key in first-use order (the order table holds the list heads, the lookup table
// points at them).
// VTABLE: LEGORACERS2 0x5358cc
class cRenderGroupCacheB : public cRenderGroupCache {
public:
	void VTable0x00(void* p_a, void* p_b, void* p_c, int p_key); // 0x4bd7c0
	void VTable0x04();                                           // 0x4bd8c0
};

// A single list (m_order[0]); the key is ignored.
// VTABLE: LEGORACERS2 0x5358c4
class cRenderGroupCacheC : public cRenderGroupCache {
public:
	void VTable0x00(void* p_a, void* p_b, void* p_c, int p_key); // 0x4bd830
	void VTable0x04();                                           // 0x4bd900, not decompiled yet
};

// An object a render group entry of type 4 or 5 calls (slots 0xc and 0x34 take the entry's last pointer).
class cRenderGroupObject {
public:
	virtual void VTable0x00() = 0;
	virtual void VTable0x04() = 0;
	virtual void VTable0x08() = 0;
	virtual void VTable0x0c(void* p_arg) = 0;
	virtual void VTable0x10() = 0;
	virtual void VTable0x14() = 0;
	virtual void VTable0x18() = 0;
	virtual void VTable0x1c() = 0;
	virtual void VTable0x20() = 0;
	virtual void VTable0x24() = 0;
	virtual void VTable0x28() = 0;
	virtual void VTable0x2c() = 0;
	virtual void VTable0x30() = 0;
	virtual void VTable0x34(void* p_arg) = 0;
};

// Growable list of 4-byte items kept by the renderer (m_unk0x4c4); the allocation tag is
// "Elements in a cSimpleList". The list starts with room for 0x10 items.
// SIZE 0x10
struct sSimpleList {
	sSimpleList() : m_data(0), m_elemSize(4), m_count(0), m_capacity(0) {}

	char* m_data;   // 0x00
	int m_elemSize; // 0x04
	int m_count;    // 0x08
	int m_capacity; // 0x0c
};

// Builds the mesh of a shadow-blob sphere (0x4be8d0), stdcall.
void __stdcall MakeSphere(cRenderGroup** p_out, short p_material, short p_texture, unsigned int p_count, float p_radius, float p_vscale);

#endif // RENDERGROUPCACHE_H
