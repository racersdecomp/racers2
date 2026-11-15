#include "maths.h"
#include "maths.h"
#include "scrollingmenu.h"

// Unit 0x4658c0 - 0x4663c0: the table of nine-patch frame pieces of the character builder screen
// ("Game Data\\Frontend\\Ch Builder Bits\\ch *.tga"; the pieces are named "TopDown1-8" and "ThreeD0-8").
// The only code is the dynamic initialiser of the table: 0x4658d0 is the maths.h 2 pi initialiser,
// 0x4658f0 (2759 bytes, no caller: it is run by the C runtime) fills the table. It has no FUNCTION
// annotation; the constructor below reproduces its stores in the original order. The table is made of
// sIconDesc entries (scrollingmenu.h); the first entry has no name, the last 17 are named.

// Eighteen pieces.
struct sChFrameTable {
	sChFrameTable();
	sIconDesc m_e[18];
};

// GLOBAL: LEGORACERS2 0x53277c
static const float k_unk0x53277c = 0.015f;

// GLOBAL: LEGORACERS2 0x532780
static const float k_unk0x532780 = 0.315f;

// GLOBAL: LEGORACERS2 0x532784
static const float k_unk0x532784 = 0.585f;

// GLOBAL: LEGORACERS2 0x532788
static const float k_unk0x532788 = 0.5f;

// GLOBAL: LEGORACERS2 0x53278c
static const float k_unk0x53278c = 0.615f;

// GLOBAL: LEGORACERS2 0x532790
static const float k_unk0x532790 = 0.36f;

// GLOBAL: LEGORACERS2 0x532794
static const float k_unk0x532794 = 0.365f;

// GLOBAL: LEGORACERS2 0x532798
static const float k_unk0x532798 = 0.455f;

// GLOBAL: LEGORACERS2 0x53279c
static const float k_unk0x53279c = 0.07f;

#define k_texTL "Game Data\\Frontend\\Ch Builder Bits\\ch top left.tga"
#define k_texTM "Game Data\\Frontend\\Ch Builder Bits\\ch top mid.tga"
#define k_texTR "Game Data\\Frontend\\Ch Builder Bits\\ch top right.tga"
#define k_texL "Game Data\\Frontend\\Ch Builder Bits\\ch left.tga"
#define k_texM "Game Data\\Frontend\\Ch Builder Bits\\ch middle.tga"
#define k_texR "Game Data\\Frontend\\Ch Builder Bits\\ch right.tga"
#define k_texBL "Game Data\\Frontend\\Ch Builder Bits\\ch bottom left.tga"
#define k_texBM "Game Data\\Frontend\\Ch Builder Bits\\ch bottom mid.tga"
#define k_texBR "Game Data\\Frontend\\Ch Builder Bits\\ch bottom right.tga"

// The pieces are elements 8-25 (0x5463d8) of the car builder screen's 26-entry icon table g_unk0x5461b8
// (carbuilderscreen.cpp, static entries 0-7 and the name of entry 8): one array in the original, partly
// static, partly filled by this initialiser. cCarBuilderScreen passes all 26 to cIconSet::FUN_00460690,
// so the pieces must be built inside that array (a separate object left 18 empty entries with a null
// texture name there: crash in the standalone build, notes/workers/sb1.md).
extern sIconDesc g_unk0x5461b8[26];

inline void* operator new(size_t, void* p_where)
{
	return p_where;
}

struct sChFrameInit {
	sChFrameInit() { new (&g_unk0x5461b8[8]) sChFrameTable; }
};

static sChFrameInit s_chFrameInit;

