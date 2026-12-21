#ifndef COLLISIONWORLD_H
#define COLLISIONWORLD_H

#include "Engine/Core/maths.h"
#include "Engine/Collision/scPartitionerStatic.h"

struct scPartitionerInfo;
class scPartitionerMobile;

// The collision world. The node pool and lists are in scPartitionerList.h, the broad phase in scPartitionerMobile.h, the grid and
// contact buffer in scPartitionerStatic.h.

// The list of registered entries. It overrides nothing but has its own vtable.
// VTABLE: LEGORACERS2 0x537084
// SIZE 0x10
class scInfoList : public scListPtr {
public:
	scInfoList(scNodeBuffer* p_pool);

	int AddInfo(scPartitionerInfo* p_item);    // add, returns the handle (-1 on failure)
	int Remove(scPartitionerInfo* p_item);    // remove, returns -1
	scPartitionerInfo* GetInfo(int p_index);           // entry at an index
	cCollisionObject* GetCollisionObject(int p_index); // PS2 GetObject(int) const, renamed: windows.h defines GetObject as a macro
	cCollisionObject** BuildObjectList(int& p_count);  // PS2, dead-stripped; STAND-IN body (op304)
	int GetObject(int) const; // PS2 (no PC body; return type assumed)
};

// The collision world, kept in pPartitioner. It owns the static grid, the mobile broad phase, the list of all
// entries and the node pool they share.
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
	int RayIntersect(const Vector& p_start, const Vector& p_end, cCollisionInfo& p_result);
	cCollisionObject** BuildObjectList(int& p_count); // PS2, dead-stripped; STAND-IN body (op304)
	~scPartitioner();                                 // PS2, unreferenced (no PC code)
	void DrawPartitionInfo(cCollisionObject* p_object); // PS2 scDebug Output.cpp: debug drawing, no PC code

	scPartitionerStatic* m_pStatic;   // 0x00 static entries. UNSURE-NAME
	scPartitionerMobile* m_pMobile;   // 0x04 moving entries. UNSURE-NAME
	scInfoList* m_pInfoList;          // 0x08 every registered entry. UNSURE-NAME
	scNodeBuffer* m_pNodeBuffer;      // 0x0c node pool. UNSURE-NAME
};

extern scPartitioner* pPartitioner;

#endif // COLLISIONWORLD_H
