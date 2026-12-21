#ifndef BEZIER_H
#define BEZIER_H

#include "Engine/Core/maths.h"

// Factorial n! as a float (1.0 for n < 1). cdecl, int arg, float result in st(0).
float Factorial(int p_n);

// Bezier curve through p_count control points (Bernstein sum, degree p_count - 1):
// *p_out = sum over i of C(n,i) * t^i * (1-t)^(n-i) * p_points[i]. cdecl, void.
void GetBezierPoint(const Vector* p_points, int p_count, float p_t, Vector& p_out); // PS2 GetBezierPoint(const Vector*, int, float, Vector&)

#endif
