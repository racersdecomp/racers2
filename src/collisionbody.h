#ifndef COLLISIONBODY_H
#define COLLISIONBODY_H

#include "maths.h"
#include "sclist32.h"

#include <math.h>

// Collision models and the bodies placed in the world from them (0x4d7890 - 0x4d87e0). The
// collision interface (ciCollisionSystem, 0x4f4cc0 - 0x4f5000, decompiled separately) creates a model
// from a terrain source (0x4d7be0) or from a box (0x4d78b0), and a body from a model (0x4d7eb0).

class cAtomPhysics;
class cCollisionObject;
struct sContact;
struct scSphere;
class scPhysics;
class cTerrain2;
struct Quaternion;
struct Matrix;

// Oriented box (0x505300 - ...): centre, axes, half extents.
// SIZE 0x3c
class scOBox {
public:
	scOBox(); // 0x505300
	scOBox(const Vector& p_centre, const Vector& p_half, const Matrix& p_axes); // PS2, unreferenced (no PC code)

	void FUN_00505370(float* p_dir, float* p_out);        // support point: centre + sign-selected half-axes
	void FindMax(const Vector& p_dir, Vector* p_out) const;        // the opposite corner
	int Intersect(scSphere& p_sphere, int p_flag);        // box vs sphere (x, y, z, radius, radius^2): adds a contact
	int Overlap(const scOBox& p_other, Vector& p_rel, Vector* p_axes, float* p_depths) const; // box vs box SAT, 15 axes
	int FindMinBoxOverlap(const scOBox& p_other, Vector& p_rel, Vector& p_axis, float& p_depth, int& p_index) const;
	int Intersect(scOBox& p_other);              // box vs box: adds a contact
	Vector* FUN_00506a30(Vector* p_out);                   // minimum corner of the axis-aligned bounds
	Vector* FUN_00506b90(Vector* p_out);                   // maximum corner
	float FindCollisionDepth(const Vector& p_origin, const Vector& p_dir) const; // ray distance to the box faces (PS2 signature)
	void BuildBoundingBox(cCollisionObject** p_a, int p_b, const Vector* p_c, const Vector* p_d); // bounds of a list of bodies (list, count, min, max)
	void GetBoundingSphere(scSphere& p_sphere) const;      // centre, radius = |half extents|
	// PS2 scDebug Output.cpp: the collision library's debug drawing, compiled out of the release build (no PS2
	// caller, no PC code); left as an empty inline. Its dead call sites still count toward the caller's inline budget.
	void Draw(const scPhysics* p_physics) const {}

	Vector m_centre;  // 0x00
	Vector m_axis[3]; // 0x0c
	Vector m_half;    // 0x30
	int FindMin(const Vector&, Vector*) const; // PS2 (no PC body; return type assumed)
	int GetPmax() const; // PS2 (no PC body; return type assumed)
	int GetPmin() const; // PS2 (no PC body; return type assumed)
};

// Position and orientation (constructor at 0x4f50e0).
// SIZE 0x30
class scPhysics {
public:
	scPhysics(); // 0x4f50e0
	// PS2 scPhysics members, unreferenced (no PC code):
	scPhysics(const Vector& p_pos);
	scPhysics(const Vector& p_pos, const Matrix& p_rot);
	int PositionHasChanged(const Vector& p_pos, const Matrix& p_rot) const;

	void FUN_inline_Set(const Vector& p_pos, const Matrix& p_rot)
	{
		m_pos = p_pos;
		m_rot = p_rot;
	}

	// this = inverse(p_other)
	void FUN_inline_Invert(const scPhysics& p_other)
	{
		m_rot.Transpose(p_other.m_rot);
		m_pos = p_other.m_pos;
		m_pos *= m_rot;
		m_pos *= -1.0f;
	}

	void FUN_inline_Transform(Vector& p_v) const
	{
		p_v *= m_rot;
		p_v += m_pos;
	}

