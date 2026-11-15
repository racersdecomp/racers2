#include "fontset.h"

#include "maths.h"
#include "model.h"

// 0x42ce40 (jmp thunk) / 0x42ce50: compiler-generated dynamic initialiser of this unit's copy of
// g_twoPi (from maths.h). Not annotated.

// Description of one font: either loaded from a file with a character set (m_parent == -1) or
// derived from another font of the set.
struct sFontDef {
	const char* m_file; // 0x00
	int m_parent;       // 0x04
	int m_kind;         // 0x08 character set index
	int m_a;            // 0x0c
	int m_b;            // 0x10
	float m_unk0x14;    // 0x14
	float m_scale;      // 0x18
};

// GLOBAL: LEGORACERS2 0x53fa18
const char* g_unk0x53fa18[2] = {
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
cFontSet::cFontSet()
{
}

// FUNCTION: LEGORACERS2 0x42ce80
void cFontSet::FUN_0042ce80()
{
	int i;
	int n;
	int last;
	int* id;
	cUnk0x4c3540* font;
	cUnk0x4c3540** slot = &m_fonts.m_p[3];

	i = 4;
	do {
		font = *slot;
		if (font != 0) {
			last = font->m_numIds - 1;
			if (last >= 0) {
				id = &font->m_ids[last];
				n = last + 1;
				do {
					g_renderer->FUN_004c0ee0(*id, 1);
					id--;
					n--;
				} while (n != 0);
			}
			delete font;
			*slot = 0;
		}
		slot--;
		i--;
	} while (i != 0);
}

// FUNCTION: LEGORACERS2 0x42cef0
void cFontSet::FUN_0042cef0(unsigned int p_mode)
{
	int first;
	cUnk0x4c3540* font;
	int* slot;
	int* e;
	float scale;
	float unk;

	FUN_inline_Range(p_mode, &first, (int*) &p_mode);
	if (first <= p_mode) {
		slot = (int*) &m_fonts.m_p[first];
		e = &g_unk0x53fa20[first].m_kind;
		do {
			if (*slot == 0) {
				if (e[-1] == -1) {
					font = new cUnk0x4c3540(first, (const char*) e[-2], g_unk0x53fa18[*e], e[1], e[2]);
					*slot = (int) font;
					slot[4] = *e;
				}
				else {
					font = new cUnk0x4c3540(2, m_fonts.m_p[e[-1]]);
					*slot = (int) font;
					slot[4] = (&g_unk0x53fa20[0].m_kind)[e[-1] * 7];
				}
				scale = ((float*) e)[4];
				font = (cUnk0x4c3540*) *slot;
				font->m_unk0x14 = scale * 0.0015625f;
				font->m_unk0x18 = scale * 0.0020833334f;
				unk = ((float*) e)[3];
				((cUnk0x4c3540*) *slot)->m_unk0x2c = unk;
			}
			first++;
			e += 7;
			slot++;
		} while ((int) first <= (int) p_mode);
	}
}

// FUNCTION: LEGORACERS2 0x42d020
void cFontSet::FUN_0042d020(int p_mode)
{
	int first;
	int last;
	int i;
	int n;
	int top;
	int* id;
	cUnk0x4c3540* font;
	cUnk0x4c3540** slot;

	FUN_inline_Range(p_mode, &first, &last);
	if (first <= last) {
		slot = &m_fonts.m_p[last];
		p_mode = (last - first) + 1;
		do {
			font = *slot;
			if (font != 0) {
				top = font->m_numIds - 1;
				if (top >= 0) {
					id = &font->m_ids[top];
					n = top + 1;
					do {
						g_renderer->FUN_004c0ee0(*id, 1);
						id--;
						n--;
					} while (n != 0);
				}
				delete font;
				*slot = 0;
			}
			slot--;
			p_mode--;
		} while (p_mode != 0);
	}
}
