#ifndef COLLISIONWORLD_H
#define COLLISIONWORLD_H

#include "maths.h"

class cUnk0x4d7eb0;

// Collision world object (0x4f5120 - 0x4f5480) and the placeholder classes it talks to. Every class
// here is named by address; the "collision" reading comes from the callers (bounding volumes
// 0x4fb550 / 0x4fb610, the terrain and bounding box shell strings in collision.cpp).

// ---------------------------------------------------------------------------
// Placeholders for classes decompiled elsewhere (bodies in the stubs copy)
// ---------------------------------------------------------------------------

// Node pool, 0x10 bytes. 0x5073a0 allocates p_count 0xc-byte nodes.
class cUnk0x5073a0 {
public:
	cUnk0x5073a0(int p_count); // 0x5073a0

	int m_unk0x00[4]; // 0x00
};

// Node of the cUnk0x537528 list.
struct sUnk0x537528Node {
	void* m_data;               // 0x00
	int m_unk0x04;              // 0x04
	sUnk0x537528Node* m_next;   // 0x08
};

// Sorted list (0x5072f0 - 0x507790), 0x10 bytes.
// VTABLE: LEGORACERS2 0x537528
class cUnk0x537528 {
public:
	cUnk0x537528(cUnk0x5073a0* p_pool, int p_compare); // 0x5075a0

	virtual int FUN_005075e0(void* p_item); // insert
	virtual void VTable0x04();              // 0x507670

	void FUN_00507720(void* p_item);
	int FUN_00507770(int p_node);
	int* FUN_00507780(void* p_item);

	sUnk0x537528Node* m_head; // 0x04
	cUnk0x5073a0* m_pool;     // 0x08
	int m_compare;            // 0x0c
};

// Bounding volume used for queries, 0x34 bytes (0x4fb4d0 - 0x4fb7d0).
// Also a collision body's link into the world (cUnk0x4d7eb0::m_unk0x3c).
class cUnk0x4fb4f0 {
public:
	cUnk0x4fb4f0(cUnk0x4d7eb0* p_owner);          // 0x4fb4f0
	cUnk0x4fb4f0(const sVec3* p_a, const sVec3* p_b);  // 0x4fb550 (box from two corners?)
	cUnk0x4fb4f0(const sVec3* p_centre, float p_radius); // 0x4fb610 (sphere)
	~cUnk0x4fb4f0();                                     // 0x4fb680 (jmp to 0x4fb690)

	void FUN_004fb690(); // remove
	void FUN_004fb710(); // insert
	void FUN_004fb740(int* p_flag);
	void FUN_004fb7a0();

	int m_unk0x00;      // 0x00
	int m_unk0x04;      // 0x04
	int m_unk0x08;      // 0x08 handle, -1 when not registered
	int m_unk0x0c[8];   // 0x0c
	int m_unk0x2c;      // 0x2c
	int m_unk0x30;      // 0x30
};

// Query result: m_unk0x24 is set to 1.0 before a segment query (hit fraction?).
struct sUnk0x4f53e0 {
	int m_unk0x00[9];  // 0x00
	float m_unk0x24;   // 0x24
};

// 0x24-byte grid (0x508490 - 0x508d70).
class cUnk0x508690 {
public:
	cUnk0x508690(int p_a, sVec3* p_b, float p_c, int p_d, cUnk0x5073a0* p_pool); // 0x508690

	void FUN_00508740(cUnk0x4fb4f0* p_item);
	void FUN_00508840(cUnk0x4fb4f0* p_item);
	void FUN_00508890(cUnk0x4fb4f0* p_item);
	void FUN_005088b0(class cUnk0x507d10* p_other);
	int FUN_005088f0(cUnk0x4fb4f0* p_volume, sVec3* p_start, sVec3* p_dir, sUnk0x4f53e0* p_result);

	int m_unk0x00[9]; // 0x00
};

// 0x14-byte part of cUnk0x507d10 (two of them, at 0x00 and 0x14).
class cUnk0x507ca0 {
public:
	virtual void VTable0x00();
	virtual void VTable0x04(int p_a);

	void FUN_00507ca0(int p_a);
	void FUN_005083e0(cUnk0x4fb4f0* p_item);

	int m_unk0x04[4]; // 0x04
};

// 0x70 bytes (0x507790 - 0x508490).
class cUnk0x507d10 {
public:
	cUnk0x507d10(int p_count, cUnk0x5073a0* p_pool, class cUnk0x537084* p_list); // 0x507d10

	void FUN_00508330(cUnk0x4fb4f0* p_item);
	void FUN_00507d60();
	int FUN_00507e10(cUnk0x4fb4f0* p_volume, int p_a);
	int FUN_00507e60(cUnk0x4fb4f0* p_volume, sVec3* p_start, sVec3* p_dir, sUnk0x4f53e0* p_result);

	cUnk0x507ca0 m_unk0x00; // 0x00
	cUnk0x507ca0 m_unk0x14; // 0x14
	int m_unk0x28[18];      // 0x28
};

// 0x4c70-byte object pointed to by g_unk0x679e30, created by 0x4b95e0.
struct sUnk0x679e30 {
	char m_unk0x00[0x4c00]; // 0x00
	int m_unk0x4c00;        // 0x4c00
	int m_unk0x4c04[27];    // 0x4c04
};

extern sUnk0x679e30* g_unk0x679e30;

// ---------------------------------------------------------------------------
// This unit
// ---------------------------------------------------------------------------

// The list of registered volumes. Overrides nothing, but has its own vtable.
// VTABLE: LEGORACERS2 0x537084
// SIZE 0x10
class cUnk0x537084 : public cUnk0x537528 {
public:
	cUnk0x537084(cUnk0x5073a0* p_pool);

	int FUN_004f5160(void* p_item);  // add, returns the handle (-1 on failure?)
	int FUN_004f5180(void* p_item);  // remove, returns -1
	int* FUN_004f5190(void* p_item);
	int FUN_004f51a0(void* p_item);
};

// The collision world, created by 0x4b95e0 and kept in g_unk0x679e38.
// SIZE 0x10
class cUnk0x679e38 {
public:
	cUnk0x679e38(int p_a, sVec3* p_b, float p_c, int p_poolSize, int p_d, int p_unused);

	int FUN_004f5260(cUnk0x4fb4f0* p_item);
	int FUN_004f5290(cUnk0x4fb4f0* p_item);
	void FUN_004f52d0(cUnk0x4fb4f0* p_item);
	void FUN_004f52f0(cUnk0x4fb4f0* p_item);
	void FUN_004f5330(cUnk0x4fb4f0* p_item);
	void FUN_004f5340(cUnk0x4fb4f0* p_item);
	void FUN_004f5370();
	int FUN_004f53a0(sVec3* p_centre, float p_radius, int p_a);
	int FUN_004f53e0(sVec3* p_start, sVec3* p_end, sUnk0x4f53e0* p_result);

	cUnk0x508690* m_unk0x00; // 0x00
	cUnk0x507d10* m_unk0x04; // 0x04
	cUnk0x537084* m_unk0x08; // 0x08
	cUnk0x5073a0* m_unk0x0c; // 0x0c
};

extern cUnk0x679e38* g_unk0x679e38;

#endif // COLLISIONWORLD_H
