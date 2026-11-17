#include "carbuilderscreen.h"

#include "maths.h"
#include "memmanager.h"
#include "name.h"
#include "carbuilderwheel.h"
#include "carbuilder.h"

#include <stdio.h>
#include <math.h>
#include "light.h"
#include "vec3init.h"
#include "inputstate.h"
#include "mousecursor.h"
#include "display.h"

// ci-ui merge: views of other units forward inline to the real classes.
#include "carbuilder.h"
#include "uniquebricks.h"
#include "carbrickdisplay.h"
inline int cCarBuilderObject::FUN_00401f80(sVec3* p_out, int p_flag) { return ((cCarBuilder*) this)->FUN_00401f80(p_out, p_flag); }
inline void cCarBuilderObject::FUN_00401b80() { ((cCarBuilder*) this)->FUN_00401b80(); }
inline void cCarBuilderObject::FUN_00401ee0() { ((cCarBuilder*) this)->FUN_00401ee0(); }
inline int cCarBuilderPart::FUN_00405cf0(int p_a, int p_b, sVec3* p_out, int p_flag) { return ((cUniqueBricks*) this)->FUN_00405cf0(p_a, p_b, p_out, p_flag); }
#include "minifig.h"
inline void cHudSprite::FUN_0044f570(int p_a) { ((cMiniFig*) this)->FUN_0044f570(p_a); }
inline void cHudSprite::FUN_0044f5d0(int p_a, int p_b) { ((cMiniFig*) this)->FUN_0044f5d0(p_a, p_b); }
inline void cHudSprite::FUN_0044f610(int p_a) { ((cMiniFig*) this)->FUN_0044f610(p_a); }
inline void cHudSprite::FUN_0044f650(int p_a) { ((cMiniFig*) this)->FUN_0044f650(p_a); }
inline void cHudSprite::FUN_0044f690(int p_a) { ((cMiniFig*) this)->FUN_0044f690(p_a); }
inline void cHudSprite::FUN_0044f6e0(int p_a) { ((cMiniFig*) this)->FUN_0044f6e0(p_a); }
inline void cHudView::FUN_0046a8e0(sHudModel* p_model, sHudVec3* p_pos, sQuat* p_rot, int p_a) { ((cCarBrickDisplay*) this)->FUN_0046a8e0((sCarBrickData*) p_model, (sVec3*) p_pos, p_rot, p_a); }
inline void cHudView::FUN_0046a2e0() { ((cCarBrickDisplay*) this)->FUN_0046a2e0(); }
inline void cHudView::FUN_0046a4a0() { ((cCarBrickDisplay*) this)->FUN_0046a4a0(); }
inline void cHudView::FUN_0046a880() { ((cCarBrickDisplay*) this)->FUN_0046a880(); }

// Compilation unit 0x4663c0 - 0x46a240: the car builder front-end screen (class name unknown;
// "Stored wheel models for car builder", "Game Data\Frontend\Ch Builder Bits\blue_peg_tile.tga").
//
// The unit starts with dynamic initialisers: each global with a constructor / non-constant
// initialiser has its own 5-byte jmp thunk (0x4663c0, 0x4663e0, ...) and initialiser (not annotated
// here, listed next to the global). 0x4663d0 is this unit's g_twoPi copy (0x5714d4).

// Small helper types with constructors so that the globals get dynamic initialisers.
struct sCbVec2Init {
	sCbVec2Init(float p_x, float p_y)
	{
		m_x = p_x;
		m_y = p_y;
	}
	float m_x;
	float m_y;
};

struct sCbVec3Init : public sVec3 {
	sCbVec3Init(float p_x, float p_y, float p_z)
	{
		m_x = p_x;
		m_y = p_y;
		m_z = p_z;
	}
};

struct sCbRgbInit {
	sCbRgbInit(unsigned char p_r, unsigned char p_g, unsigned char p_b)
	{
		m_r = p_r;
		m_g = p_g;
		m_b = p_b;
	}
	unsigned char m_r;
	unsigned char m_g;
	unsigned char m_b;
};

struct sCbRgbaInit {
	sCbRgbaInit(unsigned char p_r, unsigned char p_g, unsigned char p_b, unsigned char p_a)
	{
		m_r = p_r;
		m_g = p_g;
		m_b = p_b;
		m_a = p_a;
	}
	unsigned char m_r;
	unsigned char m_g;
	unsigned char m_b;
	unsigned char m_a;
};

// Constants of this unit (.rdata, loaded rather than folded).
// GLOBAL: LEGORACERS2 0x5327ac
const float g_unk0x5327ac = 0.25f;
// GLOBAL: LEGORACERS2 0x5327b0
const float g_unk0x5327b0 = 0.015f;
// GLOBAL: LEGORACERS2 0x5327b4
const float g_unk0x5327b4 = 0.315f;
// GLOBAL: LEGORACERS2 0x5327b8
const float g_unk0x5327b8 = 0.585f;
// GLOBAL: LEGORACERS2 0x5327bc
const float g_unk0x5327bc = 0.5f;
// GLOBAL: LEGORACERS2 0x5327c0
const float g_unk0x5327c0 = 0.615f;
// GLOBAL: LEGORACERS2 0x5327c4
const float g_unk0x5327c4 = 0.36f;
// GLOBAL: LEGORACERS2 0x5327c8
const float g_unk0x5327c8 = 0.365f;
// GLOBAL: LEGORACERS2 0x5327cc
const float g_unk0x5327cc = 0.455f;
// GLOBAL: LEGORACERS2 0x532900
const float g_unk0x532900 = 0.009f;
// GLOBAL: LEGORACERS2 0x532904
const float g_unk0x532904 = 0.055f;
// GLOBAL: LEGORACERS2 0x532908
const float g_unk0x532908 = 0.9f;

// GLOBAL: LEGORACERS2 0x53290c
const float g_unk0x53290c = 0.5f;
// GLOBAL: LEGORACERS2 0x532910
const float g_unk0x532910 = 0.005f;
// GLOBAL: LEGORACERS2 0x532914
const float g_unk0x532914 = 0.71428573f;
// GLOBAL: LEGORACERS2 0x532918
const float g_unk0x532918 = 0.3f;
// GLOBAL: LEGORACERS2 0x53291c
const float g_unk0x53291c = 15.0f;
// GLOBAL: LEGORACERS2 0x532920
const float g_unk0x532920 = 15.0f;
// GLOBAL: LEGORACERS2 0x532924
const float g_unk0x532924 = 30.0f;
// GLOBAL: LEGORACERS2 0x532928
const float g_unk0x532928 = 20.0f;
// GLOBAL: LEGORACERS2 0x53292c
const float g_unk0x53292c = 5.0f;

// 0x532984 (6.0) is shared with other units: used as a literal.
// 0x532988 (1 / 2.2) and 0x53298c (2.2) are literals in FUN_00469c50.

// GLOBAL: LEGORACERS2 0x546b90
float g_unk0x546b90 = 0.5f;

// 0x4663f0
// GLOBAL: LEGORACERS2 0x5715a0
sName24 g_unk0x5715a0 = sName24("noname");

// 0x466410
// GLOBAL: LEGORACERS2 0x57147c
float g_unk0x57147c = 1.0f / g_unk0x546b90;

// 0x466440
// GLOBAL: LEGORACERS2 0x5714a4
float g_unk0x5714a4 = 1.0f / g_unk0x5327ac;

// The table's constructors are inline in this unit (ns3): the original's initialiser 0x466470 inlines the
// first entries and calls the out-of-line copies (0x404100, 0x467380) once the inline budget runs out.
// match-only: the pointer locals below generate no code; they make the inline body big enough that the cut
// falls where the original's does (entry 20: vectors inlined, this constructor called; I1/I5).
// FUNCTION: LEGORACERS2 0x467380
inline sCarBuilderEntry::sCarBuilderEntry(int p_type, const sVec3& p_a, const sVec3& p_b, const sVec3& p_c)
{
	const sVec3* a = &p_a;
	const sVec3* b = &p_b;
	const sVec3* c = &p_c;
	int type = p_type;
	sCarBuilderEntry* self = this;
	self->m_type = type;
	sVec3* da = &self->m_a;
	*da = *a;
	sVec3* db = &self->m_b;
	*db = *b;
	self->m_c = *c;
}

