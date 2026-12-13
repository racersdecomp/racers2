#include "speedconv.h"
#include "cineslot.h"

#include "maths.h"
#include "cinematiccamera.h"
#include "gameflow.h"

// 0x45daf0 (jmp thunk) / 0x45db00: dynamic initialiser of this unit's copy of DOUBLE_PI, from
// maths.h. Not annotated.


// FUNCTION: LEGORACERS2 0x45db10
Vector* cCinematicSpline::GetPoint(float p_t)
{
	int unused;
	if (m_unk0x10 != 0) {
		SetLastCPPosition();
	}
	sCineSpline* spline = m_unk0x00;
	float sxl = spline->m_length;
	spline->GetPointAtDistance(m_unk0x04, sxl * p_t, *((int*) &unused));
	return &m_unk0x04;
}

// FUNCTION: LEGORACERS2 0x45db50
void cCinematicSpline::SetLastCPPosition()
{
	int n = m_unk0x00->m_count;
	Matrix m = *m_unk0x20->GetMatrix();
	Vector pos = *m_unk0x20->GetPos();
	sCineSpline* spline = m_unk0x00;
	int last = n - 1;
	pos.m_y += 2.0f;
	Vector dir;
	dir.FUN_inline_Set(m.FUN_inline_Get(2), m.FUN_inline_Get(5), m.FUN_inline_Get(8));
	float ox = dir.m_x * -7.0f;
	float oy = 2.0f - dir.m_y * 7.0f;
	float oz = dir.m_z * -7.0f;
	Vector off;
	off.FUN_inline_Set(ox, oy, oz);
	pos += off;
	*reinterpret_cast<Vector*>(reinterpret_cast<char*>(spline->m_points) + last * 0x20) = pos;
	spline->CalculateCurveLength(last - 1, 1.0f, 0, 1);
	spline->ReCalculateSplineLength();
}

// FUNCTION: LEGORACERS2 0x45dc40
void cCinematicSpline::SetSpline(cObject* p_spline)
{
	sCineSpline* spline = (sCineSpline*) p_spline;
	m_unk0x00 = spline;
	spline->CalculateSplineLength();
}

// FUNCTION: LEGORACERS2 0x45dc60
float cCinematicSpline::GetLength()
{
	return m_unk0x00->m_length;
}

// FUNCTION: LEGORACERS2 0x45dc70
void cCinematicSpline::GetDirection(Vector* p_out, float p_t, void* p_unk)
{
	m_unk0x00->GetPointAtDistance(*p_out, p_t, *((int*) p_unk));
}
