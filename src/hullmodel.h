#ifndef HULLMODEL_H
#define HULLMODEL_H

#include "collisionbody.h"
#include "unk679e34.h"

// Collision geometry that is loaded from a packed, relocatable block ("pack" at 0x4fab00 writes
// it out, the unpack at 0x4fa930 / 0x4fa790 patches the pointers in place). The names below are
// all guesses from the code: the data are a tree of nodes (scChilds -> cCollisionShell (= cUnk0x4fa8f0) ->
// scShape + a nested scChilds), each with a convex hull of triangles.

struct scAABBtree;
struct scAABBox; // PS2 type (scAABBtree::SubdivideBox)
struct scColl; // hullhits.h
struct scTerrain;
struct sUnk0x50b380; // hullquery.h
struct sSatAxis;     // hullhits.h


// SIZE 0x18
struct sHullVertex {
	sHullVertex(const Vector& p_pos = Vector(0, 0, 0), const Vector& p_normal = Vector(0, 0, 0))
	{
		m_unk0x00 = p_pos;
		m_unk0x0c = p_normal;
	}
	int Interpolate(sHullVertex* p_a, sHullVertex* p_b, float p_t); // PS2 scVertex::Interpolate(const scVertex&, const scVertex&, float) (pointers kept: PC passes the same addresses); this = a * (1 - t) + b * t

	Vector m_unk0x00; // 0x00
	Vector m_unk0x0c; // 0x0c
};

// A triangle: pointers to three vertices and the plane through them (n . p - d = 0). SIZE 0x1c
struct scTriangle {
	scTriangle() {}
	void ResetIndices(sHullVertex* p_new, sHullVertex* p_old);
	int Intersect(const scSphere& p_sphere, float p_dist, scColl& p_coll) const; // PS2 Intersect(const scSphere&, float, scColl&) const
	int Intersect(const scOBox& p_box, scColl& p_coll) const; // PS2 Intersect(const scOBox&, scColl&) const
	int RayIntersect(const Vector& p_origin, const Vector& p_dir, sContact& p_out) const;
	sHullVertex* FindMin(const Vector& p_dir) const; // PS2 FindMin(const Vector&) const: the corner with the smallest dot product
	int FastMinAxisOverlap(const scOBox& p_box, Vector& p_axis, float& p_depth, int& p_index) const; // least penetration axis
	int FastOverlap(const scOBox& p_box, sSatAxis* p_out) const; // PS2 FastOverlap(const scOBox&, sTriBoxOverlapData*) const                  // the 13 axis box vs triangle test
	void Draw(const scPhysics* p_physics) const {} // PS2 scDebug Output.cpp; compiled out (see scOBox::Draw)
	// PS2 members with no PC code (the PS2 link map lists them as unreferenced; this is their declaration):
	void ComputePlane();
	void Reset(sHullVertex* p_verts, int p_a, int p_b, int p_c);
	void ResetTerrain(sHullVertex* p_a, sHullVertex* p_b, sHullVertex* p_c);
	int FindMinBoxOverlap(const scOBox& p_box, Vector& p_axis, float& p_depth, int& p_index) const;
	int Overlap(const scOBox& p_box, Vector* p_axis, float* p_min, float* p_max, float* p_depth) const;

	sHullVertex* m_verts[3]; // 0x00
	Vector m_normal;          // 0x0c
	float m_d;               // 0x18
};

// Ring list of u16 (triangle index, next offset) pairs used to visit the triangles of one cell.
// SIZE 0x18. The single instance (0x6fdfd8) is built and torn down by hulllist.cpp.
// One node of scList16's pool: a triangle id and the offset of the next node. A cursor of the inserts points at
// the node whose link is rewritten next; it starts at the list itself, whose first two words are laid out like a
// node (m_first is the head link).
struct sTriNode {
	unsigned short m_id;
	unsigned short m_next;
};

// PS2 name scList16 (InsertSortedArray symbol; op64).
struct scList16 {
	scList16();  // inline in hulllist.cpp (the dynamic initialiser 0x508da0)
	~scList16(); // inline in hulllist.cpp (the atexit function 0x508e10)
	void InsertSortedArray(const unsigned short* p_items, int p_count);    // sorted insert of p_count ids (hullcells.cpp)
	inline int FUN_0050a710(int p_id, sTriNode** p_cursor);                 // sorted insert of one id, from the cursor (hullcells.h)
	inline void FUN_0050a810(const unsigned short* p_src, int p_count, sTriNode** p_cursor); // append p_count ids to an empty list

	unsigned short m_unk0x00;      // 0x00 not initialised
	unsigned short m_first;        // 0x02
	unsigned int* m_pool;          // 0x04 500 * 4 bytes
	unsigned short* m_end;         // 0x08 0x3fffc bytes past m_pool
	int m_unk0x0c;                 // 0x0c
	int m_unk0x10;                 // 0x10 capacity
	int m_unk0x14;                 // 0x14
};
inline void FUN_0050a300(unsigned short* p_items, scList16* p_cell); // as scList16::InsertSortedArray, the count is the first word (hullcells.h)

