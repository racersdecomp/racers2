#ifndef HULLHITS_H
#define HULLHITS_H

#include "collisiongrid.h"
#include "hullmodel.h"
#include "vec3.h"

class scOBox;

// The contact features a hull search (sphere, ray or box against the triangles of a cell list)
// collects (code in hulltriangle.cpp, 0x50b490 on). The search object lives on the stack of the
// callers in hullgeom.cpp; the names are guesses. Three kinds of feature are kept, each with a
// slot array (a pointer when the slot is in use, otherwise the index of the next free slot, -1 ends
// the list) and the contact record that goes with each slot.

// Projection of the triangle and the box on one separating axis candidate. SIZE 0x18
struct sSatAxis {
	inline int Separated();                                                                                    // 1 when the extents miss (UNSURE-NAME)
	inline int EdgeAxis(const Vector* p_a, const Vector* p_b, float p_radius, const Vector* p_p, const Vector* p_q); // axis = a x b (UNSURE-NAME)

	inline int BoxAxis(const Vector* p_axis, float p_radius, const Vector* p_p, float p_d1, float p_d2);

	Vector m_axis;    // 0x00
	float m_min;     // 0x0c extent of the triangle along the axis
	float m_max;     // 0x10
	float m_radius;  // 0x14 extent of the box
};

// An edge feature: its two end vertices and the (up to two) triangles that share it. SIZE 0x10
struct scEdge {
	int ComputeDepthAndNormal(scOBox* p_box, cCollisionInfo* p_out);

	const sHullVertex* m_a;   // 0x00
	const sHullVertex* m_b;   // 0x04
	const scTriangle* m_c; // 0x08
	const scTriangle* m_d; // 0x0c
};

// One contact record of the hull search: cCollisionInfo's layout (0x4c) without its constructor, so scColl stays an
// aggregate and the big stack object is built without element-ctor loops. Measured both ways:
// PS2 scShape::Intersect(scSphere&) (0x262280) and Intersect(scOBox&) (0x262b80) emit no element ctors for scColl
// while cCollisionInfo's array in scCollisionManager does (0x228cb0); on PC, typing the three arrays cCollisionInfo
// drops 0x4f97f0 / 0x4f9d50 98.87 -> 27 (frame 0x1abc -> 0x1aa0) and inlines the out-of-line
// RemoveSpuriousCollisions 0x4f9cb0 away (op166). VC6 refuses a union with a class-type member (C2620).
// A distinct record type, not a twin (op176, PS2 disassembly): cCollisionInfo has a (empty) constructor - the PS2
// scCollisionManager ctor runs an empty 0x4c-stride element loop over its 0x100 records (0x228cc8..0x228cdc) -
// while scShape::Intersect(scSphere&) builds its scColl at sp+0xb0 with no loop, only the head stores (0x262378).
// So the record held ctor-free 3-float members: written here with the plain sVec3 (vec3.h), the same type as the
// terrain tile corners and the occlusion box corners (op177: byte-neutral, 0 score changes over the whole build).
// The hull code still reaches the record as cCollisionInfo (the Add*Collision slot allocators return it as one,
// ProcessContacts copies it as one): every write uses Vector operations (*=, AddScaled, GetLengthSquared,
// FindCollisionDepth(Vector&)) and PS2 RemoveSpuriousCollisions takes cCollisionInfo*, so the view at that boundary
// stays. A named inline accessor instead of those casts costs inliner budget (op166: 0x4f97f0 43.87, 0x4f9d50
// 54.75, 0x50ba00 94.04). The PS2 scColl member list is not in the debug info: name and member type are ours.
// UNSURE-NAME UNSURE-TYPE
// SIZE 0x4c
struct sCollisionInfoSlot {
	sVec3 m_pointA;             // 0x00
	sVec3 m_normal;             // 0x0c
	sVec3 m_depthDir;           // 0x18
	float m_depth;              // 0x24
	cAtomPhysics* m_objects[2]; // 0x28
	sVec3 m_relVel;             // 0x30
	sVec3 m_pointB;             // 0x3c
	unsigned short m_flags;     // 0x48
	unsigned short m_featureFlags; // 0x4a UNSURE-NAME
};

