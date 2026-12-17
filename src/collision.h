#ifndef COLLISION_H
#define COLLISION_H

#include "collisionworld.h"
#include "collisionbody.h"

class cAtomPhysics;

// ---------------------------------------------------------------------------
// Placeholders for classes decompiled elsewhere (bodies in the stubs copy)
// ---------------------------------------------------------------------------

// cCollisionObject (collision body), cCollisionShell (collision model) and scOBox (oriented box):
// collisionbody.h.

// ---------------------------------------------------------------------------
// The collision interface (PS2 cCollisionSystem, scInterface.cpp: the same destructor + seven pure slots). One
// 8-byte instance of the implementation ciCollisionSystem, created by InitCollisionSystem (0x4b95e0) and kept in
// pCollisionSystem. The static members are the game's entry points; they forward to pCollisionSystem
// (0x4b97f0 - 0x4b98d0, unk679e34.cpp).
// ---------------------------------------------------------------------------

// VTABLE: LEGORACERS2 0x535fc0
// SIZE 0x08
class cCollisionSystem {
public:
	virtual ~cCollisionSystem() {} // 0x4b96d0 (scalar deleting destructor)
	virtual int FindCollision(cCollisionInfo*& p_out) = 0;
	virtual int GetClosestMobiles(const Vector& p_centre, float p_radius, void* p_a) = 0;
	virtual int RayIntersect(const Vector& p_start, const Vector& p_end, cCollisionInfo& p_result) = 0;
	virtual void UpdatePosition(cCollisionObject* p_body, const Vector& p_pos, const Matrix& p_rot, int p_c) = 0;
	virtual void UpdateBox(cCollisionObject* p_body, int p_index, const Vector& p_pos, const Quaternion& p_rot) = 0;
	virtual void ClearAll() = 0;
	virtual float RestObject(cCollisionObject* p_object, const Vector& p_dir, float p_epsilon) = 0;

	static cCollisionObject* Add(cCollisionShell* p_a, cAtomPhysics* p_b);
	static void DisableCollisions(cCollisionObject* p_body);
	static void EnableCollisions(cCollisionObject* p_a);
	static void Delete(cCollisionObject*& p_a);
	static void GenerateBoundingBox(cCollisionShell*& p_shell, cCollisionObject** p_a, int p_b, const Vector* p_c, const Vector* p_d);
	static cCollisionShell* FixUpPointers(cCollisionShell* p_shell);
	static int FreeMemory(cCollisionShell*& p_shell);
	static cCollisionShell* AddTerrain(cTerrain2* p_terrain);

	int m_unk0x04; // 0x04

public: // PS2-DECL block: dead-stripped in PS2 (listed in the map, no body); void return is a placeholder, UNSURE-SIG
	void IsUpToDate(cCollisionShell*); // stripped on PS2, absent from PS2 function list (unused in LR2.MAP): cCollisionSystem::IsUpToDate(cCollisionShell*)
	void NewZone(float, cAtomPhysics*); // stripped on PS2, absent from PS2 function list (unused in LR2.MAP): cCollisionSystem::NewZone(float,cAtomPhysics*)
	void DeleteZone(cCollisionObject*&); // stripped on PS2, absent from PS2 function list (unused in LR2.MAP): cCollisionSystem::DeleteZone(cCollisionObject*&)
	void UpdateZone(cCollisionObject*, const Vector&); // stripped on PS2, absent from PS2 function list (unused in LR2.MAP): cCollisionSystem::UpdateZone(cCollisionObject*,const Vector&)
	void GetBoundingRadius(cCollisionShell*); // stripped on PS2, absent from PS2 function list (unused in LR2.MAP): cCollisionSystem::GetBoundingRadius(cCollisionShell*)
	void GetBoundingSphere(cCollisionObject*, Vector&, float&); // stripped on PS2, absent from PS2 function list (unused in LR2.MAP): cCollisionSystem::GetBoundingSphere(cCollisionObject*,Vector&,float&)
	void Visualise(cCollisionObject*); // stripped on PS2, absent from PS2 function list (unused in LR2.MAP): cCollisionSystem::Visualise(cCollisionObject*)
};

// VTABLE: LEGORACERS2 0x535fa0
// SIZE 0x08
class ciCollisionSystem : public cCollisionSystem {
public:
	void ClearAll();
	void UpdateBox(cCollisionObject* p_body, int p_index, const Vector& p_pos, const Quaternion& p_rot);
	void UpdatePosition(cCollisionObject* p_body, const Vector& p_pos, const Matrix& p_rot, int p_c);
	cCollisionShell* FixUpPointersInternal(cCollisionShell* p_buffer);
	cCollisionObject* AddInternal(cCollisionShell* p_model, cAtomPhysics* p_owner);
	cCollisionShell* AddTerrainInternal(cTerrain2* p_source);                // "Creating a new terrain."
	int DeleteInternal(cCollisionObject*& p_body);                  // delete
	void DisableObjectInternal(cCollisionObject* p_body);
	void EnableObjectInternal(cCollisionObject* p_body);
	int FreeMemoryInternal(cCollisionShell*& p_buffer);                // free
	int FindCollision(cCollisionInfo*& p_out);
	int GetClosestMobiles(const Vector& p_centre, float p_radius, void* p_a);
	int RayIntersect(const Vector& p_start, const Vector& p_end, cCollisionInfo& p_result);
	float RestObject(cCollisionObject* p_object, const Vector& p_dir, float p_epsilon);
	void GenerateBoundingBoxInternal(cCollisionShell*& p_shell, cCollisionObject** p_a, int p_b, const Vector* p_c, const Vector* p_d); // "Creating a new Bounding box shell."

	cCollisionObject* ChangeShell(cCollisionObject* p_out, cCollisionShell* p_value); // 0x4b9900 (unk679e34.cpp); ignores this
	int FUN_004047a0(cCollisionObject* p_object); // shared "return 0" function in the game code
	void Interfer(cCollisionObject* p_object); // PS2, unreferenced (no PC code) (hdr28)
	void VisualiseInternal(cCollisionObject* p_object); // PS2, unreferenced (no PC code) (hdr28)
};

extern ciCollisionSystem* pCollisionSystem;

#endif // COLLISION_H
