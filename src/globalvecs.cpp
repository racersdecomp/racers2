#include "maths.h"

// Compilation unit 0x4f4910 - 0x4f4a00. It holds no functions, only compiler-generated dynamic
// initialisers (not annotated):
//   0x4f4910 / 0x4f4920  this unit's copy of g_twoPi (0x6e4e50), from maths.h
//   0x4f4930 / 0x4f4940  g_unk0x6e4e20 = (0, 0, 7)
//   0x4f4960 / 0x4f4970  g_unk0x6e4e58nx = (0, 1, 0)
//   0x4f4990 / 0x4f49a0  g_unk0x6e4e30, built from the two vectors
// g_unk0x6e4e20 and g_unk0x6e4e58nx are read by 0x4b57fe, 0x4d0c94 and 0x4f26b0 (a default offset
// and the up vector?). g_unk0x6e4e30 is not referenced by any code.

// Vector with a constructor, so that the globals get dynamic initialisers.
struct sVec3Init : public sVec3 {
	sVec3Init(float p_x, float p_y, float p_z)
	{
		m_x = p_x;
		m_y = p_y;
		m_z = p_z;
	}
};

// SIZE 0x20
struct sUnk0x6e4e30 {
	sUnk0x6e4e30(const sVec3& p_a, const sVec3& p_b)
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

	sVec3 m_unk0x00;  // 0x00
	sVec3 m_unk0x0c;  // 0x0c
	float m_unk0x18;  // 0x18 not initialised
	sFlags m_unk0x1c; // 0x1c
};

// GLOBAL: LEGORACERS2 0x6e4e20
sVec3Init g_unk0x6e4e20 = sVec3Init(0.0f, 0.0f, 7.0f);

// match-only name: the suffix puts this after g_unk0x6e4e30 in .bss (rule D10), as in the original.
// GLOBAL: LEGORACERS2 0x6e4e58
sVec3Init g_unk0x6e4e58nx = sVec3Init(0.0f, 1.0f, 0.0f);

// GLOBAL: LEGORACERS2 0x6e4e30
sUnk0x6e4e30 g_unk0x6e4e30 = sUnk0x6e4e30(g_unk0x6e4e20, g_unk0x6e4e58nx);
