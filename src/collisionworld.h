#ifndef COLLISIONWORLD_H
#define COLLISIONWORLD_H

#include "maths.h"
#include "collisiongrid.h"

struct scPartitionerInfo;
class scPartitionerMobile;

// Collision world object (0x4f5120 - 0x4f5480). The node pool and lists (ptrlist.h), the broad
// phase (sclist32.h) and the grid and contact buffer (collisiongrid.h) are decompiled separately.

// Query result: m_unk0x24 is set to 1.0 before a segment query (hit fraction?).
struct sUnk0x4f53e0 {
	int m_unk0x00[9];  // 0x00
	float m_unk0x24;   // 0x24
};

// ---------------------------------------------------------------------------
// This unit
// ---------------------------------------------------------------------------

// The list of registered entries. Overrides nothing, but has its own vtable.
// VTABLE: LEGORACERS2 0x537084
// SIZE 0x10
class scInfoList : public scListPtr {
public:
	scInfoList(scNodeBuffer* p_pool);

	int AddInfo(scPartitionerInfo* p_item);    // add, returns the handle (-1 on failure?)
	int Remove(scPartitionerInfo* p_item);    // remove, returns -1
	scPartitionerInfo* GetInfo(int p_index);           // 0x4f5190 (PS2 name; const there)
	cCollisionObject* FUN_004f51a0(int p_index);       // PS2 GetObject(int) const (that name is a windows.h macro): GetInfo(p_index)->m_body
	cCollisionObject** BuildObjectList(int& p_count);  // PS2, unreferenced (no PC code)
	int GetObject(int) const; // PS2 (no PC body; return type assumed)
};

// The collision world, created by 0x4b95e0 and kept in pPartitioner.
// SIZE 0x10
class scPartitioner {
public:
	scPartitioner(int p_a, const Vector& p_b, float p_c, int p_poolSize, int p_d, int p_unused);

	int AddStatic(scPartitionerInfo* p_item);
	int AddMobile(scPartitionerInfo* p_item);
	int RemoveStatic(scPartitionerInfo* p_item);
	int RemoveMobile(scPartitionerInfo* p_item);
	void UpdateStatic(scPartitionerInfo* p_item);
	void UpdateMobile(scPartitionerInfo* p_item);
	void Intersect();
	int GetClosestMobiles(const Vector& p_centre, float p_radius, void* p_a);
	int RayIntersect(const Vector& p_start, const Vector& p_end, sUnk0x4f53e0& p_result);
	cCollisionObject** BuildObjectList(int& p_count); // PS2, unreferenced (no PC code)
	~scPartitioner();                                 // PS2, unreferenced (no PC code)
	void DrawPartitionInfo(cCollisionObject* p_object); // PS2 scDebug Output.cpp: debug drawing, no PC code

	scPartitionerStatic* m_unk0x00; // 0x00
	scPartitionerMobile* m_unk0x04;    // 0x04 PS2? ClosestMobiles
	scInfoList* m_unk0x08; // 0x08
	scNodeBuffer* m_unk0x0c;      // 0x0c
};

extern scPartitioner* pPartitioner;

#endif // COLLISIONWORLD_H
