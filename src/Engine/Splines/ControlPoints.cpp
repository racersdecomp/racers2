// PS2 ControlPoints.cpp: no functions, only the default spline control point data (DefaultPosition,
// DefaultNormal, DefaultSplineCPInit). With these names and maths.h's TWOPI the .bss hash walk
// (rule D10) gives the original order 0x6e4e20 / 0x6e4e30 / 0x6e4e50 (2 pi) / 0x6e4e58.

#include "Engine/Core/Speed Conversion.h"
#include "Engine/Core/maths.h"
#include "Engine/Splines/ControlPoints.h"

// Compilation unit 0x4f4910 - 0x4f4a00. It holds no functions, only compiler-generated dynamic
// initialisers (not annotated):
//   0x4f4910 / 0x4f4920  this unit's copy of TWOPI (0x6e4e50), from maths.h
//   0x4f4930 / 0x4f4940  DefaultPosition = (0, 0, 7)
//   0x4f4960 / 0x4f4970  DefaultNormal = (0, 1, 0)
//   0x4f4990 / 0x4f49a0  DefaultSplineCPInit, built from the two vectors
// DefaultPosition and DefaultNormal are read by 0x4b57fe, 0x4d0c94 and 0x4f26b0. DefaultSplineCPInit is
// not referenced by any code.


// SIZE 0x20
struct sUnk0x6e4e30 {
	sUnk0x6e4e30(const Vector& p_a, const Vector& p_b)
	{
		m_unk0x00 = p_a;
		m_unk0x0c = p_b;
		m_unk0x1c.m_bit0 = 0;
		m_unk0x1c.m_rest = 0;
	}

	struct sFlags {
		unsigned int m_bit0 : 1;
		unsigned int m_rest : 31;
	};

	Vector m_unk0x00;  // 0x00
	Vector m_unk0x0c;  // 0x0c
	float m_unk0x18;  // 0x18 not initialised
	sFlags m_unk0x1c; // 0x1c
};

// GLOBAL: LEGORACERS2 0x6e4e20
Vector DefaultPosition = Vector(0.0f, 0.0f, 7.0f);

// GLOBAL: LEGORACERS2 0x6e4e58
Vector DefaultNormal = Vector(0.0f, 1.0f, 0.0f);

// GLOBAL: LEGORACERS2 0x6e4e30
sUnk0x6e4e30 DefaultSplineCPInit = sUnk0x6e4e30(DefaultPosition, DefaultNormal);