sChFrameTable::sChFrameTable()
{
	// the original has this name as static data (the rest is filled by the initialiser)
	m_e[0].m_name = "TopDown0";
	m_e[3].m_unk0x10 = k_unk0x532784 * 0.05f;
	m_e[0].m_unk0x0c = m_e[3].m_unk0x10 + k_unk0x53277c;
	m_e[0].m_unk0x04 = k_unk0x53277c;
	m_e[0].m_unk0x08 = k_unk0x532780;
	m_e[0].m_unk0x10 = m_e[3].m_unk0x10 + k_unk0x532780;
	m_e[0].m_unk0x14 = 0.0f;
	m_e[0].m_unk0x18 = 0.0f;
	m_e[0].m_r = 255;
	m_e[0].m_g = 255;
	m_e[0].m_b = 255;
	m_e[0].m_a = 255;
	m_e[0].m_texture = k_texTL;
	m_e[1].m_unk0x04 = m_e[0].m_unk0x0c;
	m_e[2].m_unk0x0c = k_unk0x532784 + k_unk0x53277c;
	m_e[0].m_unk0x24 = 0.0f;
	m_e[0].m_unk0x28 = 1.0f;
	m_e[0].m_unk0x2c = 1.0f;
	m_e[0].m_unk0x30 = 0.0f;
	m_e[0].m_unk0x34 = 0;
	m_e[0].m_unk0x38 = 7;
	m_e[1].m_unk0x0c = m_e[2].m_unk0x0c - m_e[3].m_unk0x10;
	m_e[0].m_unk0x3c = 0;
	m_e[0].m_unk0x40 = 5;
	m_e[1].m_name = "TopDown1";
	m_e[1].m_unk0x08 = k_unk0x532780;
	m_e[1].m_unk0x14 = 0.0f;
	m_e[1].m_unk0x18 = 0.0f;
	m_e[1].m_r = 255;
	m_e[1].m_g = 255;
	m_e[1].m_unk0x10 = m_e[0].m_unk0x10;
	m_e[1].m_b = 255;
	m_e[1].m_a = 255;
	m_e[2].m_unk0x04 = m_e[1].m_unk0x0c;
	m_e[1].m_texture = k_texTM;
	m_e[1].m_unk0x24 = 0.0f;
	m_e[1].m_unk0x28 = 1.0f;
	m_e[1].m_unk0x2c = 1.0f;
	m_e[2].m_unk0x10 = m_e[0].m_unk0x10;
	m_e[1].m_unk0x30 = 0.0f;
	m_e[1].m_unk0x34 = 0;
	m_e[1].m_unk0x38 = 7;
	m_e[1].m_unk0x3c = 0;
	m_e[1].m_unk0x40 = 5;
	m_e[2].m_name = "TopDown2";
	m_e[2].m_unk0x08 = k_unk0x532780;
	m_e[2].m_unk0x14 = 0.0f;
	m_e[2].m_unk0x18 = 0.0f;
	m_e[2].m_r = 255;
	m_e[2].m_g = 255;
	m_e[2].m_b = 255;
	m_e[2].m_a = 255;
	m_e[2].m_texture = k_texTR;
	m_e[2].m_unk0x24 = 0.0f;
	m_e[2].m_unk0x28 = 1.0f;
	m_e[2].m_unk0x2c = 1.0f;
	m_e[2].m_unk0x30 = 0.0f;
	m_e[2].m_unk0x34 = 0;
	m_e[3].m_unk0x08 = m_e[0].m_unk0x10;
	m_e[2].m_unk0x38 = 7;
	m_e[3].m_unk0x0c = m_e[0].m_unk0x0c;
	m_e[6].m_unk0x10 = k_unk0x532788 + k_unk0x532780;
	m_e[3].m_unk0x04 = k_unk0x53277c;
	m_e[4].m_unk0x0c = m_e[1].m_unk0x0c;
	m_e[5].m_unk0x04 = m_e[1].m_unk0x0c;
	m_e[2].m_unk0x3c = 0;
	m_e[3].m_unk0x10 = m_e[6].m_unk0x10 - m_e[3].m_unk0x10;
	m_e[5].m_unk0x0c = m_e[2].m_unk0x0c;
	m_e[2].m_unk0x40 = 5;
	m_e[3].m_name = "TopDown3";
	m_e[3].m_unk0x14 = 0.0f;
	m_e[3].m_unk0x18 = 0.0f;
	m_e[3].m_r = 255;
	m_e[3].m_g = 255;
	m_e[4].m_unk0x04 = m_e[0].m_unk0x0c;
	m_e[5].m_unk0x10 = m_e[3].m_unk0x10;
	m_e[4].m_unk0x08 = m_e[0].m_unk0x10;
	m_e[6].m_unk0x04 = k_unk0x53277c;
	m_e[4].m_unk0x10 = m_e[3].m_unk0x10;
	m_e[3].m_b = 255;
	m_e[3].m_a = 255;
	m_e[5].m_unk0x08 = m_e[0].m_unk0x10;
	m_e[3].m_texture = k_texL;
	m_e[3].m_unk0x24 = 0.0f;
	m_e[6].m_unk0x0c = m_e[0].m_unk0x0c;
	m_e[3].m_unk0x28 = 1.0f;
	m_e[3].m_unk0x2c = 1.0f;
	m_e[3].m_unk0x30 = 0.0f;
	m_e[3].m_unk0x34 = 0;
	m_e[3].m_unk0x38 = 7;
	m_e[3].m_unk0x3c = 0;
	m_e[3].m_unk0x40 = 5;
	m_e[4].m_name = "TopDown4";
	m_e[4].m_unk0x14 = 0.0f;
	m_e[4].m_unk0x18 = 0.0f;
	m_e[4].m_r = 255;
	m_e[4].m_g = 255;
	m_e[4].m_b = 255;
	m_e[4].m_a = 255;
	m_e[4].m_texture = k_texM;
	m_e[4].m_unk0x24 = 0.0f;
	m_e[4].m_unk0x28 = 1.0f;
	m_e[4].m_unk0x2c = 1.0f;
	m_e[4].m_unk0x30 = 0.0f;
	m_e[4].m_unk0x34 = 0;
	m_e[4].m_unk0x38 = 7;
	m_e[4].m_unk0x3c = 0;
	m_e[4].m_unk0x40 = 5;
	m_e[5].m_name = "TopDown5";
	m_e[5].m_unk0x14 = 0.0f;
	m_e[5].m_unk0x18 = 0.0f;
	m_e[5].m_r = 255;
	m_e[5].m_g = 255;
	m_e[5].m_b = 255;
	m_e[5].m_a = 255;
	m_e[5].m_texture = k_texR;
	m_e[5].m_unk0x24 = 0.0f;
	m_e[5].m_unk0x28 = 1.0f;
	m_e[5].m_unk0x2c = 1.0f;
	m_e[5].m_unk0x30 = 0.0f;
	m_e[5].m_unk0x34 = 0;
	m_e[5].m_unk0x38 = 7;
	m_e[5].m_unk0x3c = 0;
	m_e[5].m_unk0x40 = 5;
	m_e[6].m_name = "TopDown6";
	m_e[6].m_unk0x08 = m_e[3].m_unk0x10;
	m_e[7].m_unk0x04 = m_e[0].m_unk0x0c;
	m_e[7].m_unk0x08 = m_e[3].m_unk0x10;
	m_e[7].m_unk0x0c = m_e[1].m_unk0x0c;
	m_e[7].m_unk0x10 = m_e[6].m_unk0x10;
	m_e[8].m_unk0x04 = m_e[1].m_unk0x0c;
	m_e[8].m_unk0x08 = m_e[3].m_unk0x10;
	m_e[9].m_unk0x0c = k_unk0x53278c + k_unk0x532794 * k_unk0x53279c;
	m_e[8].m_unk0x0c = m_e[2].m_unk0x0c;
	m_e[8].m_unk0x10 = m_e[6].m_unk0x10;
	m_e[9].m_unk0x04 = k_unk0x53278c;
	m_e[6].m_unk0x14 = 0.0f;
	m_e[6].m_unk0x18 = 0.0f;
	m_e[6].m_r = 255;
	m_e[6].m_g = 255;
	m_e[6].m_b = 255;
	m_e[6].m_a = 255;
	m_e[6].m_texture = k_texBL;
	m_e[6].m_unk0x24 = 0.0f;
	m_e[6].m_unk0x28 = 1.0f;
	m_e[6].m_unk0x2c = 1.0f;
	m_e[6].m_unk0x30 = 0.0f;
	m_e[6].m_unk0x34 = 0;
	m_e[6].m_unk0x38 = 7;
	m_e[6].m_unk0x3c = 0;
	m_e[6].m_unk0x40 = 5;
	m_e[7].m_name = "TopDown7";
	m_e[7].m_unk0x14 = 0.0f;
	m_e[7].m_unk0x18 = 0.0f;
	m_e[7].m_r = 255;
	m_e[7].m_g = 255;
	m_e[7].m_b = 255;
	m_e[7].m_a = 255;
	m_e[7].m_texture = k_texBM;
	m_e[7].m_unk0x24 = 0.0f;
	m_e[7].m_unk0x28 = 1.0f;
	m_e[7].m_unk0x2c = 1.0f;
	m_e[7].m_unk0x30 = 0.0f;
	m_e[7].m_unk0x34 = 0;
	m_e[7].m_unk0x38 = 7;
	m_e[7].m_unk0x3c = 0;
	m_e[7].m_unk0x40 = 5;
	m_e[8].m_name = "TopDown8";
	m_e[8].m_unk0x14 = 0.0f;
	m_e[8].m_unk0x18 = 0.0f;
	m_e[8].m_r = 255;
	m_e[8].m_g = 255;
	m_e[8].m_b = 255;
	m_e[8].m_a = 255;
	m_e[8].m_texture = k_texBR;
	m_e[8].m_unk0x24 = 0.0f;
	m_e[8].m_unk0x28 = 1.0f;
	m_e[8].m_unk0x2c = 1.0f;
	m_e[8].m_unk0x30 = 0.0f;
	m_e[8].m_unk0x34 = 0;
	m_e[8].m_unk0x38 = 7;
	m_e[8].m_unk0x3c = 0;
	m_e[8].m_unk0x40 = 5;
	m_e[9].m_name = "ThreeD0";
	m_e[9].m_unk0x08 = k_unk0x532790;
	m_e[9].m_unk0x10 = k_unk0x532790 + k_unk0x532798 * k_unk0x53279c;
	m_e[10].m_unk0x08 = k_unk0x532790;
	m_e[11].m_unk0x08 = k_unk0x532790;
	m_e[9].m_unk0x14 = 0.0f;
	m_e[9].m_unk0x18 = 0.0f;
	m_e[9].m_r = 255;
	m_e[9].m_g = 255;
	m_e[9].m_b = 255;
	m_e[10].m_unk0x04 = m_e[9].m_unk0x0c;
	m_e[11].m_unk0x0c = k_unk0x532794 + k_unk0x53278c;
	m_e[9].m_a = 255;
	m_e[9].m_texture = k_texTL;
	m_e[9].m_unk0x24 = 0.0f;
	m_e[9].m_unk0x28 = 1.0f;
	m_e[9].m_unk0x2c = 1.0f;
	m_e[9].m_unk0x30 = 0.0f;
	m_e[10].m_unk0x0c = m_e[11].m_unk0x0c - k_unk0x532794 * k_unk0x53279c;
	m_e[9].m_unk0x34 = 0;
	m_e[9].m_unk0x38 = 7;
	m_e[9].m_unk0x3c = 0;
	m_e[9].m_unk0x40 = 5;
	m_e[10].m_name = "ThreeD1";
	m_e[10].m_unk0x14 = 0.0f;
	m_e[10].m_unk0x18 = 0.0f;
	m_e[10].m_r = 255;
	m_e[10].m_unk0x10 = m_e[9].m_unk0x10;
	m_e[10].m_g = 255;
	m_e[10].m_b = 255;
	m_e[11].m_unk0x04 = m_e[10].m_unk0x0c;
	m_e[10].m_a = 255;
	m_e[10].m_texture = k_texTM;
	m_e[10].m_unk0x24 = 0.0f;
	m_e[10].m_unk0x28 = 1.0f;
	m_e[11].m_unk0x10 = m_e[9].m_unk0x10;
	m_e[12].m_unk0x08 = m_e[9].m_unk0x10;
	m_e[10].m_unk0x2c = 1.0f;
	m_e[10].m_unk0x30 = 0.0f;
	m_e[12].m_unk0x0c = m_e[9].m_unk0x0c;
	m_e[15].m_unk0x10 = k_unk0x532798 + k_unk0x532790;
	m_e[10].m_unk0x34 = 0;
	m_e[10].m_unk0x38 = 7;
	m_e[10].m_unk0x3c = 0;
	m_e[10].m_unk0x40 = 5;
	m_e[11].m_name = "ThreeD2";
	m_e[11].m_unk0x14 = 0.0f;
	m_e[12].m_unk0x10 = m_e[15].m_unk0x10 - k_unk0x532798 * k_unk0x53279c;
	m_e[11].m_unk0x18 = 0.0f;
	m_e[11].m_r = 255;
	m_e[11].m_g = 255;
	m_e[11].m_b = 255;
	m_e[11].m_a = 255;
	m_e[11].m_texture = k_texTR;
	m_e[11].m_unk0x24 = 0.0f;
	m_e[11].m_unk0x28 = 1.0f;
	m_e[11].m_unk0x2c = 1.0f;
	m_e[11].m_unk0x30 = 0.0f;
	m_e[11].m_unk0x34 = 0;
	m_e[11].m_unk0x38 = 7;
	m_e[11].m_unk0x3c = 0;
	m_e[11].m_unk0x40 = 5;
	m_e[12].m_name = "ThreeD3";
	m_e[12].m_unk0x04 = k_unk0x53278c;
	m_e[12].m_unk0x14 = 0.0f;
	m_e[12].m_unk0x18 = 0.0f;
	m_e[12].m_r = 255;
	m_e[12].m_g = 255;
	m_e[12].m_b = 255;
	m_e[13].m_unk0x0c = m_e[10].m_unk0x0c;
	m_e[14].m_unk0x04 = m_e[10].m_unk0x0c;
	m_e[13].m_unk0x04 = m_e[9].m_unk0x0c;
	m_e[12].m_a = 255;
	m_e[14].m_unk0x0c = m_e[11].m_unk0x0c;
	m_e[13].m_unk0x08 = m_e[9].m_unk0x10;
	m_e[14].m_unk0x10 = m_e[12].m_unk0x10;
	m_e[13].m_unk0x10 = m_e[12].m_unk0x10;
	m_e[15].m_unk0x04 = k_unk0x53278c;
	m_e[14].m_unk0x08 = m_e[9].m_unk0x10;
	m_e[15].m_unk0x08 = m_e[12].m_unk0x10;
	m_e[15].m_unk0x0c = m_e[9].m_unk0x0c;
	m_e[16].m_unk0x04 = m_e[9].m_unk0x0c;
	m_e[12].m_texture = k_texL;
	m_e[12].m_unk0x24 = 0.0f;
	m_e[12].m_unk0x28 = 1.0f;
	m_e[12].m_unk0x2c = 1.0f;
	m_e[12].m_unk0x30 = 0.0f;
	m_e[12].m_unk0x34 = 0;
	m_e[12].m_unk0x38 = 7;
	m_e[12].m_unk0x3c = 0;
	m_e[12].m_unk0x40 = 5;
	m_e[13].m_name = "ThreeD4";
	m_e[13].m_unk0x14 = 0.0f;
	m_e[13].m_unk0x18 = 0.0f;
	m_e[13].m_r = 255;
	m_e[13].m_g = 255;
	m_e[13].m_b = 255;
	m_e[13].m_a = 255;
	m_e[13].m_texture = k_texM;
	m_e[13].m_unk0x24 = 0.0f;
	m_e[13].m_unk0x28 = 1.0f;
	m_e[13].m_unk0x2c = 1.0f;
	m_e[13].m_unk0x30 = 0.0f;
	m_e[13].m_unk0x34 = 0;
	m_e[13].m_unk0x38 = 7;
	m_e[13].m_unk0x3c = 0;
	m_e[13].m_unk0x40 = 5;
	m_e[14].m_name = "ThreeD5";
	m_e[14].m_unk0x14 = 0.0f;
	m_e[14].m_unk0x18 = 0.0f;
	m_e[14].m_r = 255;
	m_e[14].m_g = 255;
	m_e[14].m_b = 255;
	m_e[14].m_a = 255;
	m_e[14].m_texture = k_texR;
	m_e[14].m_unk0x24 = 0.0f;
	m_e[14].m_unk0x28 = 1.0f;
	m_e[14].m_unk0x2c = 1.0f;
	m_e[14].m_unk0x30 = 0.0f;
	m_e[14].m_unk0x34 = 0;
	m_e[14].m_unk0x38 = 7;
	m_e[14].m_unk0x3c = 0;
	m_e[14].m_unk0x40 = 5;
	m_e[15].m_name = "ThreeD6";
	m_e[15].m_unk0x14 = 0.0f;
	m_e[15].m_unk0x18 = 0.0f;
	m_e[15].m_r = 255;
	m_e[15].m_g = 255;
	m_e[15].m_b = 255;
	m_e[15].m_a = 255;
	m_e[15].m_texture = k_texBL;
	m_e[15].m_unk0x24 = 0.0f;
	m_e[15].m_unk0x28 = 1.0f;
	m_e[15].m_unk0x2c = 1.0f;
	m_e[15].m_unk0x30 = 0.0f;
	m_e[15].m_unk0x34 = 0;
	m_e[15].m_unk0x38 = 7;
	m_e[15].m_unk0x3c = 0;
	m_e[15].m_unk0x40 = 5;
	m_e[16].m_name = "ThreeD7";
	m_e[16].m_texture = k_texBM;
	m_e[16].m_unk0x08 = m_e[12].m_unk0x10;
	m_e[17].m_unk0x04 = m_e[10].m_unk0x0c;
	m_e[16].m_unk0x0c = m_e[10].m_unk0x0c;
	m_e[17].m_unk0x08 = m_e[12].m_unk0x10;
	m_e[17].m_texture = k_texBR;
	m_e[17].m_unk0x0c = m_e[11].m_unk0x0c;
	m_e[16].m_unk0x38 = 7;
	m_e[17].m_unk0x38 = 7;
	m_e[16].m_unk0x10 = m_e[15].m_unk0x10;
	m_e[17].m_unk0x10 = m_e[15].m_unk0x10;
	m_e[16].m_unk0x14 = 0.0f;
	m_e[16].m_unk0x18 = 0.0f;
	m_e[16].m_r = 255;
	m_e[16].m_g = 255;
	m_e[16].m_b = 255;
	m_e[16].m_a = 255;
	m_e[16].m_unk0x24 = 0.0f;
	m_e[16].m_unk0x28 = 1.0f;
	m_e[16].m_unk0x2c = 1.0f;
	m_e[16].m_unk0x30 = 0.0f;
	m_e[16].m_unk0x34 = 0;
	m_e[16].m_unk0x3c = 0;
	m_e[16].m_unk0x40 = 5;
	m_e[17].m_name = "ThreeD8";
	m_e[17].m_unk0x14 = 0.0f;
	m_e[17].m_unk0x18 = 0.0f;
	m_e[17].m_r = 255;
	m_e[17].m_g = 255;
	m_e[17].m_b = 255;
	m_e[17].m_a = 255;
	m_e[17].m_unk0x24 = 0.0f;
	m_e[17].m_unk0x28 = 1.0f;
	m_e[17].m_unk0x2c = 1.0f;
	m_e[17].m_unk0x30 = 0.0f;
	m_e[17].m_unk0x34 = 0;
	m_e[17].m_unk0x3c = 0;
	m_e[17].m_unk0x40 = 5;
}
