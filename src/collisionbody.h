#ifndef COLLISIONBODY_H
#define COLLISIONBODY_H

#include "maths.h"
#include "sclist32.h"

#include <math.h>

// Collision models and the bodies placed in the world from them. The collision interface
// (ciCollisionSystem) creates a model from a terrain or from a box, and a body from a model.

class cAtomPhysics;
class cCollisionObject;
struct cCollisionInfo;
struct scSphere;
class scPhysics;
class cTerrain2;
struct Quaternion;
struct Matrix;

// Oriented box: centre, axes, half extents.
// SIZE 0x3c
class scOBox {
public:
	scOBox(); // 0x505300
	scOBox(const Vector& p_centre, const Vector& p_half, const Matrix& p_axes); // PS2, unreferenced (no PC code)

	void FindMin(const Vector& p_dir, Vector* p_out) const;        // support point: centre + sign-selected half-axes
	void FindMax(const Vector& p_dir, Vector* p_out) const;        // the opposite corner
	int Intersect(scSphere& p_sphere, int p_flag);        // box vs sphere (x, y, z, radius, radius^2): adds a contact
	int Overlap(const scOBox& p_other, Vector& p_rel, Vector* p_axes, float* p_depths) const; // box vs box SAT, 15 axes
	int FindMinBoxOverlap(const scOBox& p_other, Vector& p_rel, Vector& p_axis, float& p_depth, int& p_index) const;
	int Intersect(scOBox& p_other);              // box vs box: adds a contact
	Vector GetPmin() const;                                // minimum corner of the axis-aligned bounds
	Vector GetPmax() const;                                // maximum corner
	float FindCollisionDepth(const Vector& p_origin, const Vector& p_dir) const; // ray distance to the box faces (PS2 signature)
	void BuildBoundingBox(cCollisionObject** p_a, int p_b, const Vector* p_c, const Vector* p_d); // bounds of a list of bodies (list, count, min, max)
	void GetBoundingSphere(scSphere& p_sphere) const;      // centre, radius = |half extents|
	// The collision library's debug drawing, compiled out of the release build. Left as an empty inline: its
	// dead call sites still count toward the caller's inline budget.
	void Draw(const scPhysics* p_physics) const {}

	Vector m_centre;  // 0x00
	Vector m_axis[3]; // 0x0c
	Vector m_half;    // 0x30
};

// Position and orientation.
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


// Collision geometry of a model.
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
	void Allocate(int p_numSpheres, int p_numBoxes, int p_tree, int p_terrain); // UNSURE-NAME params
	int Intersect(scShape* p_other);                          // contacts with another model
	int Intersect(scSphere& p_sphere);                              // contacts with a sphere (in this model's frame)
	int Intersect(scOBox& p_box);                            // contacts with a box
	int RayIntersect(const Vector& p_start, const Vector& p_dir, cCollisionInfo& p_out); // ray test
	char* Read(char* p_base);                                    // unpack (hullnode.cpp)
	char* Write(char* p_dst, int& p_size, int p_arg);             // pack (hullpack.cpp)
	int ShapeBoxRayIntersect(scOBox& p_box, cCollisionInfo& p_out);           // contacts with a box

	// UNSURE-NAME
	scAABBtree* m_tree;    // 0x00 the hull (Allocate p_tree)
	scTerrain* m_terrain;  // 0x04 the terrain hull instance (Allocate p_terrain; scShape(cTerrain2*) builds it)
	scSphere* m_spheres;   // 0x08 m_numSpheres spheres (PS2: scShape.cpp constructs scSphere[])
	scOBox* m_boxes;       // 0x0c m_numBoxes boxes
	int m_numSpheres;      // 0x10
	int m_numBoxes;        // 0x14
};

class cCollisionShell;
class cTerrain2; // PS2 cCollisionShell::Reset(cTerrain2*)

