#ifndef ANMCACHE_H
#define ANMCACHE_H

#include "name.h"

// Reference-counted cache of loaded .bsa animation files ("ANIMBIN") (0x4f63a0 - 0x4f6820).
// One shared instance (g_unk0x6e4e9c, reference count g_unk0x6e4e98), acquired by the animation
// master at 0x4c5230 and released at 0x4c52e0. The class name is a guess.

// First 0x20 bytes of a .bsa file.
struct sAnmHeader {
	int m_unk0x00[4];   // 0x00 "ANIMBIN" magic and version?
	short m_unk0x10;    // 0x10 frame count?
	short m_unk0x12;    // 0x12
	float m_unk0x14;    // 0x14 frame rate?
	int m_unk0x18;      // 0x18 track count?
	float m_unk0x1c;    // 0x1c
};

// SIZE 0x148
struct sAnmEntry {
	char m_path[0x100];  // 0x000 directory
	sName24 m_name;      // 0x100 file name without the ".bsa"
	int m_used;          // 0x118
	int m_refCount;      // 0x11c
	void* m_data;        // 0x120 everything after the header
	int m_unk0x124;      // 0x124 header 0x12
	int m_unk0x128;      // 0x128 header 0x18
	int m_unk0x12c;      // 0x12c header 0x10
	float m_unk0x130;    // 0x130 (float) m_unk0x12c
	int m_unk0x134;      // 0x134 m_unk0x128 * 16 + 0x18
	float m_unk0x138;    // 0x138 header 0x14
	float m_unk0x13c;    // 0x13c 1 / m_unk0x138
	float m_unk0x140;    // 0x140 header 0x1c
	float m_unk0x144;    // 0x144 m_unk0x13c * m_unk0x130
};

// SIZE 0xa404
class cAnmCache {
public:
	cAnmCache();
	~cAnmCache();

	static cAnmCache* FUN_004f63c0(); // acquire the shared instance
	static void FUN_004f6410();       // release it

	int FUN_004f64d0(const char* p_path, const sName24* p_name, int p_load); // find or add, returns the index or -1
	void FUN_004f6610(int p_index);   // add a reference, loading the file on the first one
	void FUN_004f67e0(int p_index);   // drop a reference, freeing the data on the last one

	int m_count;                // 0x000
	sAnmEntry m_entries[0x80];  // 0x004
};

#endif // ANMCACHE_H
