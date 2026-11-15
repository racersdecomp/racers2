#include "engineconsts.h"
#include "maths.h"

// Unit 0x4658c0 - 0x4663c0: the table of nine-patch frame pieces of the character builder screen
// ("Game Data\\Frontend\\Ch Builder Bits\\ch *.tga", the "TopDown1-8" and "ThreeD0-8" pieces). The
// only code is the dynamic initialiser of the table: 0x4658d0 is the maths.h 2 pi initialiser,
// 0x4658f0 (2759 bytes, no caller: it is run by the C runtime) fills the table. It has no FUNCTION
// annotation; the constructor below reproduces its stores in the original order.

// SIZE 0x44
struct sChFramePiece {
	float m_x0;            // 0x00
	float m_y0;            // 0x04
	float m_x1;            // 0x08
	float m_y1;            // 0x0c
	float m_u;             // 0x10
	float m_v;             // 0x14
	unsigned char m_rgba[4]; // 0x18
	const char* m_tex;     // 0x1c
	int m_unk20;           // 0x20
	float m_sx;            // 0x24
	float m_sy;            // 0x28
	float m_unk2c;         // 0x2c
	float m_unk30;         // 0x30
	int m_seven;           // 0x34
	int m_unk38;           // 0x38
	int m_five;            // 0x3c
	const char* m_name;    // 0x40
};

