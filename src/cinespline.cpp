#include "cineslot.h"

#include "maths.h"

// 0x45daf0 (jmp thunk) / 0x45db00: dynamic initialiser of this unit's copy of g_twoPi, from
// maths.h. Not annotated.

// GLOBAL: LEGORACERS2 0x532568
const float c_cineSplineA = 7.0f;
// -7.0 at 0x53256c: not annotated - other units' -7.0f literals resolve to the same address (pooled, D2).
const float c_cineSplineB = -7.0f;

// FUNCTION: LEGORACERS2 0x45db10
sVec3* cUnk0x45dc40::FUN_0045db10(float p_t)
{
	int unused;
	if (m_unk0x10 != 0) {
		FUN_0045db50();
	}
	sCineSpline* spline = m_unk0x00;
	float sxl = spline->m_length;
	spline->FUN_004d1d90(&m_unk0x04, sxl * p_t, (int*) &unused);
	return &m_unk0x04;
}

// FUNCTION: LEGORACERS2 0x45db50
void cUnk0x45dc40::FUN_0045db50()
{
	int n = m_unk0x00->m_count;
	sMatrix33 m = *m_unk0x20->VTable0x18();
	sVec3* p = m_unk0x20->VTable0x14();
	float y = p->m_y + 2.0f;
	float z = p->m_z;
	float f = 2.0f - m.m_m[1][2] * c_cineSplineA;
	sVec3* point = reinterpret_cast<sVec3*>(reinterpret_cast<char*>(m_unk0x00->m_points) + (n - 1) * 0x20);
	m.m_m[2][2] = m.m_m[2][2] * c_cineSplineB;
	point->m_x = m.m_m[0][2] * c_cineSplineB + p->m_x;
	point->m_y = f + y;
	point->m_z = z + m.m_m[2][2];
	m_unk0x00->FUN_004d1aa0(n - 2, 1.0f, 0, 1);
	m_unk0x00->FUN_004d1a70();
}

// FUNCTION: LEGORACERS2 0x45dc40
void cUnk0x45dc40::FUN_0045dc40(cObject* p_spline)
{
	sCineSpline* spline = (sCineSpline*) p_spline;
	m_unk0x00 = spline;
	spline->FUN_004d1a20();
}

// FUNCTION: LEGORACERS2 0x45dc60
float cUnk0x45dc40::FUN_0045dc60()
{
	return m_unk0x00->m_length;
}

// FUNCTION: LEGORACERS2 0x45dc70
void cUnk0x45dc40::FUN_0045dc70(sVec3* p_out, float p_t, void* p_unk)
{
	m_unk0x00->FUN_004d1d90(p_out, p_t, (int*) p_unk);
}
