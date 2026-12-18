#ifndef CULLINGPLANES_H
#define CULLINGPLANES_H

#include "maths.h"

// PS2 cCullingPlanes (methods in Models.cpp): six planes (normal, point) plus the end of the used normals and a
// count. The camera keeps one in camera space (0x1d8) and one in world space (0x270); cOcclusionDeterminer one in
// terrain space (occlusion.h, five planes used).
// SIZE 0x98
struct cCullingPlanes {
	cCullingPlanes() : m_normalsEnd(m_points), m_count(6) {}

	// PS2 header inline (multidef).
	// FUNCTION: LEGORACERS2 0x4a74b0
	int IsSphereClipped(const Vector* p_pos, float p_radius)
	{
		for (Vector* normal = m_normals; normal < m_normalsEnd; normal++) {
			Vector* point = normal + 6;
			float dist = (p_pos->m_x - point->m_x) * normal->m_x;
			dist += (p_pos->m_y - point->m_y) * normal->m_y;
			dist += (p_pos->m_z - point->m_z) * normal->m_z;
			if (dist < p_radius) {
				return 1;
			}
		}

		return 0;
	}

	// PS2 header inline (multidef in several PS2 TUs). Inlined where called directly; called out of line
	// through cCamera::FUN_inline_SphereVisible (nested share, notes/workers/ool1.md). The out-of-line copy
	// follows its first caller, cObject::IsVisible.
	// FUNCTION: LEGORACERS2 0x4aa730
	int IsSphereInside(const Vector* p_pos, float p_radius)
	{
		p_radius = -p_radius;
		for (Vector* normal = m_normals; normal < m_normalsEnd; normal++) {
			Vector* point = normal + 6;
			float nx = normal->m_x;
			if ((p_pos->m_z - point->m_z) * normal->m_z +
					((p_pos->m_y - point->m_y) * normal->m_y + (p_pos->m_x - point->m_x) * nx) <=
				p_radius) {
				return 0;
			}
		}

		return 1;
	}

	// PS2 cCullingPlanes::IsPointInside (Object Rendering.cpp): 1 when p_pos is inside every plane (p_outcode = 0),
	// else 0 with p_outcode = the bit of the first plane it is behind.
	int IsPointInside(const Vector* p_pos, int& p_outcode)
	{
		for (int i = 0; i < m_count; i++) {
			const Vector* normal = &m_normals[i];
			const Vector* point = &m_points[i];
			float d = (p_pos->m_z - point->m_z) * normal->m_z +
					  ((p_pos->m_x - point->m_x) * normal->m_x + (p_pos->m_y - point->m_y) * normal->m_y);
			if (*(unsigned int*) &d & 0x80000000) {
				p_outcode = 1 << i;
				return 0;
			}
		}

		p_outcode = 0;
		return 1;
	}


	// Both arrays are Vector[6] (PS2 cCullingPlanes Normals/Positions). In cCamera's ctor (0x4b9e40) the nested
	// inline share covers the m_normals iterator (empty ctor, folded away) but not m_points (I2), so only
	// m_points gets the vector constructor iterator (hdm2).
	Vector m_normals[6]; // 0x00
	Vector m_points[6]; // 0x48
	Vector* m_normalsEnd; // 0x90 end of m_normals
	int m_count;        // 0x94
};

#endif // CULLINGPLANES_H
