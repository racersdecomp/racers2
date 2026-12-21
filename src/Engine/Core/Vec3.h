#ifndef VEC3_H
#define VEC3_H

// A plain x, y, z triple with no constructor, for arrays that must be built without the vector constructor iterator:
// the terrain tile corners (Terrain Generic.h), CompareGridToFrustum's static box corners (Terrain Oclusion.cpp) and scColl's
// contact records (Hull Hits.h). Each is handed to a Vector API (GetVertexPos, SetupCorners, cCollisionInfo) as a
// Vector view. PS2 has no such type in its debug info (only Vector and MatDiag are 3-float types there).
// UNSURE-NAME UNSURE-TYPE
// SIZE 0xc
struct sVec3 {
	float m_X; // 0x00
	float m_Y; // 0x04
	float m_Z; // 0x08
};

#endif // VEC3_H