// 0x466470: the dynamic initialiser of the wheel placement table, one entry per chassis of
// g_unk0x546b94 (41): the wheel model index (g_wheelModels), the wheel offset (m_a: x, y, z) and the
// half extents of the wheel box (m_b.x, m_b.z). The last entry keeps the default constructor.
// GLOBAL: LEGORACERS2 0x570e08
sCarBuilderEntry g_unk0x570e08[41] = {
	sCarBuilderEntry(0, sVec3InitCB(0.0f, 0.0f, 0.0f), sVec3InitCB(0.8f, 0.0f, 1.2f), sVec3InitCB(0.0f, 0.0f, 0.0f)),
	sCarBuilderEntry(0, sVec3InitCB(0.0f, -0.05f, 0.0f), sVec3InitCB(0.8f, 0.0f, 0.8f), sVec3InitCB(0.0f, 0.0f, 0.0f)),
	sCarBuilderEntry(0, sVec3InitCB(0.0f, -0.05f, 0.0f), sVec3InitCB(0.8f, 0.0f, 1.2f), sVec3InitCB(0.0f, 0.0f, 0.0f)),
	sCarBuilderEntry(0, sVec3InitCB(0.0f, 0.2f, 0.0f), sVec3InitCB(0.8f, 0.0f, 1.2f), sVec3InitCB(0.0f, -0.1f, 0.0f)),
	sCarBuilderEntry(0, sVec3InitCB(0.0f, -0.05f, 0.0f), sVec3InitCB(0.8f, 0.0f, 0.8f), sVec3InitCB(0.0f, 0.0f, 0.0f)),
	sCarBuilderEntry(0, sVec3InitCB(0.0f, 0.1f, 0.0f), sVec3InitCB(0.8f, 0.0f, 2.0f), sVec3InitCB(0.0f, 0.0f, 0.0f)),
	sCarBuilderEntry(0, sVec3InitCB(0.0f, -0.05f, 0.0f), sVec3InitCB(0.8f, 0.0f, 1.6f), sVec3InitCB(0.0f, 0.0f, 0.0f)),
	sCarBuilderEntry(0, sVec3InitCB(0.0f, 0.0f, 0.0f), sVec3InitCB(1.4f, 0.0f, 1.6f), sVec3InitCB(0.0f, 0.0f, 0.0f)),
	sCarBuilderEntry(9, sVec3InitCB(0.0f, 0.0f, 0.0f), sVec3InitCB(0.8f, 0.0f, 1.5f), sVec3InitCB(0.0f, -0.3f, 0.0f)),
	sCarBuilderEntry(11, sVec3InitCB(0.0f, 0.0f, 0.0f), sVec3InitCB(0.8f, 0.0f, 1.5f), sVec3InitCB(0.0f, -0.4f, 0.0f)),
	sCarBuilderEntry(0, sVec3InitCB(0.0f, 0.0f, 0.0f), sVec3InitCB(0.9f, 0.0f, 1.0f), sVec3InitCB(0.0f, 0.0f, 0.0f)),
	sCarBuilderEntry(12, sVec3InitCB(0.0f, 0.0f, 0.0f), sVec3InitCB(0.8f, 0.0f, 1.5f), sVec3InitCB(0.0f, -0.3f, 0.0f)),
	sCarBuilderEntry(12, sVec3InitCB(0.0f, 0.0f, 0.0f), sVec3InitCB(0.8f, 0.0f, 1.5f), sVec3InitCB(0.0f, -0.3f, 0.0f)),
	sCarBuilderEntry(11, sVec3InitCB(0.0f, 0.0f, 0.0f), sVec3InitCB(0.8f, 0.0f, 1.5f), sVec3InitCB(0.0f, -0.4f, 0.0f)),
	sCarBuilderEntry(10, sVec3InitCB(0.0f, 0.0f, 0.0f), sVec3InitCB(0.8f, 0.0f, 1.5f), sVec3InitCB(0.0f, -0.4f, 0.0f)),
	sCarBuilderEntry(12, sVec3InitCB(0.0f, 0.0f, 0.0f), sVec3InitCB(0.8f, 0.0f, 1.5f), sVec3InitCB(0.0f, -0.3f, 0.0f)),
	sCarBuilderEntry(1, sVec3InitCB(0.0f, 0.2f, 0.0f), sVec3InitCB(1.0f, 0.0f, 1.6f), sVec3InitCB(0.0f, 0.0f, 0.0f)),
	sCarBuilderEntry(1, sVec3InitCB(0.0f, 0.2f, 0.0f), sVec3InitCB(1.0f, 0.0f, 1.6f), sVec3InitCB(0.0f, 0.0f, 0.0f)),
	sCarBuilderEntry(12, sVec3InitCB(0.0f, 0.0f, 0.0f), sVec3InitCB(1.6f, 0.0f, 1.5f), sVec3InitCB(0.0f, -0.3f, 0.0f)),
	sCarBuilderEntry(1, sVec3InitCB(0.0f, 0.2f, 0.5f), sVec3InitCB(1.0f, 0.0f, 1.6f), sVec3InitCB(0.0f, 0.0f, 0.0f)),
	sCarBuilderEntry(1, sVec3InitCB(0.0f, 0.1f, 0.1f), sVec3InitCB(1.0f, 0.0f, 1.6f), sVec3InitCB(0.0f, 0.0f, 0.0f)),
	sCarBuilderEntry(1, sVec3InitCB(0.0f, 0.0f, 0.0f), sVec3InitCB(1.0f, 0.0f, 1.6f), sVec3InitCB(0.0f, 0.0f, 0.0f)),
	sCarBuilderEntry(12, sVec3InitCB(0.0f, 0.0f, 0.0f), sVec3InitCB(1.6f, 0.0f, 1.5f), sVec3InitCB(0.0f, -0.4f, 0.0f)),
	sCarBuilderEntry(1, sVec3InitCB(0.0f, 0.1f, 0.0f), sVec3InitCB(1.0f, 0.0f, 2.2f), sVec3InitCB(0.0f, 0.0f, 0.0f)),
	sCarBuilderEntry(0, sVec3InitCB(0.0f, -0.05f, 0.2f), sVec3InitCB(0.8f, 0.0f, 1.2f), sVec3InitCB(0.0f, 0.0f, 0.0f)),
	sCarBuilderEntry(0, sVec3InitCB(0.0f, 0.0f, 0.4f), sVec3InitCB(0.8f, 0.0f, 1.1f), sVec3InitCB(0.0f, 0.0f, 0.0f)),
	sCarBuilderEntry(0, sVec3InitCB(0.0f, 0.0f, 0.0f), sVec3InitCB(0.8f, 0.0f, 1.5f), sVec3InitCB(0.0f, 0.0f, 0.0f)),
	sCarBuilderEntry(0, sVec3InitCB(0.0f, 0.0f, 0.0f), sVec3InitCB(0.8f, 0.0f, 1.5f), sVec3InitCB(0.0f, 0.0f, 0.0f)),
	sCarBuilderEntry(13, sVec3InitCB(0.0f, 0.0f, 0.0f), sVec3InitCB(1.2f, 0.0f, 1.6f), sVec3InitCB(0.0f, 0.0f, 0.0f)),
	sCarBuilderEntry(13, sVec3InitCB(0.0f, 0.0f, 0.0f), sVec3InitCB(1.2f, 0.0f, 1.6f), sVec3InitCB(0.0f, 0.0f, 0.0f)),
	sCarBuilderEntry(13, sVec3InitCB(0.0f, 0.0f, 0.0f), sVec3InitCB(1.2f, 0.0f, 1.6f), sVec3InitCB(0.0f, 0.0f, 0.0f)),
	sCarBuilderEntry(0, sVec3InitCB(0.0f, 0.1f, 0.0f), sVec3InitCB(0.8f, 0.0f, 0.8f), sVec3InitCB(0.0f, 0.0f, 0.0f)),
	sCarBuilderEntry(2, sVec3InitCB(0.0f, -0.1f, 0.0f), sVec3InitCB(0.7f, 0.0f, 0.8f), sVec3InitCB(0.0f, -0.1f, 0.0f)),
	sCarBuilderEntry(6, sVec3InitCB(0.0f, -0.1f, 0.0f), sVec3InitCB(0.7f, 0.0f, 0.8f), sVec3InitCB(0.0f, -0.1f, 0.0f)),
	sCarBuilderEntry(3, sVec3InitCB(0.0f, -0.1f, 0.0f), sVec3InitCB(0.7f, 0.0f, 0.8f), sVec3InitCB(0.0f, -0.1f, 0.0f)),
	sCarBuilderEntry(7, sVec3InitCB(0.0f, -0.1f, 0.0f), sVec3InitCB(0.7f, 0.0f, 0.8f), sVec3InitCB(0.0f, -0.1f, 0.0f)),
	sCarBuilderEntry(4, sVec3InitCB(0.0f, -0.1f, 0.0f), sVec3InitCB(0.7f, 0.0f, 0.8f), sVec3InitCB(0.0f, -0.1f, 0.0f)),
	sCarBuilderEntry(8, sVec3InitCB(0.0f, -0.1f, 0.0f), sVec3InitCB(0.7f, 0.0f, 0.8f), sVec3InitCB(0.0f, -0.1f, 0.0f)),
	sCarBuilderEntry(5, sVec3InitCB(0.0f, -0.1f, 0.0f), sVec3InitCB(0.7f, 0.0f, 0.8f), sVec3InitCB(0.0f, 0.1f, 0.0f)),
	sCarBuilderEntry(0, sVec3InitCB(0.0f, 0.0f, -0.825f), sVec3InitCB(1.1f, 0.0f, 1.275f), sVec3InitCB(0.0f, 0.0f, 0.0f))
};

// FUNCTION: LEGORACERS2 0x4673e0
sCarBuilderEntry::sCarBuilderEntry()
{
	m_type = 0;
	m_a.m_x = 0;
	m_a.m_y = 0;
	m_a.m_z = 0;
	m_b.m_x = 0;
	m_b.m_y = 0;
	m_b.m_z = 0;
	m_c.m_x = 0;
	m_c.m_y = 0;
	m_c.m_z = 0;
}

// 0x467420
// GLOBAL: LEGORACERS2 0x571480
float g_unk0x571480 = g_unk0x532908 - 0.05f;

// 0x467450
// GLOBAL: LEGORACERS2 0x5715e0
sCbVec2Init g_unk0x5715e0(g_unk0x5327c8 + g_unk0x5327c0, g_unk0x5327c4 - 0.08f);

// 0x467490
// GLOBAL: LEGORACERS2 0x571608
sCbVec2Init g_unk0x571608(0.08f, 0.845f);

// 0x4674c0
// GLOBAL: LEGORACERS2 0x5715f8
sCbVec3Init g_unk0x5715f8(10000.0f, 10000.0f, 10000.0f);

// 0x4674f0
// GLOBAL: LEGORACERS2 0x571498
sCbVec3Init g_unk0x571498(0.0f, -10.0f, 10.0f);

// 0x467520
// GLOBAL: LEGORACERS2 0x5714a8
sCbRgbInit g_unk0x5714a8(10, 27, 17);

// 0x467550
// GLOBAL: LEGORACERS2 0x571610
sCbRgbInit g_unk0x571610(5, 0, 8);

// 0x467580
// GLOBAL: LEGORACERS2 0x571488
sCbVec3Init g_unk0x571488(0.0f, 34.0f, 0.0f);

// 0x4675b0
// GLOBAL: LEGORACERS2 0x5715c0
sCbVec3Init g_unk0x5715c0 = sCbVec3Init(-0.2f, 0.0f, 0.4f);

// 0x4675e0
// GLOBAL: LEGORACERS2 0x571470
sCbVec3Init g_unk0x571470(0.0f, 0.0f, 0.0f);

// 0x467610
// GLOBAL: LEGORACERS2 0x5714b8
sCbVec3Init g_unk0x5714b8 = sCbVec3Init(-1.0f, 0.0f, 0.0f);

// 0x467640
// GLOBAL: LEGORACERS2 0x5714d8
sCbVec3Init g_unk0x5714d8(0.0f, 5.0f, 0.0f);

// 0x467670
// GLOBAL: LEGORACERS2 0x5714c8
sCbVec3Init g_unk0x5714c8(0.0f, 2.0f, 0.0f);

// 0x4676a0
// GLOBAL: LEGORACERS2 0x5715b8
float g_unk0x5715b8 = g_pi * 0.2f;

// 0x4676d0
// GLOBAL: LEGORACERS2 0x5714ac
float g_unk0x5714ac = g_pi * 0.1f;

// 0x467700
// GLOBAL: LEGORACERS2 0x5715f4
float g_unk0x5715f4 = g_pi * 4.0f;

