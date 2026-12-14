// This unit's pi (maths.h's g_pi is made an alias of it: one copy in .rdata, rule D3).
// UNSURE-NAME (NAME-FIT)
// GLOBAL: LEGORACERS2 0x537068
static const float c_pi = 3.1415927f;
#define LR2_UNIT_PI c_pi
// NECESSARY name (original unknown): its .bss bucket (rule D10) puts the 2 pi copy after g_defaultPlacement and before
// g_upAxis, as in the original (0x6e4e50); with maths.h's DOUBLE_PI it came first, and the
// one-past-the-end compare in commentaryplayer's 0x4f26b0 (async table + 0x610 = 0x6e4e20) named it.
// UNSURE-NAME (NAME-FIT)
// GLOBAL: LEGORACERS2 0x6e4e50
static const float c_gvTau = c_pi * 2.0f;
#define LR2_UNIT_TWOPI c_gvTau

#include "speedconv.h"
#include "maths.h"
#include "globalvecs.h"

// Compilation unit 0x4f4910 - 0x4f4a00. It holds no functions, only compiler-generated dynamic
// initialisers (not annotated):
//   0x4f4910 / 0x4f4920  this unit's copy of DOUBLE_PI (0x6e4e50), from maths.h
//   0x4f4930 / 0x4f4940  g_defaultPosition = (0, 0, 7)
//   0x4f4960 / 0x4f4970  g_upAxis = (0, 1, 0)
//   0x4f4990 / 0x4f49a0  g_defaultPlacement, built from the two vectors
// g_defaultPosition and g_upAxis are read by 0x4b57fe, 0x4d0c94 and 0x4f26b0 (a default offset
// and the up vector?). g_defaultPlacement is not referenced by any code.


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

// UNSURE-NAME (NAME-FIT)
// GLOBAL: LEGORACERS2 0x6e4e20
Vector g_defaultPosition = Vector(0.0f, 0.0f, 7.0f);

// NECESSARY name (original unknown): the suffix puts this after g_defaultPlacement in .bss (rule D10), as in the original.
// UNSURE-NAME (NAME-FIT)
// GLOBAL: LEGORACERS2 0x6e4e58
Vector g_upAxis = Vector(0.0f, 1.0f, 0.0f);

// UNSURE-NAME (NAME-FIT)
// GLOBAL: LEGORACERS2 0x6e4e30
sUnk0x6e4e30 g_defaultPlacement = sUnk0x6e4e30(g_defaultPosition, g_upAxis);
