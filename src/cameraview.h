#ifndef CAMERAVIEW_H
#define CAMERAVIEW_H

#include "maths.h"

// Provisional declaration of the camera at g_unk0x679ef0, merged from what the model units
// (frustum tests, distance) and the overlay unit (current viewport) use. The camera worker's
// camera.h (cCamera, with this frustum as sCameraFrustum) replaces this header when it lands.

// View frustum of the camera: plane normals and a point on each plane. The name is a guess.
class cFrustum {
public:
	int FUN_004a74b0(const sVec3* p_pos, float p_radius); // model.cpp
	int FUN_004aa730(const sVec3* p_pos, float p_radius); // objectrender.cpp

	// Inline copy of FUN_004aa730 (used by cModel::FUN_004a9680).
	int FUN_inline_IsVisible(const sVec3* p_pos, float p_radius)
	{
		p_radius = -p_radius;
		for (sVec3* normal = m_normals; normal < m_normalsEnd; normal++) {
			sVec3* point = normal + 6;
			if ((p_pos->m_z - point->m_z) * normal->m_z +
					((p_pos->m_x - point->m_x) * normal->m_x + (p_pos->m_y - point->m_y) * normal->m_y) <=
				p_radius) {
				return 0;
			}
		}

		return 1;
	}

	// Bit of the first plane p_pos is behind, 0 if it is inside.
	int FUN_inline_Outcode(const sVec3* p_pos)
	{
		for (int i = 0; i < m_count; i++) {
			const sVec3* normal = &m_normals[i];
			const sVec3* point = &m_points[i];
			float d = (p_pos->m_z - point->m_z) * normal->m_z +
					  ((p_pos->m_x - point->m_x) * normal->m_x + (p_pos->m_y - point->m_y) * normal->m_y);
			if (*(unsigned int*) &d & 0x80000000) {
				return 1 << i;
			}
		}

		return 0;
	}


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
