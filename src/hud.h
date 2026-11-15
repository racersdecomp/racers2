#ifndef HUD_H
#define HUD_H

#include "posobject.h"
#include "bonuspickup.h"
#include "terrain.h"

// cUnk0x4c4140 (the terrain bounds object, typedef of sUnk0x4faef0Owner): bonuspickup.h.

class cHud;

// The global game state at 0x53e3c0 (sGameState): terrain.h.

// Pointed to by the variable at 0x53e3bc; +0xb0 is the language index.
struct sGameSettings {
	char m_unk0x00[0xb0];
	int m_language; // 0xb0
};

extern sGameSettings* g_unk0x53e3bc;

extern int g_unk0x554450;

// Text scanning helpers (unit 0x45dc90).
unsigned int FUN_0045dcb0(char** p_cursor, char* p_end);
void FUN_0045de20(char** p_cursor, char* p_end, char* p_out, int p_a, int p_b, int p_c);

struct sHudPos {
	float m_x; // 0x00
	float m_y; // 0x04
};

// HUD element layout read from "HUD Positions<split><language>.txt". Embedded in cHud at 0x64.
// The name is a guess.
// SIZE 0x36c
class cHudPositions {
public:
	void FUN_0042d9c0();
	void FUN_0042da00(sFileName* p_name);
	void FUN_0042db40(sFileName* p_name);
	float FUN_0042dcb0(const char* p_str); // parse a decimal number (does not use this)
	sHudPos* FUN_0042dd40(int p_index);

	sHudPos m_pos[0x49]; // 0x000
	int m_flag[0x49];    // 0x248 set when the line has a "POS" token
};

// The HUD of one viewport. Provisional declaration (its constructor is around 0x42ce40-0x432ec0).
class cHud {
public:
	void FUN_0042d270();
	void FUN_0042d5f0(const sVec3* p_pos, float* p_out);

	void FUN_inline_Rotate(float p_x, float p_y, float p_z, float* p_out)
	{
		p_x -= m_originX;
		p_z -= m_originY;
		p_out[0] = p_x * m_unk0x3d4 + p_z * m_unk0x3d8;
		p_out[1] = p_x * m_unk0x3d8 - p_z * m_unk0x3d4;
	}

	char m_unk0x00[0x64];       // 0x00
	cHudPositions m_positions;  // 0x64
	int m_unk0x3d0;             // 0x3d0
	float m_unk0x3d4;          // 0x3d4
	float m_unk0x3d8;          // 0x3d8
	float m_originX;            // 0x3dc
	float m_originY;            // 0x3e0
	float m_width;              // 0x3e4
	float m_height;             // 0x3e8
	float m_scaleX;             // 0x3ec
	float m_scaleY;             // 0x3f0
};

#endif // HUD_H
