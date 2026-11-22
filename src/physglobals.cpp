#include "maths.h"

// link order: unit starts at 0x4f8e00
// Compilation unit 0x4f8e00 - 0x4f90c0. It holds no functions, only compiler-generated dynamic
// initialisers (not annotated; each is a 5-byte jmp thunk followed by the body):
//   0x4f8e00 / 0x4f8e10  this unit's copy of g_twoPi (0x6f0940), from maths.h
//   0x4f8e20 - 0x4f8f20  nine globals whose constructors do nothing (bodies are a single ret)
//   0x4f8f30             g_unk0x6ef6e0, the eight corners of a cube of half-size 1
//   0x4f9040             g_unk0x6e66d0 = (0, 0, 0)
//   0x4f9070             g_unk0x6f9948 = (0, 0, 0, 1)

// Object with a constructor that does nothing, so that its global gets a dynamic initialiser.
struct sUnk0x4f8e30 {
	sUnk0x4f8e30() {}
	int m_unused;
};

sUnk0x4f8e30 g_unk0x4f8e30_0;
sUnk0x4f8e30 g_unk0x4f8e30_1;
sUnk0x4f8e30 g_unk0x4f8e30_2;
sUnk0x4f8e30 g_unk0x4f8e30_3;
sUnk0x4f8e30 g_unk0x4f8e30_4;
sUnk0x4f8e30 g_unk0x4f8e30_5;
sUnk0x4f8e30 g_unk0x4f8e30_6;
sUnk0x4f8e30 g_unk0x4f8e30_7;
sUnk0x4f8e30 g_unk0x4f8e30_8;

// SIZE 0x60
struct sUnk0x4f8f30 {
	sUnk0x4f8f30()
	{
		m_corners[0][0] = -1.0f; m_corners[0][1] = -1.0f; m_corners[0][2] = -1.0f;
		m_corners[1][0] = 1.0f; m_corners[1][1] = -1.0f; m_corners[1][2] = -1.0f;
		m_corners[2][0] = 1.0f; m_corners[2][1] = -1.0f; m_corners[2][2] = 1.0f;
		m_corners[3][0] = -1.0f; m_corners[3][1] = -1.0f; m_corners[3][2] = 1.0f;
		m_corners[4][0] = -1.0f; m_corners[4][1] = 1.0f; m_corners[4][2] = -1.0f;
		m_corners[5][0] = 1.0f; m_corners[5][1] = 1.0f; m_corners[5][2] = -1.0f;
		m_corners[6][0] = 1.0f; m_corners[6][1] = 1.0f; m_corners[6][2] = 1.0f;
		m_corners[7][0] = -1.0f; m_corners[7][1] = 1.0f; m_corners[7][2] = 1.0f;
	}

	float m_corners[8][3]; // 0x00
};

// GLOBAL: LEGORACERS2 0x6ef6e0
sUnk0x4f8f30 g_unk0x6ef6e0;


struct sVec3Init : public Vector {
	sVec3Init(float p_x, float p_y, float p_z)
	{
		m_x = p_x;
		m_y = p_y;
		m_z = p_z;
	}
};

struct sVec4Init {
	sVec4Init(const Vector& p_v, float p_w)
	{
		m_v = p_v;
		m_w = p_w;
	}

	Vector m_v; // 0x00
	float m_w; // 0x0c
};

// GLOBAL: LEGORACERS2 0x6e66d0
sVec3Init g_unk0x6e66d0(0.0f, 0.0f, 0.0f);

// GLOBAL: LEGORACERS2 0x6f9948
sVec4Init g_unk0x6f9948 = sVec4Init(sVec3Init(0.0f, 0.0f, 0.0f), 1.0f);