// 0x467730
// GLOBAL: LEGORACERS2 0x5715d0
sCbVec3Init g_unk0x5715d0(0.0f, 1.0f, 0.0f);

// 0x467760
// GLOBAL: LEGORACERS2 0x5715e8
sCbVec3Init g_unk0x5715e8(0.0f, 1000.0f, -2000.0f);

// 0x467790
// GLOBAL: LEGORACERS2 0x5714b0
sCbRgbaInit g_unk0x5714b0(100, 100, 100, 255);

// A directional light (three colours and a direction), the layout of sLightInit (light.h).
// SIZE 0x3c
// The original builds each colour and the direction as a by-value temporary (stack stores, then
// copies: 0x4677c0), so the constructor takes them by reference (V1/V2).
struct sCbVec4C : public sVec4 {
	sCbVec4C(float p_x, float p_y, float p_z, float p_w)
	{
		m_x = p_x;
		m_y = p_y;
		m_z = p_z;
		m_w = p_w;
	}
};

struct sCbLight {
	sCbLight(const sVec4& p_a, const sVec4& p_b, const sVec4& p_c, const sVec3& p_dir)
	{
		*(sVec4*) m_a = p_a;
		*(sVec4*) m_b = p_b;
		*(sVec4*) m_c = p_c;
		*(sVec3*) m_dir = p_dir;
	}

	float m_a[4];   // 0x00
	float m_b[4];   // 0x10
	float m_c[4];   // 0x20
	float m_dir[3]; // 0x30
};

// 0x4677c0: the dynamic initialiser of the three lights of the car builder scene.
// GLOBAL: LEGORACERS2 0x5714e8
sCbLight g_unk0x5714e8[3] = {
	sCbLight(sCbVec4C(0.5f, 0.5f, 0.5f, 1.0f), sCbVec4C(1.0f, 1.0f, 1.0f, 1.0f), sCbVec4C(0.5f, 0.5f, 0.5f, 1.0f),
		sVec3Init(0.0f, -1.0f, 0.0f)),
	sCbLight(sCbVec4C(0.7f, 0.7f, 0.7f, 1.0f), sCbVec4C(1.0f, 1.0f, 1.0f, 1.0f), sCbVec4C(1.0f, 1.0f, 1.0f, 1.0f),
		sVec3Init(3.0f, -1.0f, 1.0f)),
	sCbLight(sCbVec4C(0.5f, 0.5f, 0.5f, 1.0f), sCbVec4C(1.0f, 1.0f, 1.0f, 1.0f), sCbVec4C(0.2f, 0.2f, 0.3f, 1.0f),
		sVec3Init(-1.0f, -1.0f, 0.0f))
};

// The rows and items of the menu (0x545b70: 12 rows, 0x545c50: 13 items of which the first five are
// set), with their counts.
// GLOBAL: LEGORACERS2 0x545b70
sRowDesc g_unk0x545b70[12] = {
	{ 0, -1, 3, 0 },
	{ 1, 0, 89, 1 },
	{ 9, 0, 89, 0 },
	{ 2, 0, 90, 0 },
	{ 3, 2, 91, 1 },
	{ 4, 2, 92, 1 },
	{ 5, 2, 92, 1 },
	{ 6, 2, 92, 1 },
	{ 7, 2, 93, 1 },
	{ 8, 2, 94, 1 },
	{ 10, -1, 3, 0 },
	{ 11, 10, 534, 1 }
};

// GLOBAL: LEGORACERS2 0x545c30
int g_unk0x545c30 = 12;

// GLOBAL: LEGORACERS2 0x545c50
sItemDesc g_unk0x545c50[13] = {
	{ 0, 2, 1, "Game Data\\Frontend\\Car Builder Bits\\Chassis logo.tga", 0, 0, 0, 95, -1, 0.0f, 0, 0.0f, { -1, -1, -1, -1, -1 } },
	{ 0, 1, 0, 0, "Game Data\\Frontend\\Car Builder Bits\\Meshes for headers\\garage.MD2", 0, 1, 96, -1, 1.4f, 225, 0.0f, { -1, -1, -1, -1, -1 } },
	{ 9, -1, 0, "Game Data\\Frontend\\Ch Builder Bits\\tick.tga", 0, 0, 0, 87, -1, 0.0f, 0, 0.0f, { -1, -1, -1, -1, -1 } },
	{ 9, -1, 1, "Game Data\\Frontend\\Ch Builder Bits\\cross2.tga", 0, 0, 0, 88, -1, 0.0f, 0, 0.0f, { -1, -1, -1, -1, -1 } },
	{ 2, 3, 0, 0, "Game Data\\Frontend\\Car Builder Bits\\Meshes for headers\\car icon.MD2", 0, 1, -1, -1, 1.5f, 0, 0.0f, { -1, -1, -1, -1, -1 } },
	{ 2, 4, 1, "Game Data\\Frontend\\Car Builder Bits\\square brick logo PC.tga", 0, 0, 0, -1, -1, 1.0f, 0, 0.0f, { -1, -1, -1, -1, -1 } },
	{ 2, 5, 2, "Game Data\\Frontend\\Car Builder Bits\\sloped brick logo PC.tga", 0, 0, 0, -1, -1, 2.0f, 0, 0.0f, { -1, -1, -1, -1, -1 } },
	{ 2, 6, 3, "Game Data\\Frontend\\Car Builder Bits\\weird brick logo PC.tga", 0, 0, 0, -1, -1, 2.0f, 0, 0.0f, { -1, -1, -1, -1, -1 } },
	{ 2, 7, 4, "Game Data\\Frontend\\Car Builder Bits\\windows logo PC.tga", 0, 0, 0, -1, -1, 1.5f, 0, 0.0f, { -1, -1, -1, -1, -1 } },
	{ 2, 8, 5, "Game Data\\Frontend\\Car Builder Bits\\trim logo PC.tga", 0, 0, 0, -1, -1, 2.0f, 0, 0.0f, { -1, -1, -1, -1, -1 } },
	{ 2, 9, 999, "Game Data\\Frontend\\Ch Builder Bits\\tick.tga", 0, 0, 0, 87, -1, 0.0f, 0, 0.0f, { -1, -1, -1, -1, -1 } },
	{ 10, -1, 0, "Game Data\\Frontend\\Ch Builder Bits\\tick.tga", 0, 0, 0, 535, -1, 0.0f, 0, 0.0f, { -1, -1, -1, -1, -1 } },
	{ 10, -1, 1, "Game Data\\Frontend\\Ch Builder Bits\\cross2.tga", 0, 0, 0, 536, -1, 0.0f, 0, 0.0f, { -1, -1, -1, -1, -1 } }
};

// GLOBAL: LEGORACERS2 0x545fc4
int g_unk0x545fc4 = 13;

// The icons of the car builder screen (0x5461b8): 26 entries of which the first eight are set and
// the ninth only has a name; the count is at 0x5468a0.
// GLOBAL: LEGORACERS2 0x5461b8
sIconDesc g_unk0x5461b8[26] = {
	{ "BackBottom", 0.0f, 0.25f, 1.0f, 1.0f, 0.1f, 0.125f, 0xff, 0xff, 0xff, 0xff,
	  "Game Data\\Frontend\\Ch Builder Bits\\blue_peg_tile.tga", 0.0f, 1.0f, 1.0f, 0.0f, 0, 0, 2, 4 },
	{ "BackTop", 0.0f, 0.0f, 1.0f, 0.13f, 0.1f, 0.13f, 0xff, 0xff, 0xff, 0xff,
	  "Game Data\\Frontend\\Ch Builder Bits\\blue_peg_tile.tga", 0.0f, 1.0f, 1.0f, 0.0f, 0, 0, 2, 4 },
	{ "RacersLogo1", 0.0f, 0.0f, 0.1f, 0.13f, 0.0f, 0.0f, 0xff, 0xff, 0xff, 0xff,
	  "Game Data\\Frontend\\Car Builder Bits\\LR2 Logo\\Car Builder logo 01.tga", 0.0f, 1.0f, 1.0f, 0.0f, 0, 0, 0, 6 },
	{ "RacersLogo2", 0.1f, 0.0f, 0.2f, 0.13f, 0.0f, 0.0f, 0xff, 0xff, 0xff, 0xff,
	  "Game Data\\Frontend\\Car Builder Bits\\LR2 Logo\\Car Builder logo 02.tga", 0.0f, 1.0f, 1.0f, 0.0f, 0, 0, 0, 6 },
	{ "RacersLogo3", 0.2f, 0.0f, 0.3f, 0.13f, 0.0f, 0.0f, 0xff, 0xff, 0xff, 0xff,
	  "Game Data\\Frontend\\Car Builder Bits\\LR2 Logo\\Car Builder logo 03.tga", 0.0f, 1.0f, 1.0f, 0.0f, 0, 0, 0, 6 },
	{ "RacersLogo4", 0.3f, 0.0f, 0.4f, 0.13f, 0.0f, 0.0f, 0xff, 0xff, 0xff, 0xff,
	  "Game Data\\Frontend\\Car Builder Bits\\LR2 Logo\\Car Builder logo 04.tga", 0.0f, 1.0f, 1.0f, 0.0f, 0, 0, 0, 6 },
	{ "RacersLogo5", 0.4f, 0.0f, 0.5f, 0.13f, 0.0f, 0.0f, 0xff, 0xff, 0xff, 0xff,
	  "Game Data\\Frontend\\Car Builder Bits\\LR2 Logo\\Car builder logo 05.tga", 0.0f, 1.0f, 1.0f, 0.0f, 0, 0, 0, 6 },
	{ "BricksLeft", 0.03f, 0.82f, 0.08f, 0.887f, 0.0f, 0.0f, 0xff, 0xff, 0xff, 0xff,
	  "Game Data\\Frontend\\Car Builder Bits\\square brick logo.tga", 0.0f, 1.0f, 1.0f, 0.0f, 0, 0, 0, 6 },
	{ "TopDown0" },
};

// GLOBAL: LEGORACERS2 0x5468a0
int g_unk0x5468a0 = 26;

// FUNCTION: LEGORACERS2 0x467af0
cCarBuilderScreen::cCarBuilderScreen() : m_unk0x00(0), m_player(-1), m_state(-1), m_unk0x14(0), m_menuB(800)
{
	m_unk0x27bc = -1;
	m_unk0x27dc = -1;
	for (int i = 0; i < 2; i++) {
		m_handles2[i] = -1;
	}
	m_handles3[0] = -1;
	m_handles3[1] = -1;
	m_handles3[2] = -1;
	// match-only: two loops (the original materialises a fresh zero for texts 4 and 5; texts 0-3 are
	// the four positioned labels, 4 and 5 the two counters)
	for (int j = 0; j < 4; j++) {
		m_texts[j] = 0;
	}
	for (int k = 4; k < 6; k++) {
		m_texts[k] = 0;
	}
}

