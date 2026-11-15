// Placeholders for code and data that belong to other units, used by lightning.cpp (worker u22).
// Remove an entry when the real definition arrives.

#include "lightning.h"
#include <math.h>

// STUB: LEGORACERS2 0x4c0770
// Creates a material from a description and returns its id (renderer unit, not decompiled yet).
int cLightningRenderer::FUN_004c0770(const sLightningMaterial* p_desc, int p_unk)
{
	return 0;
}

// STUB: LEGORACERS2 0x50d890
// Bezier curve through p_count control points: sum of C(n-1,i) t^i (1-t)^(n-1-i) * point[i]. Written
// from the decompilation (factorials and pow), the exact operand order is not checked.
void FUN_0050d890(const sVec3* p_points, int p_count, float p_t, sVec3* p_out)
{
	p_out->m_x = 0.0f;
	p_out->m_y = 0.0f;
	p_out->m_z = 0.0f;
	int n = p_count - 1;
	double binomial = 1.0;
	for (int i = 0; i < p_count; i++) {
		double weight = binomial * pow((double) p_t, (double) i) * pow((double) (1.0f - p_t), (double) (n - i));
		p_out->m_x = (float) (weight * p_points[i].m_x + p_out->m_x);
		p_out->m_y = (float) (weight * p_points[i].m_y + p_out->m_y);
		p_out->m_z = (float) (weight * p_points[i].m_z + p_out->m_z);
		binomial = binomial * (double) (n - i) / (double) (i + 1);
	}
}

// Shared sine table (256 entries) and its "built" flag; unannotated placeholders.
float g_unk0x578cc0[0x100];
int g_unk0x5790c0;
