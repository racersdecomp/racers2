#include "speedconv.h"
#include "cineslot.h"

#include "maths.h"
#include "cinematiccamera.h"
#include "gameflow.h"


// FUNCTION: LEGORACERS2 0x45db10
Vector* cCinematicSpline::GetPoint(float p_t)
{
	int unused;
	if (m_isLastCPAttached != 0) {
		SetLastCPPosition();
	}
	sCineSpline* spline = m_spline;
	float sxl = spline->m_length;
	spline->GetPointAtDistance(m_point, sxl * p_t, unused);
	return &m_point;
}

// FUNCTION: LEGORACERS2 0x45db50
void cCinematicSpline::SetLastCPPosition()
{
	int n = m_spline->m_count;
	Matrix m = *m_lastCPPhysics->GetMatrix();
	Vector pos = *m_lastCPPhysics->GetPos();
	sCineSpline* spline = m_spline;
	int last = n - 1;
	pos.m_y += 2.0f;
	Vector dir;
	dir.Set(m.Get(2), m.Get(5), m.Get(8));
	float ox = dir.m_x * -7.0f;
	float oy = 2.0f - dir.m_y * 7.0f;
	float oz = dir.m_z * -7.0f;
	Vector off;
	off.Set(ox, oy, oz);
	pos += off;
	spline->m_points[last].m_pos = pos;
	spline->CalculateCurveLength(last - 1, 1.0f, 0, 1);
	spline->ReCalculateSplineLength();
}

// FUNCTION: LEGORACERS2 0x45dc40
void cCinematicSpline::SetSpline(cObject* p_spline)
{
	sCineSpline* spline = (sCineSpline*) p_spline;
	m_spline = spline;
	spline->CalculateSplineLength();
}

// FUNCTION: LEGORACERS2 0x45dc60
float cCinematicSpline::GetLength()
{
	return m_spline->m_length;
}

// FUNCTION: LEGORACERS2 0x45dc70
void cCinematicSpline::GetDirection(Vector* p_out, float p_t, int* p_cp)
{
	m_spline->GetPointAtDistance(*p_out, p_t, *p_cp);
}