// FUNCTION: LEGORACERS2 0x467b80
cCarBuilderScreen::~cCarBuilderScreen()
{
}

extern sFileName g_wheelModels[14]; // 0x56d998 (legocar.cpp)
#define g_unk0x56d998 ((char (*)[0x80]) g_wheelModels)
extern int g_unk0x5327d0[]; // pairs of floats (copied as raw dwords)

// match-only (I10): inline twins of the description constructors of carbuilderwheel.h / carbuilder.h. The original
// expands them here (the flag word folded to 2 = sObjectFlags(1, 0, ...), the names copied from the constructors'
// returned `this`), while the out-of-line copies are called elsewhere.
struct sCBScreenDHead {
	sCBScreenDHead(unsigned int p_flags, const sName24& p_parentName, const sName24& p_name)
		: m_flags(p_flags), m_name(p_name), m_parentName(p_parentName)
	{
	}

	unsigned int m_flags; // 0x00
	sName24 m_name;       // 0x04
	sName24 m_parentName; // 0x1c
};

struct sCBScreenDDesc {
	sCBScreenDDesc(const sCBScreenDHead& p_head, unsigned int p_worlds, const sVec3& p_origin, const sBrickCell& p_dims, const sBrickCell& p_cell)
		: m_head(p_head), m_worlds(p_worlds), m_origin(p_origin), m_dims(p_dims), m_cell(p_cell)
	{
	}

	sCBScreenDHead m_head; // 0x00
	unsigned int m_worlds; // 0x34
	sVec3 m_origin;        // 0x38
	sBrickCell m_dims;     // 0x44
	sBrickCell m_cell;     // 0x48
};

// match-only: the brick display view (cCarBuilderSub24, 0xa0 bytes) as its inline constructor builds it here.
struct sCBScreenView {
	sCBScreenView(cCarBuilderPart* p_bricks)
	{
		m_unk0x08 = 0;
		m_bricks = p_bricks;
		m_unk0x0c = 0;
	}

	int m_unk0x00;              // 0x00
	cCarBuilderPart* m_bricks;  // 0x04
	int m_unk0x08;              // 0x08
	int m_unk0x0c;              // 0x0c
	char m_unk0x10[0x90];
};

// FUNCTION: LEGORACERS2 0x467ba0
void cCarBuilderScreen::FUN_00467ba0(sFont* p_font, int p_a)
{
	if (p_a == -1) {
		m_unk0x00 = p_a;
	}
	else {
		m_unk0x00 = 1 << p_a;
	}
	m_font = p_font;
	FUN_00467de0();

	sCBScreenDDesc desc(
		sCBScreenDHead(2, sName24(g_unk0x553888), sName24("NoName")),
		m_unk0x00, *(sVec3*) &g_unk0x571498, *(sBrickCell*) &g_unk0x5714a8, *(sBrickCell*) &g_unk0x571610
	);

	m_object = (cCarBuilderObject*) new cCarBuilder((sObjectDesc*) &desc);
	m_object->FUN_004a2f10();

	m_unk0x24 = (cCarBuilderSub24*) new sCBScreenView(m_object->m_unk0x1a0);
	m_unk0x24->FUN_0046a2e0();
	m_menuA.FUN_00460690(g_unk0x5461b8, g_unk0x5468a0);
	FUN_00468f40();
	m_unk0x279c = g_renderer->FUN_004c0b70("Game Data\\Frontend\\Ch Builder Bits\\blue_peg_tile.tga", 0, -1, 1, 1);
}

// 0x467db0 is the scalar deleting destructor (the body is inlined into it, so it cannot be annotated).
cCarBuilder::~cCarBuilder()
{
}

// FUNCTION: LEGORACERS2 0x467de0
void cCarBuilderScreen::FUN_00467de0()
{
	m_wheelModels = (cModel**) cMemManager::GetInstance()->Alloc(0x38, "Stored wheel models for car builder");

	int offset = 0;
	char* name = g_unk0x56d998[0];
	do {
		if (*name) {
			cModel* model = cModel::FUN_004a7d40(name, 0, 0, 0);
			*(cModel**) ((char*) m_wheelModels + offset) = model;
		}
		else {
			*(cModel**) ((char*) m_wheelModels + offset) = 0;
		}
		name += 0x80;
		offset += 4;
	} while ((int) name < (int) g_unk0x56d998[14]);
}

// FUNCTION: LEGORACERS2 0x467e50
void cCarBuilderScreen::FUN_00467e50()
{
	for (int i = 13; i >= 0; i--) {
		cModel* model = ((cModel**) m_wheelModels)[i];
		if (model) {
			if (g_modelCache.FUN_004a7a70(model)) {
				((cModel**) m_wheelModels)[i] = 0;
			}
		}
	}
	cMemManager* mm = cMemManager::GetInstance();
	mm->Free(m_wheelModels);
}

// FUNCTION: LEGORACERS2 0x467ea0
int cCarBuilderScreen::FUN_00467ea0(int p_index)
{
	return (int) m_wheelModels[p_index];
}

extern int g_unk0x53ee34[];
extern int g_unk0x53ee48[];

// FUNCTION: LEGORACERS2 0x467eb0
void cCarBuilderScreen::FUN_00467eb0()
{
	m_countA = 0;
	m_countB = 0;
	int first = g_unk0x53ee48[m_player];
	int last = g_unk0x53ee34[m_player] - 1 + first;
	int n = 0;
	if (first <= last) {
		cHudResources* mgr = g_unk0x554470;
		n = last - first + 1;
		int* src = (int*) &mgr->m_unk0x180[first];
		void** dst = &m_list[0];
		int count = n;
		do {
			*dst = (void*) *src;
			src++;
			dst++;
			count--;
			m_countA++;
		} while (count);
	}
	int* entry = (int*) (m_player * 0x17a0 + (int) g_unk0x53e3bc + 0x94c);
	void** dst = &m_list[n];
	int i = 8;
	do {
		if (*entry) {
			*dst = entry;
			dst++;
			m_countB++;
		}
		entry += 0xbd;
		i--;
	} while (i);
}

// FUNCTION: LEGORACERS2 0x467f50
void cCarBuilderScreen::FUN_00467f50()
{
	int n = m_countA + m_countB;
	if (n > 0) {
		void** p = &m_list[n];
		do {
			p--;
			n--;
			*p = 0;
		} while (n);
	}
	m_countA = 0;
	m_countB = 0;
}

// FUNCTION: LEGORACERS2 0x467f80
void cCarBuilderScreen::FUN_00467f80(int p_slot)
{
	sCarBuilderSave* dst = (sCarBuilderSave*) (m_player * 0x17a0 + (int) g_unk0x53e3bc + 0x94c);
	if (p_slot == -1) {
		int i = 0;
		while (1) {
			if (dst->m_data[0] == 0) {
				if (i >= 8) {
					return;
				}
				goto copy;
			}
			i++;
			dst++;
			if (i >= 8) {
				return;
			}
		}
	}
	else {
		dst += p_slot;
	copy:
		*dst = *(sCarBuilderSave*) ((char*) m_object + 0x1a8);
	}
}

// FUNCTION: LEGORACERS2 0x467ff0
void cCarBuilderScreen::FUN_00467ff0(int p_a, int p_b, int p_c)
{
	int mask = m_unk0x00;
	int i;
	m_unk0x14 = p_c;
	m_player = p_b;
	m_state = 0;
	p_b = mask == -1 ? p_b : 0; // the menu owner: the player, or 0 in the shared set-up (kept in p_b: its slot, F8)
	m_unk0x0c = p_a;
	m_unk0x10 = 0;
	m_selected = -1;
	m_unk0x18 = 0.0f;
	FUN_00467eb0();

	int limit = m_countA + 8;
	int numTotal = m_countB + m_countA;
	i = 0;
	if (limit > 0) {
		do {
			m_menuB.FUN_00461c20(1, i, i < numTotal, p_b);
			i++;
		} while (i < limit);
	}
	i = 1;
	do {
		if (i != 2) {
			m_menuB.FUN_00461be0(i, p_b);
		}
		i++;
	} while (i <= 8);
	m_menuB.FUN_00461be0(0xb, p_b);
	m_menuA.FUN_004608a0();
	m_menuB.FUN_00460e20(m_unk0x279c, 1);
	m_menuB.FUN_004611c0();
	m_menuB.FUN_00461230();
	FUN_004696e0();
	FUN_00469aa0();
	FUN_00469920();
	FUN_004697a0();

	sScrollTextDesc desc;
	desc.m_unk0x04 = -1;
	i = 0;
	desc.m_clip0 = sMenuPair(0.0f, 0.0f);
	desc.m_clip1 = sMenuPair(1.0f, 1.0f);
	desc.m_font = m_font;
	desc.m_unk0x20 = 0;
	desc.m_unk0x24 = 0;
	desc.m_unk0x28 = g_unk0x532914;
	desc.m_unk0x2c = 0.0f;
	desc.m_unk0x30 = 0;

	cOverlayText** text = m_texts;
	for (; i < 4; i++) {
		int id = 0x394;
		if (i > 1) {
			id = 0x395;
		}
		*text = g_overlayManager.FUN_004b3470((const sOverlayTextDesc*) &desc, -1);
		(*text)->FUN_004b3b10(id, 0xa, 0.0f);
		int odd = i & 1;
		(*text)->FUN_004b3e10(odd ? 5 : 6);
		if (odd) {
			(*text)->FUN_004b3df0((unsigned int*) &sColor(0, 0, 0, 0x80));
		}
		text++;
	}

	float width0 = m_texts[0]->m_width;
	float width2 = m_texts[2]->m_width;
	float x = (g_unk0x532908 - width2) + width0 * 0.5f;
	if (x > g_unk0x571480) {
		x = g_unk0x571480;
	}
	float lower = width0 + g_unk0x53290c;
	if (x < lower) {
		x = lower;
	}
	m_texts[0]->FUN_004b3d40((const sVec2*) &sMenuPair(x, g_unk0x532900), -1);
	m_texts[1]->FUN_004b3d40((const sVec2*) &sMenuPair(x + g_unk0x532910, g_unk0x532910 + g_unk0x532900), -1);
	m_texts[2]->FUN_004b3d40((const sVec2*) &sMenuPair(g_unk0x532908, g_unk0x532904), -1);
	m_texts[3]->FUN_004b3d40((const sVec2*) &sMenuPair(g_unk0x532910 + g_unk0x532908, g_unk0x532904 + g_unk0x532910), -1);

	desc.m_unk0x28 = 1.0f;
	m_texts[4] = g_overlayManager.FUN_004b3470((const sOverlayTextDesc*) &desc, -1);
	m_texts[4]->FUN_004b3d40((const sVec2*) &g_unk0x5715e0, -1);
	m_texts[4]->FUN_004b3e10(6);
	m_texts[4]->FUN_004b3b10(0x61, 2, 0.0f);
	m_texts[5] = g_overlayManager.FUN_004b3470((const sOverlayTextDesc*) &desc, -1);
	m_texts[5]->FUN_004b3d40((const sVec2*) &g_unk0x571608, -1);
	m_texts[5]->FUN_004b3e10(6);
	m_texts[5]->FUN_004b3e50(g_unk0x532918);
	FUN_00469fc0();
}