// One entry of the node queues the hull cell search walks: a node offset into the packed tree, the
// size of the node (2 per level), and the node's position on up to three axes. SIZE 0x10
struct sNodeEntry {
	unsigned short m_node;  // 0x00
	unsigned short m_scale; // 0x02
	Vector m_pos;            // 0x04
};

// Ring queue of 256 entries (0x1014 bytes); the search keeps three of them: one axis (0x701580),
// two axes (0x700560) and three axes (0x6ff540).
struct sNodeQueue {
	inline void FUN_0050a280(float p_a, float p_b, float p_c); // reset and push the root entry (hullcells.h; PS2 scStack, always inlined there)
	inline sNodeEntry* FUN_0050a2e0();                  // pop: the next entry becomes the current one (returned)
	inline sNodeEntry* FUN_0050a890();                  // the entry just written is complete: advance (returns m_next)

	sNodeEntry m_ring[256]; // 0x0000
	sNodeEntry* m_cur;      // 0x1000 entry being expanded
	sNodeEntry* m_next;     // 0x1004 entry to write next
	int m_head;             // 0x1008
	int m_tail;             // 0x100c
	int m_unk0x1010;        // 0x1010
};

// The terrain a terrain hull is built from (terrain2.h).
class cTerrain2;

// Result of a ray cast; only the fields used here are known.
struct sRayHit {
	Vector m_unk0x00;  // 0x00
	Vector m_unk0x0c;  // 0x0c
	float m_unk0x18;
	float m_unk0x1c;
	float m_unk0x20;
	float m_unk0x24;  // 0x24 ray length
};

extern scTriangle* pTrianglesArray;

// SIZE 0x10
struct scMesh {
	// PS2 inline (scShape::Allocate's new hull and terrain call Reset for it).
	scMesh() { Reset(); }
	// PS2 has no out-of-line ~scMesh: ~scTerrain and ~scAABBtree each call Delete() twice (their own + this one).
	~scMesh() { Delete(); }
	void Reset();
	void Delete(); // 0x4fb050 (PS2 name)
	void Allocate(int p_numVerts, int p_numTris);
	int Intersect(scSphere& p_sphere, const scList16& p_cell, scColl& p_coll);
	int Intersect(scOBox& p_box, const scList16& p_cell, scColl& p_coll);
	int Intersect(scSphere& p_sphere, scColl& p_coll);
	int Intersect(scOBox& p_box, scColl& p_coll); // PS2 Intersect(scOBox&, scColl&)
	int RayIntersect(const Vector& p_a, const Vector& p_b, sUnk0x4d81b0& p_c, const scList16& p_cell);
	int RayIntersect(const Vector& p_a, const Vector& p_b, sUnk0x4d81b0& p_c);
	void ResetTriangleIndices(sHullVertex* p_old);
	char* Read(char* p_base);
	char* Write(char* p_dst, int& p_size, int p_arg);
	Vector GetPmin() const; // PS2, unreferenced (no PC code)
	Vector GetPmax() const; // PS2, unreferenced (no PC code)

	scTriangle* m_tris; // 0x00
	sHullVertex* m_verts;  // 0x04
	int m_numVerts;        // 0x08
	int m_numTris;         // 0x0c
};

// SIZE 0x14
struct scTerrain {
	// Inline (expanded in scShape::Allocate): the member mesh, then cleared again with the owner.
	scTerrain()
	{
		m_mesh.Reset();
		m_unk0x00 = 0;
	}
	~scTerrain(); // 0x4fae20
	int Intersect(const scSphere& p_sphere);
	int Intersect(scSphere& p_sphere, scColl& p_coll);
	int Intersect(scOBox& p_box, scColl& p_coll);
	void Build(cTerrain2* p_owner);
	Vector GetPmin() const; // 0x4faf20
	Vector GetPmax() const; // 0x4faf40
	int RayIntersect(const Vector& p_a, const Vector& p_b, sUnk0x4d81b0& p_c);
	char* FUN_004fad30(char* p_base);
	char* FUN_004fade0(char* p_dst, int& p_size, int p_arg);

	cTerrain2* m_unk0x00; // 0x00
	scMesh m_mesh;          // 0x04
};

