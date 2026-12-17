#ifndef UNK679E34_H
#define UNK679E34_H

#include "collision.h"

// Tail (0x4b97f0 - 0x4b9911) of the unit that starts at 0x4b95c0 (maths.h 2 pi initialiser at
// 0x4b95c0/0x4b95d0). InitCollisionSystem (not in this file) creates the unit's three singletons
// pCollisionSystem (8 bytes, vtable 0x535fa0), pPartitioner and pCollisionManager on first use; the
// functions here are free-function wrappers around pCollisionSystem's methods (0x4f4cc0 - 0x4f5000,
// another unit). Merge this file with the unit's head when that is decompiled.

void InitCollisionSystem(); // create the singletons

// PS2 cCollisionSystem (scInterface.cpp): the static wrappers around pCollisionSystem.
class cCollisionSystem {
public:
	static cCollisionObject* Add(cCollisionShell* p_a, cAtomPhysics* p_b);
	static void DisableCollisions(cCollisionObject* p_body);
	static void EnableCollisions(cCollisionObject* p_a);
	static void Delete(cCollisionObject*& p_a);
	static void GenerateBoundingBox(cCollisionShell*& p_shell, cCollisionObject** p_a, int p_b, const Vector* p_c, const Vector* p_d);
	static cCollisionShell* FixUpPointers(cCollisionShell* p_shell);
	static int FreeMemory(cCollisionShell*& p_shell);
	static cCollisionShell* AddTerrain(cTerrain2* p_terrain);
public: // PS2-DECL block: dead-stripped in PS2 (listed in the map, no body); void return is a placeholder, UNSURE-SIG
	void IsUpToDate(cCollisionShell*); // stripped on PS2, absent from PS2 function list (unused in LR2.MAP): cCollisionSystem::IsUpToDate(cCollisionShell*)
	void NewZone(float, cAtomPhysics*); // stripped on PS2, absent from PS2 function list (unused in LR2.MAP): cCollisionSystem::NewZone(float,cAtomPhysics*)
	void DeleteZone(cCollisionObject*&); // stripped on PS2, absent from PS2 function list (unused in LR2.MAP): cCollisionSystem::DeleteZone(cCollisionObject*&)
	void UpdateZone(cCollisionObject*, const Vector&); // stripped on PS2, absent from PS2 function list (unused in LR2.MAP): cCollisionSystem::UpdateZone(cCollisionObject*,const Vector&)
	void GetBoundingRadius(cCollisionShell*); // stripped on PS2, absent from PS2 function list (unused in LR2.MAP): cCollisionSystem::GetBoundingRadius(cCollisionShell*)
	void GetBoundingSphere(cCollisionObject*, Vector&, float&); // stripped on PS2, absent from PS2 function list (unused in LR2.MAP): cCollisionSystem::GetBoundingSphere(cCollisionObject*,Vector&,float&)
	void Visualise(cCollisionObject*); // stripped on PS2, absent from PS2 function list (unused in LR2.MAP): cCollisionSystem::Visualise(cCollisionObject*)
};

// ChangeShell: ciCollisionSystem::ChangeShell (collision.h)

#endif // UNK679E34_H