// The identity rotation as an argument temporary (the original builds it from a zero vector).
struct sCbIdentityQuat : public sQuat {
	sCbIdentityQuat()
	{
		*(sCbVec3Init*) this = sCbVec3Init(0.0f, 0.0f, 0.0f);
		m_w = 1.0f;
	}
};

// A copy of a vector as an argument temporary.
struct sCbVec3Copy : public sVec3 {
	sCbVec3Copy(const sVec3& p_v) { *(sVec3*) this = p_v; }
};

// FUNCTION: LEGORACERS2 0x468350
int cCarBuilderScreen::FUN_00468350(float p_time, cInputState* p_input)
{
	sInputDeviceRecord input;
	input.m_stickPressed = 0;
	input.m_stick = 0;
	input.m_pressed = 0;
	input.m_buttons = 0;
	if (p_input) {
		int i = 0;
		do {
			if (p_input->FUN_0042b200(i)) {
				input.FUN_004b9370(p_input->FUN_0042b2b0(i));
			}
			i++;
		} while (i <= 2);
	}
	cMouseCursor* mouse = g_unk0x554470->m_unk0x7c;
	if (mouse) {
		mouse->FUN_00424160(0);
	}
	int result = 0;
	int sound = -1;
	int active = m_menuB.FUN_00461de0(p_time);

	switch (m_state) {
	case 0:
		if (!(m_unk0x10 & 1)) {
			m_unk0x10 |= 1;
			g_unk0x554490->FUN_0045faf0(0, 3, -1.0f, m_unk0x0c);
			m_unk0x18 = 0.0f;
			break;
		}
		m_unk0x18 = p_time + m_unk0x18;
		if (m_unk0x18 <= g_unk0x532928 && !(input.m_pressed & 1)) {
			if ((input.m_pressed & 0x202) && m_unk0x14 != 0) {
				result = 2;
			}
			break;
		}
		m_unk0x18 = 0.0f;
		m_state = 1;
		m_menuB.FUN_00460e20(m_unk0x279c, 0);
		g_unk0x554490->FUN_0045faf0(0, 3, -1.0f, m_unk0x0c);
		m_unk0x10 |= 0x10;
		sound = 0;
		break;

	case 1: {
		int bSlot = 0;
		int bBack = 0;
		int bList = 0;
		if (active == 0) {
			break;
		}
		sMenuSelection sel;
		m_menuB.FUN_00461b10(&sel);
		if (sel.m_row == 3 && m_object->m_unk0x68 == 0) {
			bBack = 1;
		}
		int select = input.m_pressed & 1;
		int nav = 0;
		if (select == 0) {
			if (input.m_stick & 1) {
				nav = 1;
			}
			else if (input.m_stick & 2) {
				nav = 2;
			}
			else if (mouse != 0 && mouse->m_enabled != 0) {
				switch (m_menuB.FUN_00461cc0(mouse)) {
				case 1:
					nav = 1;
					break;
				case 2:
					nav = 2;
					break;
				case 3:
					select = 1;
					break;
				}
			}
		}
		if (nav != 0) {
			if (nav == 1) {
				if (m_menuB.FUN_00461410() != 0) {
					sound = 3;
				}
			}
			else {
				if (m_menuB.FUN_004615a0() != 0) {
					sound = 3;
				}
			}
			if (sel.m_row == 1) {
				bSlot = 1;
			}
			else if (sel.m_row == 3) {
				bBack = 1;
			}
			else if (sel.m_row == 0xb) {
				bList = 1;
			}
		}
		else if (select != 0) {
		if (sel.m_row > 2 && sel.m_id != 999) {
			if (sel.m_row == 9) {
				if (sel.m_id == 0) {
					sound = 0;
					if (m_unk0x10 & 4) {
						m_unk0x10 |= 8;
						((cCarBuilder*) m_object)->FUN_004033c0();
						((cCarBuilder*) m_object)->FUN_00403060(0);
						*(sCarBuilderSave*) ((char*) g_unk0x53e3c0 + m_unk0x0c * 0x344 + 0x6c) = *(sCarBuilderSave*) ((char*) m_object + 0x1a8);
						m_unk0x24->FUN_0046a8e0((sHudModel*) ((char*) g_unk0x53e3c0 + m_unk0x0c * 0x344 + 0x6c), (sHudVec3*) &g_unk0x571498, &sCbIdentityQuat(), 0);
						m_menuB.FUN_004618d0(10);
					}
					else {
						*(sCarBuilderSave*) ((char*) g_unk0x53e3c0 + m_unk0x0c * 0x344 + 0x6c) = *(sCarBuilderSave*) m_list[m_selected];
						m_state = 3;
					}
					{
						char* rec = (char*) g_unk0x53e3c0 + m_unk0x0c * 0x344;
						int count = *(int*) (rec + 0x6c);
						int* e = (int*) (rec + count * 0x14 + 0x7c);
						((cCarBuilder*) m_object)->m_uniqueBricks->FUN_00405cf0(e[3], e[4], (sVec3*) (rec + 0x360), 0);
						*(void**) ((char*) g_unk0x53e3c0 + m_unk0x0c * 0x344 + 0x36c) = &g_unk0x570e08[*(int*) ((char*) g_unk0x53e3c0 + m_unk0x0c * 0x344 + 0x74)];
					}
				}
				else {
					sound = 2;
					m_menuB.FUN_00461740();
					if ((m_unk0x10 & 4) && m_object->m_unk0x68 == 0x14) {
						((cCarBuilder*) m_object)->FUN_00401cb0(-1);
						((cCarBuilder*) m_object)->FUN_004021d0();
						m_state = 2;
						m_menuB.FUN_004611c0();
					}
				}
				g_unk0x554490->FUN_0045faf0(0, 3, -1.0f, m_unk0x0c);
			}
			else if (sel.m_row == 10) {
				sound = 0;
				if (sel.m_id == 0) {
					int n;
					sCarBuilderSave* save = (sCarBuilderSave*) ((char*) g_unk0x53e3bc + m_player * 0x17a0 + 0x94c);
					for (n = 0; n < 8; n++, save++) {
						if (save->m_data[0] == 0) {
							break;
						}
					}
					if (n == 8) {
						m_menuB.FUN_004618d0(0xb);
						bList = 1;
					}
					else {
						FUN_00467f80(n);
						m_state = 3;
					}
				}
				else {
					m_state = 3;
				}
				g_unk0x554490->FUN_0045faf0(0, 3, -1.0f, m_unk0x0c);
			}
			else if (sel.m_row == 0xb) {
				sound = 0;
				FUN_00467f80(sel.m_id);
				m_unk0x24->FUN_0046a8e0((sHudModel*) ((char*) g_unk0x53e3bc + (sel.m_id + m_player * 8) * 0x2f4 + 0x94c), (sHudVec3*) &g_unk0x571498, &sCbIdentityQuat(), 0);
				m_state = 3;
				g_unk0x554490->FUN_0045faf0(0, 3, -1.0f, m_unk0x0c);
			}
			else {
			if (sel.m_row == 3) {
				sound = 5;
				((cCarBuilder*) m_object)->FUN_00402110();
				FUN_004696e0();
				m_menuB.FUN_00461740();
				((cCarBuilder*) m_object)->FUN_00401b80();
				g_unk0x554490->FUN_0045faf0(0, 3, -1.0f, m_unk0x0c);
			}
			else {
				sound = 7;
				((cCarBuilder*) m_object)->FUN_00401830(sel.m_id, 0);
				((cCarBuilder*) m_object)->FUN_00402220(&sCbVec3Copy(*(sVec3*) &g_unk0x571498), 0);
				m_state = 2;
				m_menuB.FUN_004611c0();
			}
			g_unk0x554490->FUN_0045faf0(0, 3, -1.0f, m_unk0x0c);
			if (m_object->m_unk0x68 == 1) {
				m_unk0x10 |= 0x400;
			}
			else if (m_object->m_unk0x68 == 2) {
				m_unk0x10 |= 0x800;
			}
			else {
				m_unk0x10 |= 0x1000;
			}
			}
		}
		else {
		sound = 5;
		m_menuB.FUN_004618d0(-1);
		g_unk0x554490->FUN_0045faf0(0, 3, -1.0f, m_unk0x0c);
		switch (sel.m_unk0x04) {
		case 1:
			bSlot = 1;
			m_unk0x10 = (m_unk0x10 & ~4) | 0x20;
				break;
		case 2:
			m_unk0x10 |= 4;
			if (m_object->m_unk0x68 == 0) {
				m_unk0x10 |= 0x40;
			}
			else {
				m_unk0x10 |= 0x80;
			}
			break;
		case 3:
			m_unk0x10 |= 0x100;
				bBack = 1;
				break;
		case 4:
		case 5:
		case 6:
		case 7:
		case 8:
			m_unk0x10 |= 0x200;
			break;
		}
		}
		}
		else
			if (input.m_pressed & 0x202) {
				sound = 2;
				if (sel.m_row == 0) {
					if (m_unk0x14 != 0) {
						result = 2;
					}
				}
				else {
					if (sel.m_row == 3) {
						((cCarBuilder*) m_object)->FUN_00401bd0();
						bBack = 0;
						FUN_004696e0();
					}
					m_menuB.FUN_00461740();
					g_unk0x554490->FUN_0045faf0(0, 3, -1.0f, m_unk0x0c);
					if (sel.m_row == 9 && (m_unk0x10 & 4) && m_object->m_unk0x68 == 0x14) {
						((cCarBuilder*) m_object)->FUN_00401cb0(-1);
						((cCarBuilder*) m_object)->FUN_004021d0();
						m_state = 2;
						m_menuB.FUN_004611c0();
					}
				}
			}
			else if ((input.m_pressed & 0xc) && (m_unk0x10 & 4) && m_object->m_unk0x68 > 0 && sel.m_row != 3 && sel.m_row != 9) {
				sound = 9;
				((cCarBuilder*) m_object)->FUN_00401cb0(((input.m_pressed & 8) ? 1 : -1));
				((cCarBuilder*) m_object)->FUN_004021d0();
				if (m_object->m_unk0x68 == 1) {
					m_menuB.FUN_004618d0(3);
				}
				else {
					m_state = 2;
					m_menuB.FUN_004611c0();
				}
				g_unk0x554490->FUN_0045faf0(0, 3, -1.0f, m_unk0x0c);
			}
		if (bSlot || bBack || bList) {
			sMenuSelection sel2;
			m_menuB.FUN_00461b10(&sel2);
			if (bSlot) {
				m_selected = sel2.m_id;
				m_unk0x24->FUN_0046a8e0((sHudModel*) m_list[sel2.m_id], (sHudVec3*) &g_unk0x5715e8, &sCbIdentityQuat(), 0);
			}
			else if (bList) {
				m_unk0x24->FUN_0046a8e0((sHudModel*) ((char*) g_unk0x53e3bc + (sel2.m_id + m_player * 8) * 0x2f4 + 0x94c), (sHudVec3*) &g_unk0x571498, &sCbIdentityQuat(), 0);
			}
			else {
				if (m_object->m_unk0x68 != 0) {
					((cCarBuilder*) m_object)->FUN_00401bd0();
				}
				((cCarBuilder*) m_object)->FUN_00401830(sel2.m_id, 0);
				((cCarBuilder*) m_object)->FUN_00402220(&sCbVec3Copy(*(sVec3*) &g_unk0x571498), 0);
			}
		}
		break;
	}

	case 2:
		((cCarBuilder*) m_object)->FUN_00401490(*(int*) &p_time, (sBrickInput*) &input);
		if (input.m_pressed & 1) {
			int r = ((cCarBuilder*) m_object)->FUN_00402050();
			if (((cCarBuilder*) m_object)->FUN_00402110() != 0) {
				sound = 7;
				if (m_object->m_unk0x68 >= 0x14) {
					FUN_00469630();
				}
				else {
					((cCarBuilder*) m_object)->FUN_00401830(r, 0);
					((cCarBuilder*) m_object)->FUN_00402220(&sCbVec3Copy(*(sVec3*) &g_unk0x571498), 0);
					m_unk0x10 |= 0x1000;
				}
			}
			else {
				sound = 2;
			}
		}
		else if (input.m_pressed & 0x202) {
			sound = 8;
			((cCarBuilder*) m_object)->FUN_00401bd0();
			FUN_00469630();
		}
		else if (input.m_pressed & 0xc) {
			if (((cCarBuilder*) m_object)->FUN_00402110() != 0) {
				sound = 9;
				((cCarBuilder*) m_object)->FUN_00401cb0(((input.m_pressed & 8) ? 1 : -1));
				((cCarBuilder*) m_object)->FUN_004021d0();
			}
			else {
				sound = 2;
			}
		}
		break;

	case 3:
		if (!(m_unk0x10 & 2)) {
			m_unk0x10 |= 2;
			g_unk0x554490->FUN_0045faf0(0, 3, -1.0f, m_unk0x0c);
			m_menuB.FUN_004611c0();
			m_unk0x18 = 0.0f;
		}
		else {
			m_unk0x18 = p_time + m_unk0x18;
			if (m_unk0x18 > g_unk0x53292c || (input.m_pressed & 1)) {
				result = 1;
			}
		}
		break;
	}
	if (sound != -1) {
		cUnk0x554470Vtbl* ui = (cUnk0x554470Vtbl*) g_unk0x554470->m_unk0x154[sound];
		if (ui) {
			ui->VTable0x34();
		}
	}
	FUN_00469c50(p_time);
	if (!(m_unk0x10 & 8)) {
		FUN_00469fc0();
	}
	return result;
}

