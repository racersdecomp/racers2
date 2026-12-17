#ifndef COLLISIONGRID_H
#define COLLISIONGRID_H

#include "maths.h"
#include "collisionbody.h"

struct cCollisionInfo;
struct scPartitionerInfo;
class scPartitionerMobile;

// Collision grid and contact buffer (0x508490 - 0x508d70). The unit references no strings; the
// names are guesses.

// Head of the list of entries overlapping one grid cell.
// SIZE 0x04
struct sGridCell {
	sGridCell();                                          // 0x5084b0
	void Add(scPartitionerInfo* p_entry, scNodeBuffer* p_pool);    // 0x5084c0
	void Remove(scPartitionerInfo* p_entry, scNodeBuffer* p_pool); // 0x5084e0

	scNodePtr* m_head; // 0x00
};

// Square grid of m_cells x m_cells cells over the x/z plane.
// SIZE 0x24
class scPartitionerStatic {
public:
	scPartitionerStatic(int p_cells, const Vector& p_center, float p_halfSize, int p_unused, scNodeBuffer* p_pool); // 0x508690
	sGridCell* GetVoxel(int p_x, int p_z);                 // 0x508500
	void Intersect(scPartitionerInfo* p_entry);          // contacts with the entries in its cells
	void Add(scPartitionerInfo* p_entry);                   // 0x508740
	void Remove(scPartitionerInfo* p_entry);                // 0x508840
	void Move(scPartitionerInfo* p_entry);                  // 0x508890
	void Intersect(scPartitionerMobile* p_broadPhase);         // Intersect for every entry on the x list
	int RayIntersect(scPartitionerInfo* p_unused, const Vector* p_from, const Vector* p_to, cCollisionInfo& p_c);
	// PS2 members, unreferenced (no PC code):
	~scPartitionerStatic();
	sGridCell* GetVoxel(int p_x, int p_z) const;
	void AddUnique(int p_value, int* p_list, int& p_count);

	Vector m_origin;        // 0x00 minimum corner (y unused)
	float m_size;          // 0x0c
	float m_invCellSize;   // 0x10 cells per unit
	int m_cells;           // 0x14 cells per side
	int m_shift;           // 0x18 log2 of m_cells (FindPowerOfTwo)
	scNodeBuffer* m_pool;     // 0x1c
	sGridCell* m_cellArr;  // 0x20
};

int ProcessRayVoxel(int p_x, int p_z);

// PS2 cCollisionInfo: the one collision / ray-query result record (contacts in scCollisionManager, every
// RayIntersect, the physics callbacks). Size 0x4c from the PS2 m_contacts[256] stride; member names are not in
// the PS2 debug info, so they are ours, from use (UNSURE-NAME): collisionupdate.cpp 0x4e6ad0 builds m_pointB and m_relVel
// from m_pointA, m_normal and m_depth; SwapObjects 0x4b96f0 moves m_pointA by m_depth along m_depthDir; the body pair is
// read indexed ([base + i*4 + 0x28] in SetupContactPoints 0x4cdb00), so it is an array. scColl (hullhits.h) keeps
// its records in the constructor-free record sCollisionInfoSlot (hullhits.h; sVec3 members, UNSURE-TYPE), viewed as cCollisionInfo.
// SIZE 0x4c
struct cCollisionInfo {
	void SwapObjects(Vector* p_offset, cAtomPhysics* p_a, cAtomPhysics* p_b); // reverse the contact (swap the bodies)
	// PS2 cCollisionInfo members, unreferenced (no PC code):
	// PS2 scDebug Output.cpp cCollisionInfo::Draw(cCollisionInfo*, int): debug drawing, dead-stripped on PS2 too.
	void Draw(cCollisionInfo* p_info, int p_mode);
	void Inverse();
	void Transform(Matrix* p_rot, Vector* p_pos);
	Vector m_pointA;             // 0x00 contact point relative to body m_objects[0] (ray queries: the hit point)
	Vector m_normal;             // 0x0c contact normal
	Vector m_depthDir;           // 0x18 direction m_depth is measured along
	float m_depth;               // 0x24 penetration depth (ray queries: hit fraction along the ray)
	cAtomPhysics* m_objects[2];  // 0x28 the two bodies (PS2 SwapObjects swaps them as cAtomPhysics*)
	Vector m_relVel;             // 0x30 relative velocity of the contact points
	Vector m_pointB;             // 0x3c contact point relative to body m_objects[1]
	unsigned short m_flags;      // 0x48 response: 1 / 0x10 / 2 solve it, 0x20 both bodies are told, 0x40 ignore
	union {
		unsigned short m_unk0x4a;   // 0x4a bit 1 is cleared by the sphere tests
		struct {                    // the same word as bit fields (the hull tests assign them as such)
			unsigned short Side : 1;    // which side of the pair
			unsigned short m_tri : 1;   // a triangle feature
			unsigned short m_index : 14; // the triangle's index in pTrianglesArray
		};
	};
};

// Contact buffer (0x4c70 bytes); the instance is at *pCollisionManager, created by 0x4b95e0.
class scCollisionManager {
public:
	// Keeps the contact just written (the count saturates at 0xff; op63: was obb.cpp's file-local copy). UNSURE-NAME
	void CountContact()
	{
		if (m_count < 0xff) {
			m_count++;
		}
	}
	scCollisionManager()
	{
		m_count = 0;
		m_a = 0;
		m_b = 0;
	}

	int Intersect(cCollisionObject* p_a, cCollisionObject* p_b);
	int ShapeBoxRayIntersect(scShape* p_shape, scOBox* p_template);

	cCollisionInfo m_contacts[256];  // 0x0000
	int m_count;               // 0x4c00
	cCollisionObject* m_a;         // 0x4c04
	cCollisionObject* m_b;         // 0x4c08
	scPhysics m_rel;        // 0x4c0c m_b relative to m_a, in m_a's frame
	scPhysics m_unk0x4c3c;     // 0x4c3c
	int m_unk0x4c6c;           // 0x4c6c
};

extern scCollisionManager* pCollisionManager;
int FindPowerOfTwo(int p_n);
void RasteriseWorldSegment(
	float p_x0,
	float p_z0,
	float p_x1,
	float p_z1,
	float p_originX,
	float p_originZ,
	float p_sizeX,
	float p_sizeZ,
	int p_cellsX,
	int p_cellsZ,
	int (*p_callback)(int, int)
);

extern scPhysics* pDebugStaticPhysics;
extern scPhysics* pDebugMobilePhysics;
extern cCollisionObject* DebugStaticObject;
extern cCollisionObject* pDebugMobileObject;

#endif // COLLISIONGRID_H
