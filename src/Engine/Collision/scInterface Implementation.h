#ifndef COLLISION_H
#define COLLISION_H

#include "Engine/Collision/scInterface.h"
#include "Engine/Collision/scPartitioner.h"
#include "Engine/Collision/scShell.h"

class cAtomPhysics;

// ---------------------------------------------------------------------------
// Placeholders for classes decompiled elsewhere (bodies in the stubs copy)
// ---------------------------------------------------------------------------

// cCollisionObject (collision body), cCollisionShell (collision model) and scOBox (oriented box):
// scShell.h.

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

	cCollisionObject* ChangeShell(cCollisionObject* p_out, cCollisionShell* p_value); // 0x4b9900 (scInterface.cpp); ignores this
	int FUN_004047a0(cCollisionObject* p_object); // shared "return 0" function in the game code
	void Interfer(cCollisionObject* p_object); // PS2, unreferenced (no PC code)
	void VisualiseInternal(cCollisionObject* p_object); // PS2, unreferenced (no PC code)
};

extern ciCollisionSystem* pCollisionSystem;

#endif // COLLISION_H