// Eighteen pieces; the last one is only partly filled (no name).
struct sChFrameTable {
	sChFrameTable();
	sChFramePiece m_e[18];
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

// GLOBAL: LEGORACERS2 0x5463dc
sChFrameTable g_unk0x5463dc;

sChFrameTable::sChFrameTable()
{
	m_e[3].m_y1 = k_unk0x532784 * g_unk0x52fae0;
	m_e[0].m_x1 = m_e[3].m_y1 + k_unk0x53277c;
	m_e[0].m_x0 = k_unk0x53277c;
	m_e[0].m_y0 = k_unk0x532780;
	m_e[0].m_y1 = m_e[3].m_y1 + k_unk0x532780;
	m_e[0].m_u = 0.0f;
	m_e[0].m_v = 0.0f;
	m_e[0].m_rgba[0] = 255;
	m_e[0].m_rgba[1] = 255;
	m_e[0].m_rgba[2] = 255;
	m_e[0].m_rgba[3] = 255;
	m_e[0].m_tex = k_texTL;
	m_e[1].m_x0 = m_e[0].m_x1;
	m_e[2].m_x1 = k_unk0x532784 + k_unk0x53277c;
	m_e[0].m_unk20 = 0;
	m_e[0].m_sx = 1.0f;
	m_e[0].m_sy = 1.0f;
	m_e[0].m_unk2c = 0.0f;
	m_e[0].m_unk30 = 0.0f;
	m_e[0].m_seven = 7;
	m_e[1].m_x1 = m_e[2].m_x1 - m_e[3].m_y1;
	m_e[0].m_unk38 = 0;
	m_e[0].m_five = 5;
	m_e[0].m_name = "TopDown1";
	m_e[1].m_y0 = k_unk0x532780;
	m_e[1].m_u = 0.0f;
	m_e[1].m_v = 0.0f;
	m_e[1].m_rgba[0] = 255;
	m_e[1].m_rgba[1] = 255;
	m_e[1].m_y1 = m_e[0].m_y1;
	m_e[1].m_rgba[2] = 255;
	m_e[1].m_rgba[3] = 255;
	m_e[2].m_x0 = m_e[1].m_x1;
	m_e[1].m_tex = k_texTM;
	m_e[1].m_unk20 = 0;
	m_e[1].m_sx = 1.0f;
	m_e[1].m_sy = 1.0f;
	m_e[2].m_y1 = m_e[0].m_y1;
	m_e[1].m_unk2c = 0.0f;
	m_e[1].m_unk30 = 0.0f;
	m_e[1].m_seven = 7;
	m_e[1].m_unk38 = 0;
	m_e[1].m_five = 5;
	m_e[1].m_name = "TopDown2";
	m_e[2].m_y0 = k_unk0x532780;
	m_e[2].m_u = 0.0f;
	m_e[2].m_v = 0.0f;
	m_e[2].m_rgba[0] = 255;
	m_e[2].m_rgba[1] = 255;
	m_e[2].m_rgba[2] = 255;
	m_e[2].m_rgba[3] = 255;
	m_e[2].m_tex = k_texTR;
	m_e[2].m_unk20 = 0;
	m_e[2].m_sx = 1.0f;
	m_e[2].m_sy = 1.0f;
	m_e[2].m_unk2c = 0.0f;
	m_e[2].m_unk30 = 0.0f;
	m_e[3].m_y0 = m_e[0].m_y1;
	m_e[2].m_seven = 7;
	m_e[3].m_x1 = m_e[0].m_x1;
	m_e[6].m_y1 = k_unk0x532788 + k_unk0x532780;
	m_e[3].m_x0 = k_unk0x53277c;
	m_e[4].m_x1 = m_e[1].m_x1;
	m_e[5].m_x0 = m_e[1].m_x1;
	m_e[2].m_unk38 = 0;
	m_e[3].m_y1 = m_e[6].m_y1 - m_e[3].m_y1;
	m_e[5].m_x1 = m_e[2].m_x1;
	m_e[2].m_five = 5;
	m_e[2].m_name = "TopDown3";
	m_e[3].m_u = 0.0f;
	m_e[3].m_v = 0.0f;
	m_e[3].m_rgba[0] = 255;
	m_e[3].m_rgba[1] = 255;
	m_e[4].m_x0 = m_e[0].m_x1;
	m_e[5].m_y1 = m_e[3].m_y1;
	m_e[4].m_y0 = m_e[0].m_y1;
	m_e[6].m_x0 = k_unk0x53277c;
	m_e[4].m_y1 = m_e[3].m_y1;
	m_e[3].m_rgba[2] = 255;
	m_e[3].m_rgba[3] = 255;
	m_e[5].m_y0 = m_e[0].m_y1;
	m_e[3].m_tex = k_texL;
	m_e[3].m_unk20 = 0;
	m_e[6].m_x1 = m_e[0].m_x1;
	m_e[3].m_sx = 1.0f;
	m_e[3].m_sy = 1.0f;
	m_e[3].m_unk2c = 0.0f;
	m_e[3].m_unk30 = 0.0f;
	m_e[3].m_seven = 7;
	m_e[3].m_unk38 = 0;
	m_e[3].m_five = 5;
	m_e[3].m_name = "TopDown4";
	m_e[4].m_u = 0.0f;
	m_e[4].m_v = 0.0f;
	m_e[4].m_rgba[0] = 255;
	m_e[4].m_rgba[1] = 255;
	m_e[4].m_rgba[2] = 255;
	m_e[4].m_rgba[3] = 255;
	m_e[4].m_tex = k_texM;
	m_e[4].m_unk20 = 0;
	m_e[4].m_sx = 1.0f;
	m_e[4].m_sy = 1.0f;
	m_e[4].m_unk2c = 0.0f;
	m_e[4].m_unk30 = 0.0f;
	m_e[4].m_seven = 7;
	m_e[4].m_unk38 = 0;
	m_e[4].m_five = 5;
	m_e[4].m_name = "TopDown5";
	m_e[5].m_u = 0.0f;
	m_e[5].m_v = 0.0f;
	m_e[5].m_rgba[0] = 255;
	m_e[5].m_rgba[1] = 255;
	m_e[5].m_rgba[2] = 255;
	m_e[5].m_rgba[3] = 255;
	m_e[5].m_tex = k_texR;
	m_e[5].m_unk20 = 0;
	m_e[5].m_sx = 1.0f;
	m_e[5].m_sy = 1.0f;
	m_e[5].m_unk2c = 0.0f;
	m_e[5].m_unk30 = 0.0f;
	m_e[5].m_seven = 7;
	m_e[5].m_unk38 = 0;
	m_e[5].m_five = 5;
	m_e[5].m_name = "TopDown6";
	m_e[6].m_y0 = m_e[3].m_y1;
	m_e[7].m_x0 = m_e[0].m_x1;
	m_e[7].m_y0 = m_e[3].m_y1;
	m_e[7].m_x1 = m_e[1].m_x1;
	m_e[7].m_y1 = m_e[6].m_y1;
	m_e[8].m_x0 = m_e[1].m_x1;
	m_e[8].m_y0 = m_e[3].m_y1;
	m_e[9].m_x1 = k_unk0x53278c + k_unk0x532794 * k_unk0x53279c;
	m_e[8].m_x1 = m_e[2].m_x1;
	m_e[8].m_y1 = m_e[6].m_y1;
	m_e[9].m_x0 = k_unk0x53278c;
	m_e[6].m_u = 0.0f;
	m_e[6].m_v = 0.0f;
	m_e[6].m_rgba[0] = 255;
	m_e[6].m_rgba[1] = 255;
	m_e[6].m_rgba[2] = 255;
	m_e[6].m_rgba[3] = 255;
	m_e[6].m_tex = k_texBL;
	m_e[6].m_unk20 = 0;
	m_e[6].m_sx = 1.0f;
	m_e[6].m_sy = 1.0f;
	m_e[6].m_unk2c = 0.0f;
	m_e[6].m_unk30 = 0.0f;
	m_e[6].m_seven = 7;
	m_e[6].m_unk38 = 0;
	m_e[6].m_five = 5;
	m_e[6].m_name = "TopDown7";
	m_e[7].m_u = 0.0f;
	m_e[7].m_v = 0.0f;
	m_e[7].m_rgba[0] = 255;
	m_e[7].m_rgba[1] = 255;
	m_e[7].m_rgba[2] = 255;
	m_e[7].m_rgba[3] = 255;
	m_e[7].m_tex = k_texBM;
	m_e[7].m_unk20 = 0;
	m_e[7].m_sx = 1.0f;
	m_e[7].m_sy = 1.0f;
	m_e[7].m_unk2c = 0.0f;
	m_e[7].m_unk30 = 0.0f;
	m_e[7].m_seven = 7;
	m_e[7].m_unk38 = 0;
	m_e[7].m_five = 5;
	m_e[7].m_name = "TopDown8";
	m_e[8].m_u = 0.0f;
	m_e[8].m_v = 0.0f;
	m_e[8].m_rgba[0] = 255;
	m_e[8].m_rgba[1] = 255;
	m_e[8].m_rgba[2] = 255;
	m_e[8].m_rgba[3] = 255;
	m_e[8].m_tex = k_texBR;
	m_e[8].m_unk20 = 0;
	m_e[8].m_sx = 1.0f;
	m_e[8].m_sy = 1.0f;
	m_e[8].m_unk2c = 0.0f;
	m_e[8].m_unk30 = 0.0f;
	m_e[8].m_seven = 7;
	m_e[8].m_unk38 = 0;
	m_e[8].m_five = 5;
	m_e[8].m_name = "ThreeD0";
	m_e[9].m_y0 = k_unk0x532790;
	m_e[9].m_y1 = k_unk0x532790 + k_unk0x532798 * k_unk0x53279c;
	m_e[10].m_y0 = k_unk0x532790;
	m_e[11].m_y0 = k_unk0x532790;
	m_e[9].m_u = 0.0f;
	m_e[9].m_v = 0.0f;
	m_e[9].m_rgba[0] = 255;
	m_e[9].m_rgba[1] = 255;
	m_e[9].m_rgba[2] = 255;
	m_e[10].m_x0 = m_e[9].m_x1;
	m_e[11].m_x1 = k_unk0x532794 + k_unk0x53278c;
	m_e[9].m_rgba[3] = 255;
	m_e[9].m_tex = k_texTL;
	m_e[9].m_unk20 = 0;
	m_e[9].m_sx = 1.0f;
	m_e[9].m_sy = 1.0f;
	m_e[9].m_unk2c = 0.0f;
	m_e[10].m_x1 = m_e[11].m_x1 - k_unk0x532794 * k_unk0x53279c;
	m_e[9].m_unk30 = 0.0f;
	m_e[9].m_seven = 7;
	m_e[9].m_unk38 = 0;
	m_e[9].m_five = 5;
	m_e[9].m_name = "ThreeD1";
	m_e[10].m_u = 0.0f;
	m_e[10].m_v = 0.0f;
	m_e[10].m_rgba[0] = 255;
	m_e[10].m_y1 = m_e[9].m_y1;
	m_e[10].m_rgba[1] = 255;
	m_e[10].m_rgba[2] = 255;
	m_e[11].m_x0 = m_e[10].m_x1;
	m_e[10].m_rgba[3] = 255;
	m_e[10].m_tex = k_texTM;
	m_e[10].m_unk20 = 0;
	m_e[10].m_sx = 1.0f;
	m_e[11].m_y1 = m_e[9].m_y1;
	m_e[12].m_y0 = m_e[9].m_y1;
	m_e[10].m_sy = 1.0f;
	m_e[10].m_unk2c = 0.0f;
	m_e[12].m_x1 = m_e[9].m_x1;
	m_e[15].m_y1 = k_unk0x532798 + k_unk0x532790;
	m_e[10].m_unk30 = 0.0f;
	m_e[10].m_seven = 7;
	m_e[10].m_unk38 = 0;
	m_e[10].m_five = 5;
	m_e[10].m_name = "ThreeD2";
	m_e[11].m_u = 0.0f;
	m_e[12].m_y1 = m_e[15].m_y1 - k_unk0x532798 * k_unk0x53279c;
	m_e[11].m_v = 0.0f;
	m_e[11].m_rgba[0] = 255;
	m_e[11].m_rgba[1] = 255;
	m_e[11].m_rgba[2] = 255;
	m_e[11].m_rgba[3] = 255;
	m_e[11].m_tex = k_texTR;
	m_e[11].m_unk20 = 0;
	m_e[11].m_sx = 1.0f;
	m_e[11].m_sy = 1.0f;
	m_e[11].m_unk2c = 0.0f;
	m_e[11].m_unk30 = 0.0f;
	m_e[11].m_seven = 7;
	m_e[11].m_unk38 = 0;
	m_e[11].m_five = 5;
	m_e[11].m_name = "ThreeD3";
	m_e[12].m_x0 = k_unk0x53278c;
	m_e[12].m_u = 0.0f;
	m_e[12].m_v = 0.0f;
	m_e[12].m_rgba[0] = 255;
	m_e[12].m_rgba[1] = 255;
	m_e[12].m_rgba[2] = 255;
	m_e[13].m_x1 = m_e[10].m_x1;
	m_e[14].m_x0 = m_e[10].m_x1;
	m_e[13].m_x0 = m_e[9].m_x1;
	m_e[12].m_rgba[3] = 255;
	m_e[14].m_x1 = m_e[11].m_x1;
	m_e[13].m_y0 = m_e[9].m_y1;
	m_e[14].m_y1 = m_e[12].m_y1;
	m_e[13].m_y1 = m_e[12].m_y1;
	m_e[15].m_x0 = k_unk0x53278c;
	m_e[14].m_y0 = m_e[9].m_y1;
	m_e[15].m_y0 = m_e[12].m_y1;
	m_e[15].m_x1 = m_e[9].m_x1;
	m_e[16].m_x0 = m_e[9].m_x1;
	m_e[12].m_tex = k_texL;
	m_e[12].m_unk20 = 0;
	m_e[12].m_sx = 1.0f;
	m_e[12].m_sy = 1.0f;
	m_e[12].m_unk2c = 0.0f;
	m_e[12].m_unk30 = 0.0f;
	m_e[12].m_seven = 7;
	m_e[12].m_unk38 = 0;
	m_e[12].m_five = 5;
	m_e[12].m_name = "ThreeD4";
	m_e[13].m_u = 0.0f;
	m_e[13].m_v = 0.0f;
	m_e[13].m_rgba[0] = 255;
	m_e[13].m_rgba[1] = 255;
	m_e[13].m_rgba[2] = 255;
	m_e[13].m_rgba[3] = 255;
	m_e[13].m_tex = k_texM;
	m_e[13].m_unk20 = 0;
	m_e[13].m_sx = 1.0f;
	m_e[13].m_sy = 1.0f;
	m_e[13].m_unk2c = 0.0f;
	m_e[13].m_unk30 = 0.0f;
	m_e[13].m_seven = 7;
	m_e[13].m_unk38 = 0;
	m_e[13].m_five = 5;
	m_e[13].m_name = "ThreeD5";
	m_e[14].m_u = 0.0f;
	m_e[14].m_v = 0.0f;
	m_e[14].m_rgba[0] = 255;
	m_e[14].m_rgba[1] = 255;
	m_e[14].m_rgba[2] = 255;
	m_e[14].m_rgba[3] = 255;
	m_e[14].m_tex = k_texR;
	m_e[14].m_unk20 = 0;
	m_e[14].m_sx = 1.0f;
	m_e[14].m_sy = 1.0f;
	m_e[14].m_unk2c = 0.0f;
	m_e[14].m_unk30 = 0.0f;
	m_e[14].m_seven = 7;
	m_e[14].m_unk38 = 0;
	m_e[14].m_five = 5;
	m_e[14].m_name = "ThreeD6";
	m_e[15].m_u = 0.0f;
	m_e[15].m_v = 0.0f;
	m_e[15].m_rgba[0] = 255;
	m_e[15].m_rgba[1] = 255;
	m_e[15].m_rgba[2] = 255;
	m_e[15].m_rgba[3] = 255;
	m_e[15].m_tex = k_texBL;
	m_e[15].m_unk20 = 0;
	m_e[15].m_sx = 1.0f;
	m_e[15].m_sy = 1.0f;
	m_e[15].m_unk2c = 0.0f;
	m_e[15].m_unk30 = 0.0f;
	m_e[15].m_seven = 7;
	m_e[15].m_unk38 = 0;
	m_e[15].m_five = 5;
	m_e[15].m_name = "ThreeD7";
	m_e[16].m_tex = k_texBM;
	m_e[16].m_y0 = m_e[12].m_y1;
	m_e[17].m_x0 = m_e[10].m_x1;
	m_e[16].m_x1 = m_e[10].m_x1;
	m_e[17].m_y0 = m_e[12].m_y1;
	m_e[17].m_tex = k_texBR;
	m_e[17].m_x1 = m_e[11].m_x1;
	m_e[16].m_seven = 7;
	m_e[17].m_seven = 7;
	m_e[16].m_y1 = m_e[15].m_y1;
	m_e[17].m_y1 = m_e[15].m_y1;
	m_e[16].m_u = 0.0f;
	m_e[16].m_v = 0.0f;
	m_e[16].m_rgba[0] = 255;
	m_e[16].m_rgba[1] = 255;
	m_e[16].m_rgba[2] = 255;
	m_e[16].m_rgba[3] = 255;
	m_e[16].m_unk20 = 0;
	m_e[16].m_sx = 1.0f;
	m_e[16].m_sy = 1.0f;
	m_e[16].m_unk2c = 0.0f;
	m_e[16].m_unk30 = 0.0f;
	m_e[16].m_unk38 = 0;
	m_e[16].m_five = 5;
	m_e[16].m_name = "ThreeD8";
	m_e[17].m_u = 0.0f;
	m_e[17].m_v = 0.0f;
	m_e[17].m_rgba[0] = 255;
	m_e[17].m_rgba[1] = 255;
	m_e[17].m_rgba[2] = 255;
	m_e[17].m_rgba[3] = 255;
	m_e[17].m_unk20 = 0;
	m_e[17].m_sx = 1.0f;
	m_e[17].m_sy = 1.0f;
	m_e[17].m_unk2c = 0.0f;
	m_e[17].m_unk30 = 0.0f;
	m_e[17].m_unk38 = 0;
	m_e[17].m_five = 5;
}