// FUNCTION: LEGORACERS2 0x468e30
void cCarBuilderScreen::FUN_00468e30()
{
	m_state = -1;
	if (g_unk0x554490->m_id == 0) {
		g_unk0x554490->FUN_00460050(0);
	}
	m_object->FUN_00401ee0();
	m_unk0x24->FUN_0046a880();
	m_menuA.FUN_004608d0();
	m_menuB.FUN_00460f10();

	cOverlayText** text = &m_texts[5];
	int i = 2;
	do {
		if (*text) {
			(*text)->FUN_004b3920();
			*text = 0;
		}
		text--;
		i--;
	} while (i);

	text = &m_texts[3];
	i = 4;
	do {
		if (*text) {
			(*text)->FUN_004b3920();
			*text = 0;
		}
		text--;
		i--;
	} while (i);

	FUN_004698e0();
	FUN_00469a30();
	FUN_00469c10();
	FUN_00467f50();
}

// FUNCTION: LEGORACERS2 0x468ee0
void cCarBuilderScreen::FUN_00468ee0()
{
	g_renderer->FUN_004c0ee0(m_unk0x279c, 1);
	m_menuB.FUN_004612a0();
	m_menuA.FUN_00460900();
	m_unk0x24->FUN_0046a4a0();
	delete m_unk0x24;
	m_object->FUN_004a2fe0();
	if (m_object) {
		delete m_object;
	}
	FUN_00467e50();
}

// FUNCTION: LEGORACERS2 0x468f40
void cCarBuilderScreen::FUN_00468f40()
{
	sCarBuilderItemDesc desc;
	int cols[5];
	int pos[5];
	int counts[5];
	int left[5];
	int acc[5];
	int quot[5];
	int rem[5];
	int unused[5]; // written below, never read (as in the original)
	int i;
	int k;
	int world;
	int category;
	int cat;
	int sel;

	m_menuB.FUN_00460a60();
	for (i = 0; i < g_unk0x545c30; i++) {
		m_menuB.FUN_00460b10(&g_unk0x545b70[i]);
	}
	for (i = 0; i < g_unk0x545fc4; i++) {
		m_menuB.FUN_00460b60(&g_unk0x545c50[i], 1);
	}

	sel = -1;
	for (world = 0; world < 5; world++) {
		if ((1 << world) & m_unk0x00) {
			unsigned int mask;
			if (m_unk0x00 == -1) {
				mask = 1 << world;
			}
			else {
				sel = world;
				mask = 1;
			}

			int first = g_unk0x53ee48[world];
			int last = g_unk0x53ee34[world] - 1 + first;
			for (i = first; i <= last; i++) {
				FUN_004694b0(i - first, i, *(int*) &g_unk0x554470->m_unk0x180[i], &desc);
				m_menuB.FUN_00460b60((sItemDesc*) &desc, mask);
			}

			int n = last - first + 1;
			for (k = 0; k < 8; k++) {
				int save = world * 0x17a0 + (int) g_unk0x53e3bc + k * 0x2f4 + 0x94c;
				FUN_004694b0(n, k + 0x25, save, &desc);
				m_menuB.FUN_00460b60((sItemDesc*) &desc, mask);
				FUN_00469530(k, save, &desc);
				m_menuB.FUN_00460b60((sItemDesc*) &desc, mask);
				n++;
			}
		}
	}

	cUniqueBricks* bricks = (cUniqueBricks*) m_object->m_unk0x1a0;
	int count = bricks->m_count;
	sFileName name;
	for (category = 0; category <= 5; category++) {
		counts[0] = 0;
		counts[1] = 0;
		counts[2] = 0;
		counts[3] = 0;
		counts[4] = 0;
		for (i = 0; i < count; i++) {
			unsigned int brickMask = bricks->FUN_004049e0(i) & m_unk0x00;
			if (brickMask != 0) {
				name = *bricks->FUN_00404830(i, &cat);
				if (cat == category) {
					for (k = 0; k < 5; k++) {
						if (brickMask & (1 << k)) {
							counts[k]++;
						}
					}
				}
			}
		}

		cols[0] = 1;
		cols[1] = 1;
		cols[2] = 1;
		cols[3] = 1;
		cols[4] = 1;
		for (k = 0; k < 5; k++) {
			if (counts[k] > 0) {
				cols[k] = (counts[k] - 1) / 6 + 1;
			}
			quot[k] = counts[k] / cols[k];
			rem[k] = counts[k] - quot[k] * cols[k];
		}

		pos[0] = 0;
		pos[1] = 0;
		pos[2] = 0;
		pos[3] = 0;
		pos[4] = 0;
		for (k = 0; k < 5; k++) {
			left[k] = quot[k];
			acc[k] = rem[k];
			if (acc[k] >= cols[k]) {
				left[k] = quot[k] + 1;
				acc[k] = rem[k] - cols[k];
			}
		}

		for (i = 0; i < count; i++) {
			unsigned int brickMask = bricks->FUN_004049e0(i) & m_unk0x00;
			if (brickMask != 0) {
				name = *bricks->FUN_00404830(i, &cat);
				if (cat == category) {
					FUN_00469590(bricks, (const char*) &name, cat, i, &desc);
					unsigned int visible = 1;
					if (m_unk0x00 == -1) {
						visible = brickMask;
					}
					m_menuB.FUN_00460b60((sItemDesc*) &desc, visible);

					unsigned int rowEnd = 0;
					for (k = 0; k < 5; k++) {
						unsigned int kbit = 1 << k;
						if (brickMask & kbit) {
							if (--left[k] == 0) {
								if (m_unk0x00 == -1) {
									rowEnd |= kbit;
								}
								else {
									rowEnd |= 1;
								}
								int a = acc[k] + rem[k];
								acc[k] = a;
								left[k] = quot[k];
								if (a >= cols[k]) {
									left[k] = quot[k] + 1;
									acc[k] = a - cols[k];
								}
							}
						}
					}

					if (rowEnd != 0 && category != 0) {
						FUN_00469450(cat + 3, &desc);
						m_menuB.FUN_00460b60((sItemDesc*) &desc, rowEnd);
						unsigned int done = 0; // never read (as in the original)
						for (k = 0; k < 5; k++) {
							unsigned int kbit = 1 << k;
							if (rowEnd & kbit) {
								int index = sel;
								if (sel == -1) {
									index = k;
								}
								int number = pos[index] + 1;
								pos[index] = number;
								if ((number & 1) == 0 || number == cols[index]) {
									done |= kbit;
									if (number == cols[index]) {
										unused[k] = 1;
									}
									else {
										unused[k] = (number >> 1) + 1;
									}
								}
							}
						}
					}
				}
			}
		}
	}

	m_menuB.FUN_00461260((sFont*) m_font);
	m_menuB.FUN_00460cd0();
}