	// this = parent * local
	void FUN_inline_Combine(const scPhysics& p_parent, const scPhysics& p_local)
	{
		m_pos = p_local.m_pos;
		m_pos *= p_parent.m_rot;
		m_rot.GetMatMul(p_parent.m_rot, p_local.m_rot);
		m_pos += p_parent.m_pos;
	}

	Vector m_pos;     // 0x00
	Matrix m_rot; // 0x0c
};

// Debug-draw hooks (PS2 scDebug Output.cpp .sbss, in this order): the pair scCollisionManager::Intersect is testing
// (defined in collisiongrid.cpp). Types from the PS2 stores: the objects, and &object->m_placement (scPhysics). Only
// the compiled-out debug drawing reads them.
extern scPhysics* pDebugStaticPhysics;
extern scPhysics* pDebugMobilePhysics;
extern cCollisionObject* pDebugStaticObject;
extern cCollisionObject* pDebugMobileObject;

// Result of a ray test (RayIntersect). PS2 cCollisionInfo.
struct sUnk0x4d81b0 {
	// PS2 scDebug Output.cpp cCollisionInfo::Draw(cCollisionInfo*, int): debug drawing, no PC code (dead-stripped on PS2).
	void Draw(sUnk0x4d81b0* p_info, int p_mode);

	Vector m_pos;            // 0x00
	Vector m_normal;         // 0x0c
	int m_unk0x18[4];       // 0x18
	cAtomPhysics* m_unk0x28;    // 0x28
	cAtomPhysics* m_unk0x2c;    // 0x2c
};

// A collision sphere of a shell (0x14 bytes): centre, radius and a second float (the car wheels write 0.5 / 0.2, 0x4409a0).
struct sUnk0x14 {
	Vector m_pos;      // 0x00
	float m_unk0x0c;  // 0x0c radius
	float m_unk0x10;  // 0x10
};

// Collision geometry of a model (0x4f9100 - ~0x4fa5e0).
// SIZE 0x18
struct scAABBtree;
struct scTerrain;

class scShape {
public:
	scShape();               // 0x4f9100
	scShape(cTerrain2* p_source);   // 0x4f9110
	~scShape() { Delete(); } // PS2: never out of line (unreferenced); ~cCollisionShell calls Delete
	void Delete();           // 0x4f9640 (PS2 name; Allocate calls it first)
	int ByteAlloc();         // PS2, unreferenced (no PC code)

	void Reset();
	Vector GetPmin() const; // minimum corner
	Vector GetPmax() const; // maximum corner
	void Allocate(int p_a, int p_b, int p_c, int p_d);
	int Intersect(scShape* p_other);                          // contacts with another model
	int Intersect(scSphere& p_sphere);                              // contacts with a sphere (in this model's frame)
	int Intersect(scOBox& p_box);                            // contacts with a box
	int RayIntersect(const Vector& p_start, const Vector& p_dir, sUnk0x4d81b0& p_out); // ray test
	char* Read(char* p_base);                                    // unpack (hullnode.cpp)
	char* Write(char* p_dst, int& p_size, int p_arg);             // pack (hullpack.cpp)
	int ShapeBoxRayIntersect(scOBox& p_box, sContact& p_out);           // contacts with a box

	scAABBtree* m_unk0x00;    // 0x00
	scTerrain* m_unk0x04;    // 0x04
	sUnk0x14* m_unk0x08;        // 0x08
	scOBox* m_unk0x0c;    // 0x0c
	int m_unk0x10;              // 0x10 last index of m_unk0x08
	int m_unk0x14;              // 0x14
};

class cCollisionShell;
class cTerrain2; // PS2 cCollisionShell::Reset(cTerrain2*)

// Sub-bodies of a model: placements, model indices and the child models (0x4fa5e0 - 0x4fa8b0,
// hullnodelist.cpp).
// SIZE 0x14
class scChilds {
public:
	scChilds();  // 0x4fa5e0
	~scChilds(); // 0x4fa600
	// PS2 members, unreferenced (no PC code):
	scChilds(cCollisionObject** p_objects, int p_count);
	int ByteAlloc();
	int HasATerrain();
	int IsEmpty();

