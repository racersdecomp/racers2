#include "specialglyphs.h"
#include "gamemanager.h"

#include "localisation.h"
#include "maths.h"
#include "memmanager.h"
#include "model.h"

// Unit 0x4334a0 - 0x433790: the initialiser of the special glyph table (cUnk0x679b74, whose
// lookup code is in the unit at 0x4c4e90). 0x4334a0 / 0x4334b0 are the compiler-generated
// initialiser of this unit's copy of g_twoPi (from maths.h). Not annotated.

// A glyph to register: its text, the texture file and its sizes.
struct sGlyphDef {
	char m_name[16];
	const char* m_file;
	float m_aspect;
	float m_size;
};

// A text macro to register: its name and the localised string index that replaces it.
struct sStringDef {
	char m_name[16];
	int m_string;
};

// GLOBAL: LEGORACERS2 0x53fcf0
sGlyphDef g_unk0x53fcf0[10] = {
	{ "~~X", "Game Data\\Frontend\\Ch Builder Bits\\enter.tga", 1.0f, 1.4f },
	{ "~~T", "Game Data\\Frontend\\Ch Builder Bits\\escape.tga", 1.0f, 1.2f },
	{ "~~FRENCHT", "Game Data\\Frontend\\Ch Builder Bits\\echap.tga", 1.0f, 1.2f },
	{ "~~BACK", "Game Data\\Frontend\\Ch Builder Bits\\backspace.tga", 1.0f, 1.4f },
	{ "~~UPDOWN", "Game Data\\Frontend\\Ch Builder Bits\\up_down.tga", 1.0f, 1.4f },
	{ "~~LEFTRIGHT", "Game Data\\Frontend\\Ch Builder Bits\\left_right.tga", 1.0f, 1.4f },
	{ "~~UDLR", "Game Data\\Frontend\\Ch Builder Bits\\up_down_left_right.tga", 1.0f, 1.4f },
	{ "~~REG", "Game Data\\Frontend\\Frontend bits\\Misc\\registered.tga", 1.0f, 0.7f },
	{ "~~UPDIR", "Game Data\\Frontend\\Ch Builder Bits\\d pad up.tga", 1.0f, 1.0f },
	{ "~~DOWNDIR", "Game Data\\Frontend\\Ch Builder Bits\\d pad down.tga", 1.0f, 1.0f }
};

// GLOBAL: LEGORACERS2 0x53fe08
int g_unk0x53fe08 = 10;

// GLOBAL: LEGORACERS2 0x53fe10
sStringDef g_unk0x53fe10[10] = {
	{ "~~1UP", 0 },
	{ "~~2UP", 0 },
	{ "~~O", 0 },
	{ "~~SQ", 0 },
	{ "~~L1", 520 },
	{ "~~R1", 521 },
	{ "~~L2", 522 },
	{ "~~R2", 523 },
	{ "~~START", 0 },
	{ "~~SELECT", 0 }
};

// GLOBAL: LEGORACERS2 0x53fed8
int g_unk0x53fed8 = 10;

// FUNCTION: LEGORACERS2 0x4334c0
void cUnk0x679b74::FUN_004334c0()
{
	cMemManager* mm;
	int i;
	sSpecialGlyph* glyph;
	sSpecialString* str;
	const sGlyphDef* gdef;
	const sStringDef* sdef;
	const unsigned char* src;
	wchar_t* dst;
	wchar_t* t;
	wchar_t* text;
	unsigned char b;
	wchar_t c;

	mm = cMemManager::GetInstance();
	m_glyphStore = (sSpecialGlyph*) mm->Alloc(g_unk0x53fe08 * sizeof(sSpecialGlyph), "Special Char Icons");
	mm = cMemManager::GetInstance();
	m_stringStore = (sSpecialString*) mm->Alloc(g_unk0x53fed8 * sizeof(sSpecialString), "Special Char Strings");
	glyph = m_glyphStore;
	i = 0;
	if (0 < g_unk0x53fe08) {
		gdef = g_unk0x53fcf0;
		do {
			src = (const unsigned char*) gdef->m_name;
			dst = glyph->m_name;
			do {
				*dst = *src;
				b = *src;
				dst++;
				src++;
			} while (b != 0);
			glyph->m_texture.m_texture = -1;
			glyph->m_aspect = gdef->m_aspect * 0.75f;
			glyph->m_size = gdef->m_size;
			FUN_004c4eb0(glyph);
			i++;
			gdef++;
			glyph++;
		} while (i < g_unk0x53fe08);
	}
	str = m_stringStore;
	sdef = g_unk0x53fe10;
	i = 0;
	if (0 < g_unk0x53fed8) {
		do {
			src = (const unsigned char*) sdef->m_name;
			dst = str->m_name;
			do {
				*dst = *src;
				b = *src;
				dst++;
				src++;
			} while (b != 0);
			dst = str->m_text;
			if (g_unk0x55446c->FUN_004b78c0(sdef->m_string, &text)) {
				t = text;
				do {
					text = t + 1;
					*dst = *t;
					c = *t;
					dst++;
					t = text;
				} while (c != 0);
				FUN_004c4f00(str);
			}
			i++;
			sdef++;
			str++;
		} while (i < g_unk0x53fed8);
	}
	i = 0;
	do {
		FUN_00433750(g_unk0x53e3bc->m_controls.m_names[i].m_chars, i);
		i++;
	} while (i < 2);
	g_overlayManager.FUN_004b38b0((int) this);
}

// FUNCTION: LEGORACERS2 0x433640
void cUnk0x679b74::FUN_00433640()
{
	cMemManager* mm;

	m_numStrings = 0;
	m_numGlyphs = 0;
	mm = cMemManager::GetInstance();
	mm->Free(m_stringStore);
	mm = cMemManager::GetInstance();
	mm->Free(m_glyphStore);
}

// FUNCTION: LEGORACERS2 0x433680
void cUnk0x679b74::FUN_00433680()
{
	int i;
	sGlyphTexture tex;

	tex.m_texture = 0;
	tex.m_u0 = 0.0f;
	tex.m_v0 = 1.0f;
	tex.m_u1 = 1.0f;
	tex.m_v1 = 0.0f;
	for (i = 0; i < g_unk0x53fe08; i++) {
		tex.m_texture = g_renderer->FUN_004c0b70(g_unk0x53fcf0[i].m_file, 0, -1, 1, 1);
		FUN_004c4ed0(i, &tex);
	}
}

// FUNCTION: LEGORACERS2 0x433700
void cUnk0x679b74::FUN_00433700()
{
	int i;
	sGlyphTexture tex;

	tex.m_texture = -1;
	for (i = g_unk0x53fe08 - 1; i >= 0; i--) {
		g_renderer->FUN_004c0ee0(FUN_004c4ef0(i), 1);
		FUN_004c4ed0(i, &tex);
	}
}

// FUNCTION: LEGORACERS2 0x433750
void cUnk0x679b74::FUN_00433750(const wchar_t* p_text, int p_index)
{
	sSpecialString* str = m_stringStore + p_index;
	char* dst = (char*) str + 0x20;
	int delta = dst - (char*) p_text;
	wchar_t c;

	do {
		*(wchar_t*) ((char*) p_text + delta) = *p_text;
		c = *p_text;
		p_text++;
	} while (c != 0);
	FUN_004c4f20(p_index, str);
}
