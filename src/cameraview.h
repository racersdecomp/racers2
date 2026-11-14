#ifndef CAMERAVIEW_H
#define CAMERAVIEW_H

#include "maths.h"

// Provisional declaration of the camera at g_unk0x679ef0, merged from what the model unit
// (frustum test, distance) and the overlay unit (current viewport) use. The camera worker's
// camera.h (cCamera, with this frustum as sCameraFrustum) replaces this header when it lands.

// View frustum of the camera: plane normals and a point on each plane. The name is a guess.
class cFrustum {
public:
	int FUN_004a74b0(const sVec3* p_pos, float p_radius); // model.cpp

	sVec3 m_normals[6];  // 0x00
	sVec3 m_points[6];   // 0x48
	sVec3* m_normalsEnd; // 0x90
	int m_count;         // 0x94
};

// The camera / viewport state at 0x679ef0.
struct sUnk0x679ef0 {
	float FUN_004ba370(const sVec3* p_pos); // distance to p_pos

	char m_unk0x00[0x1c8];
	int m_viewport;              // 0x1c8 current viewport, -1 = none
	int m_unk0x1cc;              // 0x1cc
	char m_unk0x1d0[0x270 - 0x1d0];
	cFrustum m_frustum;          // 0x270 world space
};

extern sUnk0x679ef0* g_unk0x679ef0;

#endif // CAMERAVIEW_H
