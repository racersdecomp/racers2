#ifndef RENDERGROUPCACHE_H
#define RENDERGROUPCACHE_H

// Render group caches (named after the allocation tags "Render group cache order table" /
// "Render group cache lookup table"): fixed-size pools of 16-byte entries that collect draw
// requests and hand them to the renderer (gpRenderer, 0x4bda20) when flushed. The unit starts
// at 0x4bd5d0 and runs past 0x4bd900 (cRenderGroupCacheC::VTable0x04 at 0x4bd900 and the renderer
// method 0x4bda20 are in it); this file holds the whole unit (0x4bd5d0 - 0x4becc0): the caches, the renderer's
// per-entry draw (0x4bda20) and the renderer's init / shutdown / shadow quad methods.

// PS2 eRenderType (cRenderLink::Type).
enum eRenderType {
	tRenderTypeUnknown = -1,
	tRenderGroup = 0,
	tRenderObject = 1,
	tParticle = 2,
	tPolygon = 3,
	tEffectRenderer = 4,
	tGenericObject = 5
};

// SIZE 0x10
struct sRenderGroupEntry {
	eRenderType m_type;        // 0x00 render type (PS2 cRenderLink::Type)
	sRenderGroupEntry* m_next; // 0x04
	void* m_data;              // 0x08 PS2 pRenderData
	void* m_transform;         // 0x0c PS2 pTransformData
};

// Zero p_size bytes at p_dst: dwords with rep stosd, then the tail bytes (PS2 fmemclear, inline; hand-written).
inline void fmemclear(void* p_dst, int p_size)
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

	virtual void Add(eRenderType p_type, void* p_transform, void* p_data, int p_key) = 0; // add
	virtual void Render() = 0;                                         // flush

	void Initialise(int p_tableSize, int p_capacity, int p_shift, int p_selfFlushing);
	void Shutdown();
	void Clear();

	sRenderGroupEntry** m_lookup;  // 0x04 "lookup table", m_tableSize + 1 entries
	sRenderGroupEntry** m_order;   // 0x08 "order table", m_tableSize + 1 entries
	sRenderGroupEntry* m_entries;  // 0x0c m_capacity entries
	int m_selfFlushing;            // 0x10 PS2 cRenderCache::SelfFlushing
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
	void Add(eRenderType p_type, void* p_transform, void* p_data, int p_key); // 0x4bd770
	void Render();                                           // 0x4bd870
};

// Groups by key in first-use order (the order table holds the list heads, the lookup table
// points at them).
// VTABLE: LEGORACERS2 0x5358cc
class cRenderGroupCacheB : public cRenderGroupCache {
public:
	void Add(eRenderType p_type, void* p_transform, void* p_data, int p_key); // 0x4bd7c0
	void Render();                                           // 0x4bd8c0
};

// A single list (m_order[0]); the key is ignored.
// VTABLE: LEGORACERS2 0x5358c4
class cRenderGroupCacheC : public cRenderGroupCache {
public:
	void Add(eRenderType p_type, void* p_transform, void* p_data, int p_key); // 0x4bd830
	void Render();                                           // 0x4bd900, not decompiled yet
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

// MakeSphere (0x4be8d0) is a member of cRenderer (model.h).

#endif // RENDERGROUPCACHE_H
