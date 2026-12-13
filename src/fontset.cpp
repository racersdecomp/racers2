#include "speedconv.h"
#include "fontset.h"

#include "maths.h"
#include "model.h"
#include "overlay.h"
#include "profile.h"

// 0x42ce40 (jmp thunk) / 0x42ce50: compiler-generated dynamic initialiser of this unit's copy of
// DOUBLE_PI (from maths.h). Not annotated.

// Description of one font: either loaded from a file with a character set (m_parent == -1) or
// derived from another font of the set.
struct sFontDef {
	char* m_file;       // 0x00
	int m_parent;       // 0x04
	int m_kind;         // 0x08 character set index
	int m_a;            // 0x0c
	int m_b;            // 0x10
	float m_unk0x14;    // 0x14
	float m_scale;      // 0x18
};

// GLOBAL: LEGORACERS2 0x53fa18
char* g_unk0x53fa18[2] = {
	"ABCDEFGHIJKLMNOPQRSTUVWXYZ1234567890!\"?,.+=()[]#*\\'`;-/:\xc0\xc1\xc2\xc4\xc5\xc6\xdf\xc7\xc8\xc9\xca\xcb\xcc\xcd\xce\xcf\xd1\xd2\xd3\xd4\xd6\xd8\x8c\xd9\xda\xdb\xdc\xa1\xbf\xba\xbd\xb4\xa8^<$&\xb2_@\xa7",
	"ABCDEFGHIJKLMNOPQRSTUVWXYZ1234567890!\"?,.+=()[]#*\\'`;-/:\xc0\xc1\xc2\xc4\xc5\xc6\xdf\xc7\xc8\xc9\xca\xcb\xcc\xcd\xce\xcf\xd1\xd2\xd3\xd4\xd6\xd8\x8c\xd9\xda\xdb\xdc\xa1\xbf\xba"
};

extern char g_unk0x553888[];

// GLOBAL: LEGORACERS2 0x53fa20
sFontDef g_unk0x53fa20[4] = {
	{ "game data\\fonts\\small_font.tga", -1, 0, 30, 1, 1.0f, 0.7f },
	{ "game data\\fonts\\normal_font.tga", -1, 1, 60, 1, 1.0f, 0.7f },
	{ g_unk0x553888, 0, -1, 30, 1, 1.0f, 1.0f },
	{ g_unk0x553888, 1, -1, 60, 1, -1.0f, 0.3f }
};

inline void FUN_inline_Range(int p_mode, int* p_first, int* p_last)
{
	switch (p_mode) {
	case 0:
		*p_first = 0;
		*p_last = 3;
		break;
	case 2:
		*p_first = 1;
		*p_last = 1;
		break;
	default:
		*p_first = 0;
		*p_last = 2;
		break;
	}
}

// FUNCTION: LEGORACERS2 0x42ce60
cLegoFontManager::cLegoFontManager()
{
	for (int i = 0; i < 4; i++) {
		m_pFonts[i] = 0;
	}
}

inline cFont::~cFont()
{
	for (int i = NumTextures - 1; i >= 0; i--) {
		gpRenderer->UnloadTexture(m_ids[i], 1);
	}
}

// FUNCTION: LEGORACERS2 0x42ce80
void cLegoFontManager::ShutDown()
{
	for (int i = 3; i >= 0; i--) {
		cUnk0x4c3540* font = m_pFonts[i];
		if (font != 0) {
			delete font;
			m_pFonts[i] = 0;
		}
	}
}

// The glyph size from a scale in 640 x 480 screen units.
static inline void FUN_inline_SetSize(cUnk0x4c3540* p_font, float p_x, float p_y)
{
	p_font->m_xScale = p_x * 0.0015625f;
	p_font->m_yScale = p_y * 0.0020833334f;
}

// FUNCTION: LEGORACERS2 0x42cef0
void cLegoFontManager::LoadFonts(eLegoFontMode FontMode)
{
	int FirstFont;
	int LastFont;
	FUN_inline_Range(FontMode, &FirstFont, &LastFont);
	for (int i = FirstFont; i <= LastFont; i++) {
		if (m_pFonts[i] == 0) {
			const sFontDef* def = &g_unk0x53fa20[i];
			if (def->m_parent == -1) {
				m_pFonts[i] = new cUnk0x4c3540(i, def->m_file, (unsigned char*) g_unk0x53fa18[def->m_kind], def->m_a, def->m_b);
				m_FontCharOrderIndex[i] = def->m_kind;
			}
			else {
				m_pFonts[i] = new cUnk0x4c3540(2, m_pFonts[def->m_parent]);
				m_FontCharOrderIndex[i] = g_unk0x53fa20[def->m_parent].m_kind;
			}
			cUnk0x4c3540* font = m_pFonts[i];
			FUN_inline_SetSize(font, def->m_scale, def->m_scale);
			float unk = def->m_unk0x14;
			m_pFonts[i]->m_pixelsBetweenCharacters = unk;
		}
	}
}

// FUNCTION: LEGORACERS2 0x42d020
void cLegoFontManager::DestroyFonts(eLegoFontMode FontMode)
{
	int FirstFont;
	int LastFont;
	FUN_inline_Range(FontMode, &FirstFont, &LastFont);
	for (int i = LastFont; i >= FirstFont; i--) {
		cUnk0x4c3540* font = m_pFonts[i];
		if (font != 0) {
			delete font;
			m_pFonts[i] = 0;
		}
	}
}

// Empty on PC (PS2 name; the Game Manager calls it, 0x407250 / 0x407f40); shared with the other empty functions.
// FUNCTION: LEGORACERS2 0x479030 FOLDED
void cLegoFontManager::Initialise()
{
}

// Empty on PC (PS2 name; the Game Manager calls it, 0x407250 / 0x407f40); shared with the other empty functions.
// FUNCTION: LEGORACERS2 0x479030 FOLDED
cLegoFontManager::~cLegoFontManager()
{
}
