#ifndef HULLMODEL_H
#define HULLMODEL_H

#include "collisionbody.h"
#include "stubs.h"
#include "unk679e34.h"

// Collision geometry that is loaded from a packed, relocatable block ("pack" at 0x4fab00 writes
// it out, the unpack at 0x4fa930 / 0x4fa790 patches the pointers in place). The names below are
// all guesses from the code: the data are a tree of nodes (cUnk0x4fa5e0 -> cUnk0x4d7bc0 (= cUnk0x4fa8f0) ->
// cUnk0x4f9100 + a nested cUnk0x4fa5e0), each with a convex hull of triangles.

struct cUnk0x4fa9a0;
struct cUnk0x4faef0;
struct sUnk0x50b380; // hullquery.h

// Vector that zeroes itself; the vertex constructor copies two of these.
struct sVec3Zero : public sVec3 {
	sVec3Zero()
	{
		m_x = 0.0f;
		m_y = 0.0f;
		m_z = 0.0f;
	}
};

// SIZE 0x18
struct sHullVertex {
	sHullVertex()
	{
		sVec3Zero first;
		sVec3Zero second;
		m_unk0x00 = second;
		m_unk0x0c = first;
	}

	sVec3 m_unk0x00; // 0x00
	sVec3 m_unk0x0c; // 0x0c
};

// A triangle: pointers to three vertices and the plane through them (n . p - d = 0). SIZE 0x1c
struct sHullTriangle {
	sHullTriangle() {}
	void FUN_004fa9e0(sHullVertex* p_new, sHullVertex* p_old);
	int FUN_0050b4a0(float* p_sphere, float p_dist, int p_arg);
	int FUN_0050c410(void* p_a, int p_arg);
	int FUN_0050bfd0(void* p_a, void* p_b, void* p_c);

	sHullVertex* m_verts[3]; // 0x00
	sVec3 m_normal;          // 0x0c
	float m_d;               // 0x18
};

// Ring list of u16 (triangle index, next offset) pairs used to visit the triangles of one cell.
// SIZE 0x18. The single instance (0x6fdfd8) is built and torn down by hulllist.cpp.
struct sTriCell {
	sTriCell();  // inline in hulllist.cpp (the dynamic initialiser 0x508da0)
	~sTriCell(); // inline in hulllist.cpp (the atexit function 0x508e10)

	unsigned short m_unk0x00;      // 0x00 not initialised
	unsigned short m_first;        // 0x02
	unsigned int* m_pool;          // 0x04 500 * 4 bytes
	unsigned short* m_end;         // 0x08 0x3fffc bytes past m_pool
	int m_unk0x0c;                 // 0x0c
	int m_unk0x10;                 // 0x10 capacity
	int m_unk0x14;                 // 0x14
};
extern sTriCell g_unk0x6fdfd8;

struct sUnk0x4faea0Arg {
	int m_unk0x00;
	int m_unk0x04;
	int m_unk0x08;
	int m_unk0x0c;
	int m_unk0x10;
};

// Callee classes (not decompiled).
struct sUnk0x4faef0Owner {
	void FUN_004c4cb0(cUnk0x4faef0* p_hull, void* p_a, int p_b);
	sVec3* FUN_004c4140(sVec3* p_out); // bounds minimum (bonus pickup: g_unk0x53e3c0->m_unk0x48)
	sVec3* FUN_004c41a0(sVec3* p_out); // bounds maximum
	int FUN_004c4200(const sVec3* p_pos, sVec3* p_a, sVec3* p_b); // the terrain surface under a point (terrainquery.cpp; terrain.h cUnk0x4c4200 is a view)
	int FUN_004d6160(float* p_a, float* p_end, float* p_t, float* p_out1, float* p_out2);
};

struct sUnk0x5069e0Obj {
	void FUN_005069e0(sUnk0x4faea0Arg* p_out);
};

// Result of a ray cast; only the fields used here are known.
struct sRayHit {
	sVec3 m_unk0x00;  // 0x00
	sVec3 m_unk0x0c;  // 0x0c
	float m_unk0x18;
	float m_unk0x1c;
	float m_unk0x20;
	float m_unk0x24;  // 0x24 ray length
};

extern sHullTriangle* g_unk0x6ff018;

