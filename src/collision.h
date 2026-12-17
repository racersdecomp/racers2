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

// Data handed to the list walk in ciCollisionSystem::VTable0x18.
struct sUnk0x4f4c50 {
	cCollisionObject* m_body; // 0x00
};

// Object whose position (at 0x04) is moved by ciCollisionSystem::VTable0x1c.
struct sUnk0x4f4eb0 {
	int m_unk0x00; // 0x00
	Vector m_pos;   // 0x04
};

// ---------------------------------------------------------------------------
// The collision interface. One 8-byte instance, created by 0x4b95e0 and kept in pCollisionSystem
// (objectlist.cpp's pCollisionSystem->VTable0x18() is slot 6 here). The wrappers at 0x4b97f0 -
// 0x4b98d0 (unk679e34.cpp) call the non-virtual methods.
// ---------------------------------------------------------------------------

// VTABLE: LEGORACERS2 0x535fc0
// SIZE 0x08
class cUnk0x535fc0 {
public:
	virtual ~cUnk0x535fc0() {} // 0x4b96d0 (scalar deleting destructor)
	virtual int FindCollision(cCollisionInfo*& p_out) = 0; // PS2 FindCollision(cCollisionInfo*&)
	virtual int GetClosestMobiles(const Vector& p_centre, float p_radius, void* p_a) = 0;
	virtual int RayIntersect(const Vector& p_start, const Vector& p_end, cCollisionInfo& p_result) = 0;
	virtual void UpdatePosition(cCollisionObject* p_body, const Vector& p_pos, const Matrix& p_rot, int p_c) = 0;
	virtual void UpdateBox(cCollisionObject* p_body, int p_index, const Vector& p_pos, const Quaternion& p_rot) = 0;
	virtual void ClearAll() = 0;
	virtual float RestObject(sUnk0x4f4eb0* p_object, const Vector& p_dir, float p_epsilon) = 0;

	int m_unk0x04; // 0x04
};

// VTABLE: LEGORACERS2 0x535fa0
// SIZE 0x08
class ciCollisionSystem : public cUnk0x535fc0 {
public:
	void ClearAll();
	void UpdateBox(cCollisionObject* p_body, int p_index, const Vector& p_pos, const Quaternion& p_rot);
	void UpdatePosition(cCollisionObject* p_body, const Vector& p_pos, const Matrix& p_rot, int p_c);
	cUnk0x4fa8f0* FixUpPointersInternal(cUnk0x4fa8f0* p_buffer);
	cCollisionObject* AddInternal(cCollisionShell* p_model, cAtomPhysics* p_owner);
	cUnk0x4fa8f0* AddTerrainInternal(cTerrain2* p_source);                // "Creating a new terrain."
	int DeleteInternal(cCollisionObject*& p_body);                  // delete
	void DisableObjectInternal(cCollisionObject* p_body);
	void EnableObjectInternal(cCollisionObject* p_body);
	int FreeMemoryInternal(cUnk0x4fa8f0*& p_buffer);                // free
	int FindCollision(cCollisionInfo*& p_out);
	int GetClosestMobiles(const Vector& p_centre, float p_radius, void* p_a);
	int RayIntersect(const Vector& p_start, const Vector& p_end, cCollisionInfo& p_result);
	float RestObject(sUnk0x4f4eb0* p_object, const Vector& p_dir, float p_epsilon);
	void GenerateBoundingBoxInternal(cCollisionShell*& p_shell, cCollisionObject** p_a, int p_b, const Vector* p_c, const Vector* p_d); // "Creating a new Bounding box shell."

	cCollisionObject* ChangeShell(cCollisionObject* p_out, cCollisionShell* p_value); // 0x4b9900 (unk679e34.cpp); ignores this
	int FUN_004047a0(sUnk0x4f4eb0* p_object); // shared "return 0" function in the game code
	void Interfer(cCollisionObject* p_object); // PS2, unreferenced (no PC code) (hdr28)
	void VisualiseInternal(cCollisionObject* p_object); // PS2, unreferenced (no PC code) (hdr28)
};

extern ciCollisionSystem* pCollisionSystem;

#endif // COLLISION_H
