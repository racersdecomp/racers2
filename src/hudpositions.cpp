#include "file.h"
#include "hud.h"
#include "memmanager.h"

#include <stdio.h>
#include <string.h>

// Static initialisers: 0x42d940/0x42d950 (2 pi, from maths.h), 0x42d960/0x42d970 and
// 0x42d990/0x42d9a0 (the values below).

// GLOBAL: LEGORACERS2 0x530728
static const float g_unkMargin = 0.925f;
static float g_unkHalfMargin = (1.0f - g_unkMargin) * 0.5f;

struct sHudMargin {
	sHudMargin(float p_v) : m_x(p_v), m_y(p_v) {}

	float m_x;
	float m_y;
};

static sHudMargin g_unkMargins(g_unkHalfMargin);

// GLOBAL: LEGORACERS2 0x56bb58
char g_unk0x56bb58[16];
// GLOBAL: LEGORACERS2 0x56bb68
char g_unk0x56bb68[16];

// FUNCTION: LEGORACERS2 0x42d9c0
void cHudPositions::FUN_0042d9c0()
{
	sFileName name;
	FUN_0042da00(&name);
	FUN_0042db40(&name);
}

// FUNCTION: LEGORACERS2 0x42da00
void cHudPositions::FUN_0042da00(sFileName* p_name)
{
	g_unk0x56bb58[0] = 0;
	g_unk0x56bb68[0] = 0;

	switch (g_unk0x53e3c0->m_splitMode) {
	case 1:
		strcpy(g_unk0x56bb58, " SplitH");
		break;
	}

	switch (g_unk0x53e3bc->m_language) {
	case 0:
		strcpy(g_unk0x56bb68, " Danish");
		break;
	case 1:
		strcpy(g_unk0x56bb68, " Dutch");
		break;
	case 4:
		strcpy(g_unk0x56bb68, " French");
		break;
	case 5:
		strcpy(g_unk0x56bb68, " German");
		break;
	case 6:
		strcpy(g_unk0x56bb68, " Italian");
		break;
	case 7:
		strcpy(g_unk0x56bb68, " Spanish");
		break;
	case 8:
		strcpy(g_unk0x56bb68, " Swedish");
		break;
	}

	sprintf(p_name->m_name, "game data\\HUD\\Positions\\HUD Positions%s%s.txt", g_unk0x56bb58, g_unk0x56bb68);
}

// FUNCTION: LEGORACERS2 0x42db40
void cHudPositions::FUN_0042db40(sFileName* p_name)
{
	int index = 0;
	sHudPos* pos = m_pos;
	int* flag = m_flag;
	cFile file(p_name->m_name, 0, 0);
	int size = file.FUN_004a22c0();
	char* buf = (char*) cMemManager::GetInstance()->Alloc(size, "HUD positions read-in");
	file.FUN_004a2290(buf, size, 1);

	char* end = buf + size - 1;
	char* cursor = buf;

	while (cursor < end) {
		char* lineStart = cursor;

		if (FUN_0045dcb0(&cursor, end) == 0) {
			int count = 0;
			char token[0x100];

			while (1) {
				token[0] = 0;
				FUN_0045de20(&lineStart, end, token, 0, 1, 1);

				if (token[0] == 0) {
					break;
				}

				if (token[0] == '/') {
					if (token[1] != '/') {
						*flag = strncmp(token, "POS", 3) == 0;
					}

					break;
				}

				if (token[0] < '0' || token[0] > '9') {
					*flag = strncmp(token, "POS", 3) == 0;
					break;
				}

				float value = FUN_0042dcb0(token);

				if (count == 0) {
					count = 1;
					pos->m_x = value;
				}
				else if (count == 1) {
					count = 2;
					pos->m_y = value;
				}
				else {
					count++;
				}
			}

			if (count > 0) {
				index++;
				flag++;
				pos++;

				if (index >= 0x49) {
					break;
				}
			}
		}
	}

	cMemManager::GetInstance()->Free(buf);
}

// FUNCTION: LEGORACERS2 0x42dcb0
float cHudPositions::FUN_0042dcb0(const char* p_str)
{
	float whole = 0.0f;
	char c = *p_str;

	while (c != '.' && c != 0 && c >= '0' && c <= '9') {
		p_str++;
		whole = whole * 10.0f + (c - '0');
		c = *p_str;
	}

	float frac = 0.0f;
	float scale = 1.0f;

	if (*p_str == '.') {
		p_str++;

		while (*p_str != 0 && *p_str >= '0' && *p_str <= '9') {
			scale = scale * 0.1f;
			frac = (*p_str - '0') * scale + frac;
			p_str++;
		}
	}

	return frac + whole;
}

// FUNCTION: LEGORACERS2 0x42dd40
sVec2* cHudPositions::FUN_0042dd40(int p_index)
{
	return (sVec2*) (m_pos + p_index);
}
