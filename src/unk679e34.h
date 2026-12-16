#ifndef UNK679E34_H
#define UNK679E34_H

#include "collision.h"

// Tail (0x4b97f0 - 0x4b9911) of the unit that starts at 0x4b95c0 (maths.h 2 pi initialiser at
// 0x4b95c0/0x4b95d0). InitCollisionSystem (not in this file) creates the unit's three singletons
// pCollisionSystem (8 bytes, vtable 0x535fa0), pPartitioner and pCollisionManager on first use; the
// functions here are free-function wrappers around pCollisionSystem's methods (0x4f4cc0 - 0x4f5000,
// another unit). Merge this file with the unit's head when that is decompiled.

void InitCollisionSystem(); // create the singletons

cUnk0x4fa8f0* FUN_004b97f0(cUnk0x4fa8f0* p_buffer);
// PS2 cCollisionSystem (scInterface.cpp): the static wrappers around pCollisionSystem.
class cCollisionSystem {
public:
	static cCollisionObject* Add(cCollisionShell* p_a, cAtomPhysics* p_b);
	static void DisableCollisions(cCollisionObject* p_body);
	static void EnableCollisions(cCollisionObject* p_a);
	static void Delete(cCollisionObject*& p_a);
	static void GenerateBoundingBox(cCollisionShell*& p_shell, cCollisionObject** p_a, int p_b, const Vector* p_c, const Vector* p_d);
public: // PS2-DECL block: PS2 method names; return types unknown (void placeholder), all UNSURE-SIG
	void FixUpPointers(cCollisionShell*); // PS2-DECL: cCollisionSystem::FixUpPointers(cCollisionShell*)
	void FreeMemory(cCollisionShell*&); // PS2-DECL: cCollisionSystem::FreeMemory(cCollisionShell*&)
	void AddTerrain(cTerrain2*); // PS2-DECL: cCollisionSystem::AddTerrain(cTerrain2*)
	void IsUpToDate(cCollisionShell*); // PS2-DECL: cCollisionSystem::IsUpToDate(cCollisionShell*)
	void NewZone(float, cAtomPhysics*); // PS2-DECL: cCollisionSystem::NewZone(float,cAtomPhysics*)
	void DeleteZone(cCollisionObject*&); // PS2-DECL: cCollisionSystem::DeleteZone(cCollisionObject*&)
	void UpdateZone(cCollisionObject*, const Vector&); // PS2-DECL: cCollisionSystem::UpdateZone(cCollisionObject*,const Vector&)
	void GetBoundingRadius(cCollisionShell*); // PS2-DECL: cCollisionSystem::GetBoundingRadius(cCollisionShell*)
	void GetBoundingSphere(cCollisionObject*, Vector&, float&); // PS2-DECL: cCollisionSystem::GetBoundingSphere(cCollisionObject*,Vector&,float&)
	void Visualise(cCollisionObject*); // PS2-DECL: cCollisionSystem::Visualise(cCollisionObject*)
};

int FUN_004b9890(cUnk0x4fa8f0** p_buffer);
cUnk0x4fa8f0* FUN_004b98b0(cTerrain2* p_terrain); // PS2 cCollisionSystem::AddTerrain(cTerrain2*)
// ChangeShell: ciCollisionSystem::ChangeShell (collision.h)

#endif // UNK679E34_H