// SIZE 0x10
struct cUnk0x4fb040 {
	void FUN_004fb040();
	void FUN_004fb050();
	void FUN_004fb080(int p_numVerts, int p_numTris);
	int FUN_004fb180(float* p_sphere, sTriCell* p_cell, int p_arg);
	int FUN_004fb240(void* p_a, sTriCell* p_cell, int p_arg);
	int FUN_004fb2c0(float* p_sphere, int p_arg);
	int FUN_004fb380(void* p_a, int p_arg);
	int FUN_004fb3e0(void* p_a, void* p_b, void* p_c, sTriCell* p_cell);
	int FUN_004fb460(void* p_a, void* p_b, void* p_c);
	void FUN_004faa50(sHullVertex* p_old);
	int FUN_004faa90(int p_base);
	int FUN_004fad40(int p_dst, int* p_size, int p_arg);

	sHullTriangle* m_tris; // 0x00
	sHullVertex* m_verts;  // 0x04
	int m_numVerts;        // 0x08
	int m_numTris;         // 0x0c
};

// SIZE 0x14
struct cUnk0x4faef0 {
	void FUN_004fae20();
	int FUN_004fae40(void* p_a);
	int FUN_004fae70(float* p_sphere, int p_b);
	int FUN_004faea0(sUnk0x5069e0Obj* p_a, int p_b);
	void FUN_004faef0(sUnk0x4faef0Owner* p_owner);
	int FUN_004faf20(int p_a);
	int FUN_004faf40(int p_a);
	int FUN_004faf60(float* p_a, float* p_b, sRayHit* p_c);
	int FUN_004fad30(int p_base);
	int FUN_004fade0(int p_dst, int* p_size, int p_arg);

	sUnk0x4faef0Owner* m_unk0x00; // 0x00
	cUnk0x4fb040 m_mesh;          // 0x04
};

// SIZE 0x100
struct cUnk0x4fa9a0 {
	int FUN_004fa9a0(int p_base);
	void FUN_00508ee0();
	void FUN_00508e50(); // release the list and the mesh, clear the fields
	void FUN_00508ec0(); // FUN_00508e50 + release the mesh again
	int FUN_004facd0(int p_dst, int* p_size, int p_arg);
	int FUN_00509a90(cUnk0x505300* p_box, void* p_out);          // box vs the hull cells (0x5095e0 unit)
	int FUN_00509c40(float* p_sphere, void* p_out);              // sphere vs the hull cells
	int FUN_00509d00(float* p_min, float* p_max);                // bounds overlap test
	int FUN_0050ad20(void* p_a, void* p_b, sUnk0x50b380* p_c); // hullquery.cpp
	void FUN_0050b090(void* p_a, void* p_b, sUnk0x50b380* p_c); // hullquery.cpp (stub)

	unsigned short* m_unk0x00; // 0x00
	int m_unk0x04;             // 0x04
	cUnk0x4fb040 m_mesh;       // 0x08
	sVec3 m_unk0x18;           // 0x18 box centre
	sVec3 m_unk0x24;           // 0x24 box half extents
	sVec3 m_unk0x30[8];        // 0x30 corners (the first four for a flat box)
	int m_unk0x90;             // 0x90 number of corners (8, or 4 for a flat box)
	// 0x94 - 0xb4 is cleared by FUN_00508e50 and built by FUN_00508ee0
	union {
		int m_unk0x94[8];
		struct {
			unsigned int m_unk0x94_mask; // 4 = x, 2 = y, 1 = z is a long axis
			int m_unk0x98;               // number of long axes
			sVec3 m_unk0x9c;             // box minimum
			sVec3 m_unk0xa8;             // box maximum
		};
	};
	float m_unk0xb4[4][2];     // 0xb4 corners of a flat box in its plane
	char m_unk0xd4[0x2c];      // 0xd4
};

// The model (cUnk0x4d7bc0 = cUnk0x4fa8f0), its geometry (cUnk0x4f9100, called cUnk0x4fa930 here
// before) and node list (cUnk0x4fa5e0) are declared in collisionbody.h.

// Bits of cUnk0x4d7eb0::m_unk0x88 as cUnk0x4fa5e0::FUN_004fa7f0 writes them.
struct sUnk0x88Bits {
	unsigned int m_index : 31;
	unsigned int m_fixed : 1;
};

#endif // HULLMODEL_H
