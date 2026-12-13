#include "speedconv.h"
#include "file.h"
#include "hud.h"
#include "memmanager.h"
#include "gamemanager.h"
#include "terrain.h"
#include "textparse.h"

#include <stdio.h>
#include <string.h>

// Static initialisers: 0x42d940/0x42d950 (2 pi, from maths.h), 0x42d960/0x42d970 and
// 0x42d990/0x42d9a0 (the values below).

// GLOBAL: LEGORACERS2 0x530728
static const float g_unkMargin = 0.925f;
// GLOBAL: LEGORACERS2 0x56bb50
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
void cHUDPositions::InitialiseHUDPositions()
{
	sFileName name;
	GetHUDPosFileName(name);
	ReadHUDPositionsFromFile(name);
}

// FUNCTION: LEGORACERS2 0x42da00
void cHUDPositions::GetHUDPosFileName(sFileName& p_name)
{
	g_unk0x56bb58[0] = 0;
	g_unk0x56bb68[0] = 0;

	switch (gpRaceData->m_viewportSetup) {
	case tViewportHorizontal:
		strcpy(g_unk0x56bb58, " SplitH");
		break;
	}

	switch (gpGameData->m_language) {
	case tLanguageDanish:
		strcpy(g_unk0x56bb68, " Danish");
		break;
	case tLanguageDutch:
		strcpy(g_unk0x56bb68, " Dutch");
		break;
	case tLanguageFrench:
		strcpy(g_unk0x56bb68, " French");
		break;
	case tLanguageGerman:
		strcpy(g_unk0x56bb68, " German");
		break;
	case tLanguageItalian:
		strcpy(g_unk0x56bb68, " Italian");
		break;
	case tLanguageSpanish:
		strcpy(g_unk0x56bb68, " Spanish");
		break;
	case tLanguageSwedish:
		strcpy(g_unk0x56bb68, " Swedish");
		break;
	}

	sprintf(p_name.m_name, "game data\\HUD\\Positions\\HUD Positions%s%s.txt", g_unk0x56bb58, g_unk0x56bb68);
}

// FUNCTION: LEGORACERS2 0x42db40
void cHUDPositions::ReadHUDPositionsFromFile(const sFileName& p_name)
{
	cFile file(p_name.m_name, tFileRead, 0);
	int size = file.Size();
	char* buf = (char*) cMemorySystem::GetMemorySys()->GetMemory(size, "HUD positions read-in");
	file.Read(buf, size, 1);

	char* end = buf + size - 1;
	char* cursor = buf;
	int index = 0;

	while (cursor < end) {
		char* lineStart = cursor;

		if (cAsciiParser::LineChecker(cursor, end) == 0) {
			int count = 0;
			char token[0x100];

			while (1) {
				token[0] = 0;
				cAsciiParser::GetNextString(lineStart, end, token, 0, 1, 1);

				if (token[0] == 0) {
					break;
				}

				if (token[0] == '/') {
					if (token[1] == '/') {
						break;
					}
				}
				else if (token[0] >= '0' && token[0] <= '9') {
					float value = ConvertStringToFloat(token);

					if (count == 0) {
						m_pos[index].m_x = value;
					}
					else if (count == 1) {
						m_pos[index].m_y = value;
					}

					count++;
					continue;
				}

				m_flag[index] = strncmp(token, "POS", 3) == 0;
				break;
			}

			if (count > 0) {
				index++;

				if (index >= 0x49) {
					break;
				}
			}
		}
	}

	cMemorySystem::GetMemorySys()->FreeMemory(buf);
}

// FUNCTION: LEGORACERS2 0x42dcb0
float cHUDPositions::ConvertStringToFloat(const char* p_str)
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
sVec2* cHUDPositions::GetHUDPosition(int p_index)
{
	return (sVec2*) (m_pos + p_index);
}