// FUNCTION: LEGORACERS2 0x469450
void cCarBuilderScreen::FUN_00469450(int p_a, sCarBuilderItemDesc* p_desc)
{
	p_desc->m_type = p_a;
	p_desc->m_unk0x04 = 9;
	p_desc->m_id = 999;
	p_desc->m_unk0x0c = (int) "Game Data\\Frontend\\Ch Builder Bits\\tick.tga";
	p_desc->m_unk0x10 = 0;
	p_desc->m_unk0x14 = 0;
	p_desc->m_unk0x18 = 0;
	p_desc->m_unk0x1c = 0x57;
	p_desc->m_unk0x20 = -1;
	p_desc->m_unk0x24 = 0;
	p_desc->m_unk0x28 = 0;
	p_desc->m_unk0x2c = 0;
	sCarBuilderIds::FUN_inline_Clear(&p_desc->m_unk0x30);
}

// FUNCTION: LEGORACERS2 0x4694b0
void cCarBuilderScreen::FUN_004694b0(int p_a, int p_b, int p_c, sCarBuilderItemDesc* p_desc)
{
	if (p_b > 0x25) {
		p_b = 0x25;
	}
	p_desc->m_id = p_a;
	p_desc->m_unk0x0c = 0;
	p_desc->m_unk0x10 = 0;
	p_desc->m_type = 1;
	p_desc->m_unk0x04 = 9;
	p_desc->m_unk0x1c = -1;
	p_desc->m_unk0x14 = p_c;
	p_desc->m_unk0x18 = 2;
	p_desc->m_unk0x24 = g_unk0x5327d0[p_b * 2];
	p_desc->m_unk0x28 = 0xe1;
	p_desc->m_unk0x2c = g_unk0x5327d0[p_b * 2 + 1];
	p_desc->m_unk0x20 = -1;
	sCarBuilderIds::FUN_inline_Clear(&p_desc->m_unk0x30);
}

// FUNCTION: LEGORACERS2 0x469530
void cCarBuilderScreen::FUN_00469530(int p_a, int p_b, sCarBuilderItemDesc* p_desc)
{
	p_desc->m_id = p_a;
	p_desc->m_unk0x0c = 0;
	p_desc->m_unk0x10 = 0;
	p_desc->m_type = 0xb;
	p_desc->m_unk0x04 = -1;
	p_desc->m_unk0x1c = -1;
	p_desc->m_unk0x14 = p_b;
	p_desc->m_unk0x18 = 2;
	p_desc->m_unk0x24 = g_unk0x5327d0[74];
	p_desc->m_unk0x28 = 0xe1;
	p_desc->m_unk0x2c = g_unk0x5327d0[75];
	p_desc->m_unk0x20 = -1;
	sCarBuilderIds::FUN_inline_Clear(&p_desc->m_unk0x30);
}

// FUNCTION: LEGORACERS2 0x469590
void cCarBuilderScreen::FUN_00469590(cUniqueBricks* p_bricks, const char* p_name, int p_flag, int p_id, sCarBuilderItemDesc* p_desc)
{
	p_desc->m_type = p_flag + 3;
	p_desc->m_unk0x04 = 9;
	p_desc->m_id = p_id;
	p_desc->m_unk0x1c = -1;
	p_desc->m_unk0x0c = 0;
	p_desc->m_unk0x10 = (int) p_name;
	p_desc->m_unk0x14 = 0;
	p_desc->m_unk0x18 = 1;
	*(float*) &p_desc->m_unk0x24 = p_bricks->FUN_00404920(p_id);
	p_desc->m_unk0x28 = p_bricks->FUN_00404960(p_id);
	*(float*) &p_desc->m_unk0x2c = p_bricks->FUN_004049a0(p_id);
	if (p_flag == 0) {
		p_desc->m_unk0x20 = FUN_0046a200(p_name);
	}
	else {
		p_desc->m_unk0x20 = -1;
	}
	for (int i = 0; i < 5; i++) {
		p_desc->m_unk0x30.m_ids[i] = -1;
	}
}

// FUNCTION: LEGORACERS2 0x469630
void cCarBuilderScreen::FUN_00469630()
{
	int info[7];
	m_menuB.FUN_00461b10((sMenuSelection*) info);
	FUN_004696e0();
	int level = m_object->m_unk0x68;
	if (info[0] == 3) {
		if (level > 0) {
			goto call740;
		}
		goto check;
	}
	else {
		if (info[0] < 2 || info[0] > 8) {
			goto other;
		}
	check:
		if (level != 0) {
			goto other;
		}
	call740:
		m_menuB.FUN_00461740();
		goto done;
	}
other:
	if (level < 0x14 || info[0] < 3 || info[0] > 8) {
		m_menuB.FUN_00461150();
	}
	else {
		m_menuB.FUN_004618d0(-1);
	}
done:
	m_menuB.FUN_00461aa0();
	m_object->FUN_00401b80();
	m_state = 1;
	g_unk0x554490->FUN_0045faf0(0, 3, -1.0f, m_unk0x0c);
}

// FUNCTION: LEGORACERS2 0x4696e0
void cCarBuilderScreen::FUN_004696e0()
{
	int level = m_object->m_unk0x68;
	int a = 0;
	int b = 0;
	int c = 0;
	if (level == 0) {
		a = 1;
	}
	else if ((level > 0) && (level < 0x14)) {
		c = 1;
	}
	int i = 0;
	do {
		int v = a;
		if (i != 0) {
			v = c;
		}
		m_menuB.FUN_00461c20(2, i, v, 0);
		i++;
	} while (i < 6);
	if (a) {
		m_menuB.FUN_00461b80(2, 0, 0);
	}
	else {
		m_menuB.FUN_00461b80(2, 1, 0);
	}
	b = 0;
	if (level >= 2) {
		b = 1;
	}
	i = 2;
	do {
		if (i != 3) {
			int v;
			if (m_unk0x00 == -1) {
				v = m_player;
			}
			else {
				v = 0;
			}
			if (i == 2) {
				v = 0;
			}
			m_menuB.FUN_00461c20(i, 999, b, v);
		}
		i++;
	} while (i < 9);
}

// FUNCTION: LEGORACERS2 0x4698e0
void cCarBuilderScreen::FUN_004698e0()
{
	if (m_unk0x27dc != -1) {
		cHudResources* mgr = g_unk0x554470;
		mgr->FUN_004291e0((cObject**) &m_unk0x27d8, m_unk0x27dc);
		m_unk0x27d8 = 0;
		m_unk0x27dc = -1;
	}
}

struct sCbSliderRect {
	int m_v0;
	int m_v1;
	int m_v2;
	int m_v3;
};

// FUNCTION: LEGORACERS2 0x4697a0
void cCarBuilderScreen::FUN_004697a0()
{
	if (m_unk0x27dc == -1) {
		m_unk0x27dc = g_unk0x554470->FUN_00429180((cObject**) &m_unk0x27d8);
	}
	sCbSliderRect r = *(sCbSliderRect*) ((char*) g_unk0x53e3c0 + m_unk0x0c * 0x344 + 0x370);
	int v0 = r.m_v0;
	int v1 = r.m_v1;
	int v2 = r.m_v2;
	int v3 = r.m_v3;
	char* limits = (char*) g_unk0x554494;
	int lim0 = *(int*) (limits + 0x458);
	int lim1 = *(int*) (limits + 0x470);
	int lim2 = *(int*) (limits + 0x460);
	int lim3 = *(int*) (limits + 0x468);
	if (v0 < lim0 - 8 || v0 >= lim0) {
		v0 = lim0 - 8;
	}
	if (v1 < lim1 - 8 || v1 >= lim1) {
		v1 = lim1 - 8;
	}
	if (v2 < lim2 - 8 || v2 >= lim2) {
		v2 = lim2 - 8;
	}
	if (v3 < lim3 - 8 || v3 >= lim3) {
		v3 = lim3 - 8;
	}
	((cHudSprite*) m_unk0x27d8)->FUN_0044f570(v0);
	((cHudSprite*) m_unk0x27d8)->FUN_0044f690(v1);
	((cHudSprite*) m_unk0x27d8)->FUN_0044f650(0);
	((cHudSprite*) m_unk0x27d8)->FUN_0044f5d0(v2, 0);
	((cHudSprite*) m_unk0x27d8)->FUN_0044f610(v3);
	((cHudSprite*) m_unk0x27d8)->FUN_0044f6e0(4);
}

// FUNCTION: LEGORACERS2 0x469920
void cCarBuilderScreen::FUN_00469920()
{
	if (m_unk0x27bc == -1) {
		m_unk0x27bc = g_unk0x554470->FUN_00429220((cObject**) &m_unk0x27b8);
	}
	((cHudScene*) m_unk0x27b8)->m_ambient = *(sHudColour*) &g_unk0x5714b0;
	((cHudScene*) m_unk0x27b8)->FUN_004bedb0();

	sCbLight* lt = g_unk0x5714e8;
	void** ptr = &m_ptrs3[0];
	do {
		if (((int*) ptr)[3] == -1) {
			((int*) ptr)[3] = g_unk0x554470->FUN_004292a0((cObject**) ptr);
			((sVec3*) lt->m_dir)->FUN_004a4c80();
			cHudLight* light = (cHudLight*) *ptr;
			light->m_params.m_ambient = *(sHudVec4*) lt->m_a;
			light->m_params.m_diffuse = *(sHudVec4*) lt->m_b;
			light->m_params.m_specular = *(sHudVec4*) lt->m_c;
			light->m_params.m_direction = *(sHudVec3*) lt->m_dir;
			light->m_params.FUN_004bed30(1);
			light->FUN_004bef60();
		}
		lt++;
		ptr++;
	} while (lt->m_dir < g_unk0x5714e8[3].m_dir);
}

// FUNCTION: LEGORACERS2 0x469a30
void cCarBuilderScreen::FUN_00469a30()
{
	for (int i = 2; i >= 0; i--) {
		if (m_handles3[i] != -1) {
			cHudResources* mgr = g_unk0x554470;
			mgr->FUN_00429320((cObject**) &m_ptrs3[i], m_handles3[i]);
			m_handles3[i] = -1;
			m_ptrs3[i] = 0;
		}
	}
	if (m_unk0x27bc != -1) {
		cHudResources* mgr = g_unk0x554470;
		mgr->FUN_00429280((cObject**) &m_unk0x27b8, m_unk0x27bc);
		m_unk0x27bc = -1;
		m_unk0x27b8 = 0;
	}
}

