#include "carbuilderscreen.h"

#include "maths.h"
#include "memmanager.h"
#include "name.h"
#include "carbuilderwheel.h"

#include <stdio.h>

// ci-ui merge: views of other units forward inline to the real classes.
#include "carbuilder.h"
#include "uniquebricks.h"
#include "carbrickdisplay.h"
inline int cCarBuilderObject::FUN_00401f80(sVec3* p_out, int p_flag) { return ((cCarBuilder*) this)->FUN_00401f80(p_out, p_flag); }
inline void cCarBuilderObject::FUN_00401b80() { ((cCarBuilder*) this)->FUN_00401b80(); }
inline void cCarBuilderObject::FUN_00401ee0() { ((cCarBuilder*) this)->FUN_00401ee0(); }
inline int cCarBuilderPart::FUN_00405cf0(int p_a, int p_b, sVec3* p_out, int p_flag) { return ((cUniqueBricks*) this)->FUN_00405cf0(p_a, p_b, p_out, p_flag); }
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

struct sCbVec3Init {
	sCbVec3Init(float p_x, float p_y, float p_z)
	{
		m_x = p_x;
		m_y = p_y;
		m_z = p_z;
	}
	float m_x;
	float m_y;
	float m_z;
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
// GLOBAL: LEGORACERS2 0x5327c0
const float g_unk0x5327c0 = 0.615f;
// GLOBAL: LEGORACERS2 0x5327c4
const float g_unk0x5327c4 = 0.36f;
// GLOBAL: LEGORACERS2 0x5327c8
const float g_unk0x5327c8 = 0.365f;
// GLOBAL: LEGORACERS2 0x532908
const float g_unk0x532908 = 0.9f;

// GLOBAL: LEGORACERS2 0x546b90
float g_unk0x546b90 = 0.5f;

// 0x4663f0
// GLOBAL: LEGORACERS2 0x5715a0
sName24 g_unk0x5715a0("noname");

// 0x466410
// GLOBAL: LEGORACERS2 0x57147c
float g_unk0x57147c = 1.0f / g_unk0x546b90;

// 0x466440
// GLOBAL: LEGORACERS2 0x5714a4
float g_unk0x5714a4 = 1.0f / g_unk0x5327ac;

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

// FUNCTION: LEGORACERS2 0x467380
sCarBuilderEntry::sCarBuilderEntry(int p_type, const sVec3& p_a, const sVec3& p_b, const sVec3& p_c)
{
	m_type = p_type;
	m_a = p_a;
	m_b = p_b;
	m_c = p_c;
}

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
sCbVec3Init g_unk0x5715c0(-0.2f, 0.0f, 0.4f);

// 0x4675e0
// GLOBAL: LEGORACERS2 0x571470
sCbVec3Init g_unk0x571470(0.0f, 0.0f, 0.0f);

// 0x467610
// GLOBAL: LEGORACERS2 0x5714b8
sCbVec3Init g_unk0x5714b8(-1.0f, 0.0f, 0.0f);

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

// 0x4677c0: the dynamic initialiser of the three light set tables (five vectors each: three
// colours, a colour scale and a direction; provisional).
// GLOBAL: LEGORACERS2 0x5714e8
sCbVec3Init g_unk0x5714e8[15] = {
	sCbVec3Init(0.5f, 0.5f, 0.5f), sCbVec3Init(1.0f, 1.0f, 1.0f), sCbVec3Init(1.0f, 1.0f, 0.5f),
	sCbVec3Init(0.5f, 0.5f, 1.0f), sCbVec3Init(0.0f, -1.0f, 0.0f),
	sCbVec3Init(0.7f, 0.7f, 0.7f), sCbVec3Init(1.0f, 1.0f, 1.0f), sCbVec3Init(1.0f, 1.0f, 1.0f),
	sCbVec3Init(1.0f, 1.0f, 1.0f), sCbVec3Init(3.0f, -1.0f, 1.0f),
	sCbVec3Init(0.5f, 0.5f, 0.5f), sCbVec3Init(1.0f, 1.0f, 1.0f), sCbVec3Init(1.0f, 1.0f, 0.2f),
	sCbVec3Init(0.2f, 0.3f, 1.0f), sCbVec3Init(-1.0f, -1.0f, 0.0f),
};

// FUNCTION: LEGORACERS2 0x467af0
cCarBuilderScreen::cCarBuilderScreen() : m_unk0x00(0), m_player(-1), m_state(-1), m_unk0x14(0), m_menuB(800)
{
	m_unk0x27bc = -1;
	m_unk0x27dc = -1;
	m_handles2[0] = -1;
	m_handles2[1] = -1;
	m_handles3[0] = -1;
	m_handles3[1] = -1;
	m_handles3[2] = -1;
	m_texts[0] = 0;
	m_texts[1] = 0;
	m_texts[2] = 0;
	m_texts[3] = 0;
	m_texts[4] = 0;
	m_texts[5] = 0;
}

// FUNCTION: LEGORACERS2 0x467b80
cCarBuilderScreen::~cCarBuilderScreen()
{
}

extern sFileName g_wheelModels[14]; // 0x56d998 (legocar.cpp)
#define g_unk0x56d998 ((char (*)[0x80]) g_wheelModels)
extern int g_unk0x5327d0[]; // pairs of floats (copied as raw dwords)
extern int g_unk0x5328f8;
extern int g_unk0x5328fc;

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
	int offset = 0x34;
	do {
		cModel* model = *(cModel**) ((char*) m_wheelModels + offset);
		if (model) {
			if (g_modelCache.FUN_004a7a70(model)) {
				*(cModel**) ((char*) m_wheelModels + offset) = 0;
			}
		}
		offset -= 4;
	} while (offset >= 0);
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

// FUNCTION: LEGORACERS2 0x469450
void FUN_00469450(int p_a, sCarBuilderItemDesc* p_desc)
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
void FUN_004694b0(int p_a, int p_b, int p_c, sCarBuilderItemDesc* p_desc)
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
void FUN_00469530(int p_a, int p_b, sCarBuilderItemDesc* p_desc)
{
	p_desc->m_id = p_a;
	p_desc->m_unk0x0c = 0;
	p_desc->m_unk0x10 = 0;
	p_desc->m_type = 0xb;
	p_desc->m_unk0x04 = -1;
	p_desc->m_unk0x1c = -1;
	p_desc->m_unk0x14 = p_b;
	p_desc->m_unk0x18 = 2;
	p_desc->m_unk0x24 = g_unk0x5328f8;
	p_desc->m_unk0x28 = 0xe1;
	p_desc->m_unk0x2c = g_unk0x5328fc;
	p_desc->m_unk0x20 = -1;
	sCarBuilderIds::FUN_inline_Clear(&p_desc->m_unk0x30);
}

// FUNCTION: LEGORACERS2 0x469590
void cCarBuilderScreen::FUN_00469590(cUniqueBricks* p_bricks, const char* p_name, int p_flag, int p_id, sCarBuilderItemDesc* p_desc)
{
	p_desc->m_type = p_flag + 3;
	p_desc->m_unk0x10 = (int) p_name;
	p_desc->m_unk0x04 = 9;
	p_desc->m_id = p_id;
	p_desc->m_unk0x1c = -1;
	p_desc->m_unk0x0c = 0;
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
	sCarBuilderIds::FUN_inline_Clear(&p_desc->m_unk0x30);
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

// FUNCTION: LEGORACERS2 0x469a30
void cCarBuilderScreen::FUN_00469a30()
{
	int* handle = &m_handles3[2];
	int i = 3;
	do {
		if (*handle != -1) {
			cHudResources* mgr = g_unk0x554470;
			mgr->FUN_00429320((cObject**) (handle - 3), *handle);
			*handle = -1;
			*(void**) (handle - 3) = 0;
		}
		handle--;
		i--;
	} while (i);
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
	int* handle = &m_handles2[1];
	int i = 2;
	do {
		if (*handle != -1) {
			cHudResources* mgr = g_unk0x554470;
			mgr->FUN_00429130((cObject**) (handle + 2), *handle);
			*handle = -1;
			*(void**) (handle + 2) = 0;
		}
		handle--;
		i--;
	} while (i);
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
			ok = m_object->m_unk0x1a0->FUN_00405cf0(rec->m_a, rec->m_b, p_out, 1);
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
		ok = m_object->m_unk0x1a0->FUN_00405cf0(rec->m_a, rec->m_b, p_out, 1);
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