	char* FUN_004fa670(char* p_dst, int& p_size, int p_arg);                // pack
	char* Read(char* p_base);                                       // unpack
	cCollisionObject** AddCollisionObjects(cCollisionObject* p_parent, int& p_count); // create the sub-bodies
	scPhysics* GetPhysics(int p_index) const;                   // placement of a sub-body

	scPhysics* m_unk0x00;    // 0x00 placements PS2? Physics
	int* m_unk0x04;             // 0x04 model index of each sub-body
	int m_unk0x08;              // 0x08 number of sub-bodies
	cCollisionShell** m_unk0x0c;   // 0x0c models
	int m_unk0x10;              // 0x10 number of models
	void Write(char*, int&, int); // PS2 (no PC body; return type assumed)
};

// Bounding sphere radius and box corners of a model.
struct sUnk0x1c {
	float m_radius; // 0x00
	Vector m_min;    // 0x04
	Vector m_max;    // 0x10
};

// match-only DOT-CUT (dotrep1): stands in for the original's inline budget cuts in hullgeom.cpp / hulltriangle.cpp.
// Defined under inline_depth(0): its one Dot site is always the out-of-line 0x431ef0.
#pragma inline_depth(0)
inline float FUN_inline_DotCut(const Vector& p_a, const Vector& p_b) { return p_a.Dot(p_b); }
#pragma inline_depth()

// scBoundingVolume (PS2: inline ctor scBoundingVolume(const Vector& min, const Vector& max), out-of-line copy kept by
// scInterface Implementation.cpp; ResetBoundingBox and cCollisionShell(cTerrain2*) inline it).
struct sUnk0x4d7bc0Bounds : public sUnk0x1c {
	sUnk0x4d7bc0Bounds()
	{
		m_radius = 0;
		m_min.m_x = m_max.m_x = m_min.m_y = m_max.m_y = m_min.m_z = m_max.m_z = 0;
	}
	sUnk0x4d7bc0Bounds(const Vector& p_min, const Vector& p_max)
	{
		m_max = p_max;
		m_min = p_min;

		Vector centre = m_max;
		centre += m_min;
		centre *= 0.5f;

		Vector half = m_max;
		half -= m_min;
		half *= 0.5f;

		float maxSq = -1e6f;
		Vector corners[8] = {
			Vector(-1.0f, -1.0f, -1.0f),
			Vector(1.0f, -1.0f, -1.0f),
			Vector(-1.0f, 1.0f, -1.0f),
			Vector(1.0f, 1.0f, -1.0f),
			Vector(-1.0f, -1.0f, 1.0f),
			Vector(1.0f, -1.0f, 1.0f),
			Vector(-1.0f, 1.0f, 1.0f),
			Vector(1.0f, 1.0f, 1.0f),
		};
		for (int i = 0; i < 8; i++) {
			Vector c = centre;
			c.m_x += half.m_x * corners[i].m_x;
			c.m_y += half.m_y * corners[i].m_y;
			c.m_z += half.m_z * corners[i].m_z;
			float d = c.GetLengthSquared();
			if (d > maxSq) {
				maxSq = d;
			}
		}

		m_radius = sqrtf(maxSq);
	}
};

// Collision model. The type 0x82 is stored first.
// SIZE 0x50
class cCollisionShell {
public:
	cCollisionShell(const scOBox& p_box); // 0x4d78b0
	~cCollisionShell();                   // 0x4d7bc0
	cCollisionShell(cTerrain2* p_source);        // 0x4d7be0
	// PS2 members, unreferenced (no PC code):
	cCollisionShell();
	cCollisionShell(scShape& p_shape);
	void Reset(cTerrain2* p_terrain);
	void Compact(cCollisionShell*& p_shell, int& p_size);