// FUNCTION: LEGORACERS2 0x469c10
void cCarBuilderScreen::FUN_00469c10()
{
	for (int i = 1; i >= 0; i--) {
		if (m_handles2[i] != -1) {
			cHudResources* mgr = g_unk0x554470;
			mgr->FUN_00429130((cObject**) &m_ptrs2[i], m_handles2[i]);
			m_handles2[i] = -1;
			m_ptrs2[i] = 0;
		}
	}
}

// FUNCTION: LEGORACERS2 0x469aa0
void cCarBuilderScreen::FUN_00469aa0()
{
	int i;
	int* handle = m_handles2;
	for (i = 2; i != 0; i--) {
		*handle = g_unk0x554470->FUN_004290b0((cObject**) (handle + 2));
		handle++;
	}
	float width = (float) g_unk0x65307c->m_width;
	cHudCamera* camera = (cHudCamera*) m_ptrs2[0];
	float height = (float) g_unk0x65307c->m_height;
	int y1 = FUN_inline_FloatToInt(g_unk0x5327bc * height);
	int x1 = FUN_inline_FloatToInt(g_unk0x5327b8 * width);
	int y0 = FUN_inline_FloatToInt(g_unk0x5327b4 * height);
	int x0 = FUN_inline_FloatToInt(g_unk0x5327b0 * width);
	camera->FUN_004ba810(sHudRect(x0, y0, x1, y1));
	{ float fov = g_unk0x53291c; camera->m_unk0x1a4 = fov; }
	camera->FUN_004ba3b0();

	camera = (cHudCamera*) m_ptrs2[1];
	y1 = FUN_inline_FloatToInt(g_unk0x5327cc * height);
	x1 = FUN_inline_FloatToInt(g_unk0x5327c8 * width);
	y0 = FUN_inline_FloatToInt(g_unk0x5327c4 * height);
	x0 = FUN_inline_FloatToInt(g_unk0x5327c0 * width);
	camera->FUN_004ba810(sHudRect(x0, y0, x1, y1));
	{ float fov = g_unk0x532920; camera->m_unk0x1a4 = fov; }
	camera->FUN_004ba3b0();

	m_unk0x27b0 = 0.0f;
	m_unk0x27b4 = g_unk0x5715b8;
	FUN_00469c50(0.0f);
}

// FUNCTION: LEGORACERS2 0x469c50
void cCarBuilderScreen::FUN_00469c50(float p_dt)
{
	float dist = 1.0f;
	float scale = 1.0f;
	float zoom = 0.0f;
	sVec3 off;
	sVec3 base;

	if (m_unk0x10 & 4) {
		off = g_unk0x571498;
		base = g_unk0x5715c0;
		scale = 1.2f;
	}
	else {
		base = g_unk0x571470;
		off = g_unk0x5715e8;
		float* box = (float*) *(int*) ((char*) m_unk0x24 + 0xc);
		if (box != 0) {
			if (m_selected > -1) {
				int index;
				if (m_selected >= m_countA) {
					index = 0x25;
				}
				else {
					index = g_unk0x53ee48[m_player] + m_selected;
				}
				zoom = ((float*) g_unk0x5327d0)[index * 2];
				if (zoom > 0.001f) {
					dist = 1.0f / zoom;
				}
			}
			scale = dist;
			float w = -box[3];
			float w2 = box[6]; // match-only: the named copy gives the original's fld / fcomp st(1) compare
			if (w2 > w) {
				w = box[6];
			}
			if (w > 2.2f) {
				dist = w * 0.45454544f * dist;
			}
			float h = box[8] - box[5];
			if (h > 6.0f) {
				scale = (h * (1.0f / 6.0f)) * scale;
			}
			zoom = (box[5] + box[8]) * 0.5f + 0.2f;
			if (dist < 1.0f) {
				dist = 1.0f;
			}
			if (scale < 1.0f) {
				scale = 1.0f;
			}
		}
	}

	sVec3 up = g_unk0x571488;
	up.m_x = g_unk0x571488.m_x * dist; // match-only: written out (the original reads x from the global); = up *= dist
	up.m_y *= dist;
	up.m_z *= dist;
	sVec3 a = off;
	a += up;
	sVec3 t = base;
	t.m_z += zoom;
	sVec3 b = off;
	a += t;
	b += t;
	((cHudCamera*) m_ptrs2[0])->FUN_004bb120((sHudVec3*) &a, (sHudVec3*) &b, (sHudVec3*) &g_unk0x5714b8);

	sVec3 orbit;
	orbit.FUN_inline_Set((float) cos(m_unk0x27b0) * g_unk0x532924, 0.0f, (float) sin(m_unk0x27b0) * g_unk0x532924);
	orbit += g_unk0x5714d8;
	orbit *= scale;
	sVec3 eye = off;
	eye += orbit;
	sVec3 target = off;
	target += g_unk0x5714c8;
	((cHudCamera*) m_ptrs2[1])->FUN_004bb120((sHudVec3*) &eye, (sHudVec3*) &target, (sHudVec3*) &g_unk0x5715d0);
	m_unk0x27b0 = p_dt * m_unk0x27b4 + m_unk0x27b0;
}

// FUNCTION: LEGORACERS2 0x469fc0
void cCarBuilderScreen::FUN_00469fc0()
{
	char buffer[12];
	sprintf(buffer, "x%d", 0x14 - m_object->m_unk0x68);
	m_texts[5]->FUN_004b3b70(buffer, 8, 0);
}

// FUNCTION: LEGORACERS2 0x46a000
int cCarBuilderScreen::FUN_0046a000(int* p_out)
{
	*p_out = m_unk0x10;
	int state = m_state;
	if (state == 1) {
		return FUN_0046a040();
	}
	int result = -1;
	switch (state) {
	case 0:
		result = 0;
		break;
	case 2:
		return 6;
	case 3:
		return 10;
	}
	return result;
}

// FUNCTION: LEGORACERS2 0x46a040
int cCarBuilderScreen::FUN_0046a040()
{
	int info[7];
	int result = -1;
	m_menuB.FUN_00461b10((sMenuSelection*) info);
	switch (info[0]) {
	case 0:
		result = 1;
		break;
	case 1:
		result = 2;
		break;
	case 2:
		result = 3;
		break;
	case 3:
		result = 4;
		break;
	case 4:
	case 5:
	case 6:
	case 7:
	case 8:
		result = 5;
		break;
	case 9:
		result = 7;
		break;
	case 10:
		result = 8;
		break;
	case 11:
		result = 9;
	}
	return result;
}

// FUNCTION: LEGORACERS2 0x46a100
void cCarBuilderScreen::FUN_0046a100(sVec3* p_out)
{
	int info[7];
	int ok;
	if (m_unk0x10 & 4) {
		m_menuB.FUN_00461b10((sMenuSelection*) info);
		if ((info[0] == 0xb) && (info[5] != 0)) {
			sCarBuilderListEntry* entry = (sCarBuilderListEntry*) info[5];
			sCarBuilderRec* rec = &entry->m_recs[entry->m_index];
			int a = rec->m_a;
			int b = rec->m_b;
			ok = m_object->m_unk0x1a0->FUN_00405cf0(a, b, p_out, 1);
		}
		else {
			ok = m_object->FUN_00401f80(p_out, 1);
		}
		p_out->m_x = g_unk0x571498.m_x + p_out->m_x;
		p_out->m_y = g_unk0x571498.m_y + p_out->m_y;
		p_out->m_z = g_unk0x571498.m_z + p_out->m_z;
	}
	else {
		if (m_selected <= -1) {
			goto fallback;
		}
		sCarBuilderListEntry* entry = (sCarBuilderListEntry*) m_list[m_selected];
		if (!entry) {
			goto fallback;
		}
		sCarBuilderRec* rec = &entry->m_recs[entry->m_index];
		int a = rec->m_a;
		int b = rec->m_b;
		ok = m_object->m_unk0x1a0->FUN_00405cf0(a, b, p_out, 1);
		p_out->m_x = g_unk0x5715e8.m_x + p_out->m_x;
		p_out->m_y = g_unk0x5715e8.m_y + p_out->m_y;
		p_out->m_z = g_unk0x5715e8.m_z + p_out->m_z;
	}
	if (ok) {
		return;
	}
fallback:
	p_out->m_x = g_unk0x5715f8.m_x;
	p_out->m_y = g_unk0x5715f8.m_y;
	p_out->m_z = g_unk0x5715f8.m_z;
}

// GLOBAL: LEGORACERS2 0x546b94
const char* g_unk0x546b94[41] = {
	"sandy police chassis", "Chassis beach bug", "Chassis CG4x4", "Chassis digger", "Chassis dumptruck",
	"Chassis firetruck", "Chassis postvan", "Sandy Bonus Car", "arctic utility chassis",
	"arctic skidoo chassis", "arctic buggy chassis", "arctic arm vehicle chassis",
	"arctic outpost chassis", "arctic small skidoo chassis", "arctic surfer",
	"arctic snow plough chassis", "adventures brown pickup chassis", "Chassis Bugatti",
	"Chassis Cattruck", "Chassis dino catcher", "chassis dino chasecar", "Chassis Jeep",
	"Chassis Tritruck", "Chassis Truck", "LOM buggy chassis", "LOM buggy2 chassis",
	"LOM buggy3 chassis", "LOM buggy4 chassis", "lom_hover chassis", "lom_hover2 chassis",
	"lom_hover3 chassis", "lom ATV chassis", "chill_chassis", "duster_chassis", "freeze_chassis",
	"ghost chassis", "lightor_chassis", "snake_chassis", "warrior_chassis", "Rocket Racer Chassis", 0};

// FUNCTION: LEGORACERS2 0x46a200
int cCarBuilderScreen::FUN_0046a200(const char* p_name)
{
	int i = 0;
	const char** entry = g_unk0x546b94;
	do {
		if (!FUN_004059a0(*entry, p_name)) {
			entry++;
			i++;
		}
		else {
			return i;
		}
	} while ((int) entry < (int) &g_unk0x546b94[41]);
	return -1;
}

// SYNTHETIC: LEGORACERS2 0x467db0
// cCarBuilder::`scalar deleting destructor'
