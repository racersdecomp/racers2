#include "speedconv.h"
#include "maths.h"

// link order: unit starts at 0x4f8e00
// Compilation unit 0x4f8e00 - 0x4f90c0. It holds no functions, only compiler-generated dynamic
// initialisers (not annotated; each is a 5-byte jmp thunk followed by the body):
//   0x4f8e00 / 0x4f8e10  this unit's copy of DOUBLE_PI (0x6f0940), from maths.h
//   0x4f8e20 - 0x4f8f10  eight globals whose constructors do nothing (bodies are a single ret)
//   0x4f8f20 / 0x4f8f30  g_unk0x6ef6e0e, the eight corners of a cube of half-size 1
//   0x4f9040             g_unk0x6e66d0_1788 = (0, 0, 0)
//   0x4f9070             g_unk0x6f9948_268 = (0, 0, 0, 1)

// Object with a constructor that does nothing, so that its global gets a dynamic initialiser. A class with a
// constructor is 8-aligned here, so each 0x9004 hole is 4 bytes of padding plus a 3072 x 12 object.
// Layout fit (UNVERIFIED, notes/layout_rules.md 7.4): eight arrays reproduce the original .bss (0x6e4ed0..0x6f9964,
// size 0x14a94) and the eight ret-only initialisers, but the split of the holes over the arrays, the element counts
// and the names are a fit, not a finding: lay9's write watches show these bytes are never written at runtime, so no
// split can be observed. The names only give the D10 order (g_unk0x6e54d0_xZo lands at 0x6e5ad0; the address in
// the name is stale).
struct sUnk0x4f8e30 {
	sUnk0x4f8e30() {}
	float m_x, m_y, m_z;
};

sUnk0x4f8e30 g_unk0x6e4ed0_2668[256];
sUnk0x4f8e30 g_unk0x6e54d0_xZo[256];
sUnk0x4f8e30 g_unk0x6e66e0_rYy[3072];
sUnk0x4f8e30 g_unk0x6ef740_1017[128];
sUnk0x4f8e30 g_unk0x6efd40_7[128];
sUnk0x4f8e30 g_unk0x6f0340_WZo[128];
sUnk0x4f8e30 g_unk0x6f0948_1016[3072];
sUnk0x4f8e30 g_unk0x6f9958_QWz[1];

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
sUnk0x4f8f30 g_unk0x6ef6e0e;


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
sVec3Init g_unk0x6e66d0_1788(0.0f, 0.0f, 0.0f);

// GLOBAL: LEGORACERS2 0x6f9948
sVec4Init g_unk0x6f9948_268 = sVec4Init(sVec3Init(0.0f, 0.0f, 0.0f), 1.0f);