// PS2 scColl (scTriangle.cpp: AddPointCollision, FindCoplanarPlane).
// SIZE 0x1a9c
struct scColl {
	cCollisionInfo* AddPointCollision(const sHullVertex* p_v);                 // a new vertex feature, 0 if there is one already or no room
	cCollisionInfo* AddEdgeCollision(sHullVertex* p_a, sHullVertex* p_b, const scTriangle* p_tri); // PS2 AddEdgeCollision(const scVertex*, const scVertex*, const scTriangle*) (multidef: inline in hulltriangle.cpp)
	int FindEdgeWithPoint(const sHullVertex* p_v) const;                 // PS2 FindEdgeWithPoint(const scVertex*) const: edge slot that has p_v as an end, -1
	int FindPoint(const sHullVertex* p_v) const;                         // PS2 FindPoint(const scVertex*) const: vertex slot of p_v, -1
	void FreeEdge(int p_i);                                              // free edge slot p_i (UNSURE-NAME; PS2 frees inline, no symbol)
	void FreeEdgeCollision(cCollisionInfo* p_rec);                  // free the edge slot whose contact record is p_rec (inline; UNSURE-NAME)
	int FindPlaneWithEdge(sHullVertex* p_a, sHullVertex* p_b);     // triangle slot that has p_a or p_b as a vertex, -1
	int FindEdge(sHullVertex* p_a, sHullVertex* p_b);     // edge slot of the edge a - b, -1
	void DeleteEdgeLinks(sHullVertex* p_a, sHullVertex* p_b);            // free the vertex slots of a and b (UNSURE-NAME; PS2 inlines it: two FindPoint)
	int FindPlaneWithPoint(const sHullVertex* p_v) const;                // PS2 FindPlaneWithPoint(const scVertex*) const: triangle slot that has p_v as a vertex, -1
	int FindCoplanarPlane(const Vector& p_normal) const;           // triangle slot whose normal is nearly p_normal, -1
	void RemoveSpuriousCollisions(cCollisionInfo* p_contacts, int& p_count); // drops contacts on the front side that another contact opposes (this unused)
	void DeletePlaneLinks(const scTriangle* p_tri);                  // drop the vertex and edge features of a triangle's corners
	cCollisionInfo* AddPlaneCollision(const scTriangle* p_tri);          // PS2 AddPlaneCollision(const scTriangle*) (multidef, inline in hulltriangle.cpp)

	scEdge m_edges[0x20]; // 0x000
	const sHullVertex* m_verts[0x20]; // 0x200
	const scTriangle* m_tris[0x10]; // 0x280
	int m_freeHeads[3];        // 0x2c0 free list heads of the edge, vertex and triangle slots (-1) (UNSURE-NAME)
	scOBox* m_box;        // 0x2cc the box being tested (0 for a sphere)
	sCollisionInfoSlot m_recsC[0x20];     // 0x2d0 contacts of the edge slots
	sCollisionInfoSlot m_recsA[0x10];     // 0xc50 contacts of the triangle slots
	sCollisionInfoSlot m_recsB[0x20];     // 0x1110 contacts of the vertex slots
	int m_numA;                 // 0x1a90 triangles
	int m_numC;                 // 0x1a94 edges
	int m_numB;                 // 0x1a98 vertices
};

inline int AddSphereFaceContact(const scTriangle* p_tri, const Vector* p_normal, float p_radius, const Vector* p_centre, float p_dist, scColl* p_hits); // UNSURE-NAME
inline int AddSphereEdgeContact(const scTriangle* p_tri, const scSphere* p_sphere, sHullVertex* p_a, sHullVertex* p_b, const Vector* p_unused2, sHullVertex* p_unused3, float p_t, scColl* p_hits); // UNSURE-NAME

#endif // HULLHITS_H