// Sub-bodies of a model: a placement and a model index per sub-body, and the child models.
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

	char* Write(char* p_dst, int& p_size, int p_arg);                       // pack
	char* Read(char* p_base);                                       // unpack
	cCollisionObject** AddCollisionObjects(cCollisionObject* p_parent, int& p_count); // create the sub-bodies
	scPhysics* GetPhysics(int p_index) const;                   // placement of a sub-body

	scPhysics* m_physics;    // 0x00 placements PS2? Physics
	int* m_shellIndices;        // 0x04 index into m_shells of each sub-body UNSURE-NAME
	int m_numChildren;          // 0x08 number of sub-bodies UNSURE-NAME
	cCollisionShell** m_shells;    // 0x0c the models of the sub-bodies UNSURE-NAME
	int m_numShells;            // 0x10 UNSURE-NAME
};

// Bounding sphere radius and box corners of a model: the data of scBoundingVolume. It must be a separate
// base, not flat members. UNSURE-NAME
struct sBoundingVolumeData {
	float m_radius; // 0x00
	Vector m_min;    // 0x04
	Vector m_max;    // 0x10
};

// Bounds of a collision shell, built from the box's min and max corners.
struct scBoundingVolume : public sBoundingVolumeData {
	scBoundingVolume()
	{
		m_radius = 0;
		m_min.m_x = m_max.m_x = m_min.m_y = m_max.m_y = m_min.m_z = m_max.m_z = 0;
	}
	scBoundingVolume(const Vector& p_min, const Vector& p_max)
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

// Collision model. Read rejects a block whose first word is not 0x82.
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
	int RayIntersect(Vector* p_start, Vector* p_dir, cCollisionInfo* p_out);

	int m_type;                   // 0x00 0x82 UNSURE-NAME
	scShape m_shape;         // 0x04 UNSURE-NAME
	scBoundingVolume m_bounds;  // 0x1c
	scChilds m_childs;        // 0x38 UNSURE-NAME
	int m_unk0x4c;                // 0x4c
};

// scPartitionerInfo, a body's link into the collision world, is in sclist32.h.

// HELPER-FIT: returns a Vector by value so that a temporary is copied into the member; Vector(x, y, z)
// would construct in place. UNSURE-NAME
inline Vector MakeVector(float p_x, float p_y, float p_z)
{
	Vector v;
	v.m_x = p_x;
	v.m_y = p_y;
	v.m_z = p_z;
	return v;
}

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
	int RayIntersect(const Vector& p_start, const Vector& p_dir, cCollisionInfo& p_out);
	void UpdateBox(int p_index, const Vector& p_pos, const Quaternion& p_rot);
	void GetOBox(scOBox& p_box) const; // world-space bounding box
	void SetupAsRay(const Vector& p_pos, const Vector& p_axis, float p_scale);
	const Vector& GetPosition() const; // PS2, unreferenced (no PC code)

	// Bounding-sphere radius of the shell.
	float GetRadius() const { return m_model->m_bounds.m_radius; }

	void FUN_inline_UpdatePriority()
	{
		m_priority = 0;
		if (m_model) {
			if (m_indexAndFlags & 0x80000000) {
				m_priority = 0;
			}
			else {
				if (m_model->m_shape.m_terrain) {
					m_priority = 100000000;
				}
				if (m_model->m_shape.m_tree) {
					m_priority += 100000;
				}
				m_priority += m_model->m_shape.m_numSpheres;
				m_priority += m_model->m_shape.m_numBoxes * 8;
			}
		}
	}

	cCollisionShell* m_model;          // 0x00
	scPhysics m_placement;       // 0x04
	cAtomPhysics* m_owner;              // 0x34
	int m_unk0x38;                  // 0x38
	int IsLinked() const { return m_partitionerInfo.m_index != -1; } // UNSURE-NAME
	void SetFixed() { m_indexAndFlags |= 0x80000000; }
	scPartitionerInfo m_partitionerInfo; // 0x3c UNSURE-NAME
	sUnk0x70 m_unk0x70;             // 0x70
	cCollisionObject* m_parent;         // 0x84
	union {
		union {
			unsigned int m_indexAndFlags; // 0x88 bit 31: priority fixed; low bits: index in the parent UNSURE-NAME
			struct {                    // the same word as bit fields (scChilds::AddCollisionObjects writes the index so)
				unsigned int m_index : 31;
				unsigned int m_fixed : 1;
			};
		};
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

#endif // COLLISIONBODY_H