// SIZE 0x100
struct scAABBtree {
	// Inline (expanded in scShape::Allocate; PS2 Vector(0,0,0) + operator=): box centre and extents zeroed, the
	// flat-box corners cleared, then Reset.
	scAABBtree()
	{
		Vector& min = m_unk0x18; // UNSURE-REF: reference local reproduces original order; author intent unverified
		m_unk0x24 = min = Vector(0.0f, 0.0f, 0.0f);
		for (int i = 0; i < 4; i++) {
			float* corner = m_unk0xb4[i];
			corner[0] = 0;
			corner[1] = 0;
		}
		Reset();
	}
	static scList16 TriList; // PS2 scAABBtree::TriList (.bss, 24 bytes): the triangle ids a query collects
	char* Read(char* p_base);
	void GetSubdivisionInfo();
	~scAABBtree(); // 0x508ec0: Delete, then the member ~scMesh
	void Delete(); // 0x508e50 (PS2 name; PS2 inlines it into ~scAABBtree): release the list and the mesh, Reset
	// PS2 multidef inline (scShape.cpp copy; called by scShape::Allocate's new hull and ~scAABBtree).
	void Reset()
	{
		m_unk0x00 = 0;
		m_unk0x04 = 0;
		m_mesh.Reset();
		m_unk0x94[0] = 0;
		m_unk0x94[1] = 0;
		m_unk0x94[2] = 0;
		m_unk0x94[3] = 0;
		m_unk0x94[4] = 0;
		m_unk0x94[5] = 0;
		m_unk0x94[6] = 0;
		m_unk0x94[7] = 0;
	}
	char* Write(char* p_dst, int& p_size, int p_arg);
	int Intersect(scOBox& p_box, scColl& p_coll);        // box vs the hull cells (0x5095e0 unit)
	int Intersect(scSphere& p_sphere, scColl& p_coll);        // sphere vs the hull cells
	int Intersect(const Vector& p_min, const Vector& p_max) const; // bounds overlap test
	int FUN_0050a470(float p_min1, float p_min2, float p_max1, float p_max2, float p_c1, float p_c2) const; // two long axes
	int FUN_0050a8b0(float p_minx, float p_miny, float p_minz, float p_maxx, float p_maxy, float p_maxz) const; // three long axes
	unsigned int FUN_0050ab60(float* p_pos, float p_x0, float p_x1, float p_y0, float p_y1, float p_z0, float p_z1) const;
	void Subdivide1D(float p_lo, float p_hi, sNodeEntry* p_entry, sNodeQueue* p_queue) const; // one long axis: expand an entry
	inline void Subdivide2D(float p_min1, float p_min2, float p_max1, float p_max2, const sNodeEntry* p_entry, sNodeQueue* p_queue) const; // two long axes (hullcells.h)
	void Subdivide3D(float p_min1, float p_min2, float p_min3, float p_max1, float p_max2, float p_max3, const sNodeEntry* p_entry, sNodeQueue* p_queue) const; // PS2 (no PC body; return type assumed) UNSURE-SIG HDR-4 (PS2 scBranch = sNodeEntry, scStack = sNodeQueue)
	int RayIntersect(const Vector& p_a, const Vector& p_b, sUnk0x50b380& p_c); // hullquery.cpp
	void Intersect(const Vector& p_a, const Vector& p_b, sUnk0x50b380& p_c); // hullquery.cpp (stub)
	void FindBranchScale(float p_scale, Vector& p_out) const; // 0x50b380 (PS2 name): half extents of a child at p_scale
	void SubdivideBox(const scAABBox& p_box, scAABBox* p_out) const; // PS2, unreferenced (no PC code)
	// PS2 scDebug Output.cpp scAABBtree::DrawBranch(const scBranch*, const scPhysics*) const (scBranch = sNodeEntry):
	// debug drawing, no PC code.
	void DrawBranch(const sNodeEntry* p_branch, const scPhysics* p_physics) const;

	// The long axes of the box (m_unk0x94_mask, built by GetSubdivisionInfo in hulllist.cpp): one bit per axis
	// along which the cells are subdivided. UNSURE-NAME: names from behaviour (no PS2 enum found).
	enum {
		eLongAxisZ = 1,
		eLongAxisY = 2,
		eLongAxisX = 4
	};

	unsigned short* m_unk0x00; // 0x00
	int m_unk0x04;             // 0x04
	scMesh m_mesh;       // 0x08
	Vector m_unk0x18;           // 0x18 box centre
	Vector m_unk0x24;           // 0x24 box half extents
	Vector m_unk0x30[8];        // 0x30 corners (the first four for a flat box)
	int m_unk0x90;             // 0x90 number of corners (8, or 4 for a flat box)
	// 0x94 - 0xb4 is cleared by Delete (0x508e50) and built by GetSubdivisionInfo
	union {
		int m_unk0x94[8];
		struct {
			unsigned int m_unk0x94_mask; // eLongAxis* flags (x 4, y 2, z 1)
			int m_unk0x98;               // number of long axes
			Vector m_unk0x9c;             // box minimum
			Vector m_unk0xa8;             // box maximum
		};
	};
	float m_unk0xb4[4][2];     // 0xb4 corners of a flat box in its plane
	float m_unk0xd4[2];        // 0xd4 child offsets for one long axis
	char m_unk0xdc[0x24];      // 0xdc
};

// The model (cCollisionShell = cUnk0x4fa8f0), its geometry (scShape, called cUnk0x4fa930 here
// before) and node list (scChilds) are declared in collisionbody.h.

// Bits of cCollisionObject::m_unk0x88 as scChilds::AddCollisionObjects writes them.
struct sUnk0x88Bits {
	unsigned int m_index : 31;
	unsigned int m_fixed : 1;
};

#endif // HULLMODEL_H