	void ResetBoundingBox(const scOBox& p_box); // set the box and recompute the bounds
	char* Read(char* p_base);                         // unpack in place (hullnode.cpp)
	char* Write(char* p_dst, int& p_size, int p_arg);  // pack (hullpack.cpp)
	int RayIntersect(Vector* p_start, Vector* p_dir, sUnk0x4d81b0* p_out);

	int m_unk0x00;                // 0x00
	scShape m_unk0x04;       // 0x04
	sUnk0x4d7bc0Bounds m_bounds;  // 0x1c
	scChilds m_unk0x38;       // 0x38
	int m_unk0x4c;                // 0x4c
};

// scPartitionerInfo (0x4fb4f0 - ~0x4fb7a0), a body's link into the collision world: sclist32.h.

struct sUnk0x70 {
	sUnk0x70()
		: m_unk0x00(MakeVector(0.0f, 0.0f, 0.0f)), m_unk0x0c(0), m_unk0x10(0)
	{
	}

	Vector m_unk0x00; // 0x00
	int m_unk0x0c;   // 0x0c
	int m_unk0x10;   // 0x10
};

// Collision body: a model placed in the world, with sub-bodies.
// SIZE 0x98
class cCollisionObject {
public:
	cCollisionObject(cCollisionShell* p_model, cAtomPhysics* p_owner); // 0x4d7eb0
	~cCollisionObject();                                        // 0x4d7fa0

	void Update(const Vector& p_pos, const Matrix& p_rot, const int& p_c);
	void Update(const scPhysics& p_parent, const scPhysics& p_local, const int& p_c);
	void Disable();
	void Enable();
	int RayIntersect(const Vector& p_start, const Vector& p_dir, sUnk0x4d81b0& p_out);
	void UpdateBox(int p_index, const Vector& p_pos, const Quaternion& p_rot);
	void GetOBox(scOBox& p_box) const; // world-space bounding box
	void SetupAsRay(const Vector& p_pos, const Vector& p_axis, float p_scale);
	const Vector& GetPosition() const; // PS2, unreferenced (no PC code)

	// Bounding-sphere radius of the shell (no PS2 symbol: an author-plausible accessor, dfx2 lead).
	float GetRadius() const { return m_model->m_bounds.m_radius; }

	sCollisionShape* FUN_inline_GetShape() { return (sCollisionShape*) m_owner; }

	void FUN_inline_UpdatePriority()
	{
		m_priority = 0;
		if (m_model) {
			if (m_unk0x88 & 0x80000000) {
				m_priority = 0;
			}
			else {
				if (m_model->m_unk0x04.m_unk0x04) {
					m_priority = 100000000;
				}
				if (m_model->m_unk0x04.m_unk0x00) {
					m_priority += 100000;
				}
				m_priority += m_model->m_unk0x04.m_unk0x10;
				m_priority += m_model->m_unk0x04.m_unk0x14 * 8;
			}
		}
	}

	cCollisionShell* m_model;          // 0x00
	scPhysics m_placement;       // 0x04
	cAtomPhysics* m_owner;              // 0x34
	int m_unk0x38;                  // 0x38
	int IsLinked() const { return m_unk0x3c.m_index != -1; } // op64 (collisionbody.cpp). UNSURE-NAME
	void SetFixed() { m_unk0x88 |= 0x80000000; }
	scPartitionerInfo m_unk0x3c;      // 0x3c
	sUnk0x70 m_unk0x70;             // 0x70
	cCollisionObject* m_parent;         // 0x84
	union {
		unsigned int m_unk0x88;     // 0x88 bit 31: priority fixed; low bits: index in the parent
		struct {                    // the same word as the constructor writes it
			unsigned int m_index : 31;
			unsigned int m_fixed : 1;
		};
	};
	cCollisionObject** m_children;      // 0x8c
	int m_numChildren;              // 0x90
	int m_priority;                 // 0x94
};

// The packed / unpacked model block that the model resource keeps (model.h) and the collision
// interface builds (collision.cpp).
typedef cCollisionShell cUnk0x4fa8f0;

#endif // COLLISIONBODY_H
