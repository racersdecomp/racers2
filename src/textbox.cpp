#include "textbox.h"
#include "controlconfig.h"
#include "gameview.h"
#include "aisupervisor.h"

inline sPlayerInfo* sGamePlayer::FUN_0044a520(int p_a)
{
	return (sPlayerInfo*) ((cAIObject*) this)->FUN_0044a520(p_a);
}
#include "random.h"
#include "specialglyphs.h"

#include <stdio.h>
#include <string.h>

// Static initialisers: 0x4377b0 / 0x4377c0 (2 pi, from maths.h), then the globals below in order
// (0x4377d0 - 0x437950, one jmp thunk and one initialiser each).

// GLOBAL: LEGORACERS2 0x56c2b8
sName24 g_unk0x56c2b8 = sName24("noname");

// GLOBAL: LEGORACERS2 0x541b18
const float g_unk0x541b18 = 0.5f;
// GLOBAL: LEGORACERS2 0x56c018
float g_unk0x56c018 = 1.0f / g_unk0x541b18;

// GLOBAL: LEGORACERS2 0x5309fc
const float g_unk0x5309fc = 0.25f;
// GLOBAL: LEGORACERS2 0x56c230
float g_unk0x56c230 = 1.0f / g_unk0x5309fc;

// Layout constants, screen fractions.
// GLOBAL: LEGORACERS2 0x56c028
sHudVec2 g_unk0x56c028(0.0225f, 0.0299f);  // frame piece size
// GLOBAL: LEGORACERS2 0x56c2d8
sHudVec2 g_unk0x56c2d8(0.1104f, 0.1224f);  // icon size
// GLOBAL: LEGORACERS2 0x56c020
sHudVec2 g_unk0x56c020(0.0146f, 0.0182f);  // icon offset
// GLOBAL: LEGORACERS2 0x56c2d0
sHudVec2 g_unk0x56c2d0(0.01f, 0.02f);      // text offset
// GLOBAL: LEGORACERS2 0x56bfd0
sHudVec2 g_unk0x56bfd0(0.0186f, 0.0221f);  // "more text" cursor size
// GLOBAL: LEGORACERS2 0x56bfc8
sHudVec2 g_unk0x56bfc8(0.0f, 0.01f);       // cursor offset

// GLOBAL: LEGORACERS2 0x530a00
const float g_unk0x530a00 = 0.0f;
// GLOBAL: LEGORACERS2 0x530a04
const float g_unk0x530a04 = 0.1f;
// GLOBAL: LEGORACERS2 0x530a08
const float g_unk0x530a08 = 0.6f;
// GLOBAL: LEGORACERS2 0x530a64
const float g_unk0x530a64 = 3.4028235e38f;

// GLOBAL: LEGORACERS2 0x56bfd8
wchar_t g_unk0x56bfd8[32];
// GLOBAL: LEGORACERS2 0x56c030
wchar_t g_unk0x56c030[0x100];
// GLOBAL: LEGORACERS2 0x56c234
wchar_t g_unk0x56c234[0x40];

// The three control codes that FUN_00438ac0 replaces (0x541b1c, strings at 0x541b28).
static const char* g_unk0x541b1c[3] = {"~~ACC", "~~BRK", "~~REV"};

// FUNCTION: LEGORACERS2 0x437970
cTextBox::cTextBox(sObjectDesc* p_desc)
	: cObject(9, p_desc, 0), m_active(0), m_speaker(-1), m_done(0), m_player(0), m_speed(1.0f), m_voice(0),
	  m_variant(-1), m_voiceTime(0), m_text(0)
{
	for (int k = 0; k < 4; k++) {
		m_lineTexts[k] = 0;
	}
	for (int i = 0; i < 11; i++) {
		m_sprites[i] = 0;
	}
}

// FUNCTION: LEGORACERS2 0x4379f0
int cTextBox::VTable0x50()
{
	return sizeof(*this);
}

// FUNCTION: LEGORACERS2 0x437a20
cTextBox::~cTextBox()
{
}

// SYNTHETIC: LEGORACERS2 0x437a00
// cTextBox::`scalar deleting destructor'

// FUNCTION: LEGORACERS2 0x437a30
void cTextBox::FUN_004a2f10()
{
	cObject::FUN_004a2f10();
	m_baseSpeed = g_unk0x530a04;
}

// FUNCTION: LEGORACERS2 0x437a50
void cTextBox::FUN_004a2fe0()
{
	cOverlayText** text = &m_lineTexts[3];
	int i = 4;
	do {
		if (*text != 0) {
			(*text)->FUN_004b3920();
			*text = 0;
		}
		text--;
		i--;
	} while (i != 0);

	if (m_text != 0) {
		m_text->FUN_004b3920();
		m_text = 0;
	}

	sOverlaySprite** sprite = &m_sprites[10];
	i = 11;
	do {
		if (*sprite != 0) {
			(*sprite)->FUN_004b2e00();
			*sprite = 0;
		}
		sprite--;
		i--;
	} while (i != 0);

	cObject::FUN_004a2fe0();
}

// FUNCTION: LEGORACERS2 0x437ac0
int cTextBox::VTable0x18(float p_dt)
{
	if (m_active == 0) {
		return 0;
	}

	FUN_00438cb0(p_dt);
	if (m_done != 0) {
		return 0;
	}

	m_timer = p_dt * m_speed + m_timer;
	if (m_timer >= g_unk0x530a08 && FUN_00438be0() != 0) {
		m_timer = 0;
		m_wait = 0;
	}

	if (m_curLine >= m_numLines && !(m_timer < m_wait)) {
		m_done = 1;
		m_baseSpeed = g_unk0x530a04;
		return 1;
	}

	if (!(m_timer < m_wait)) {
		int next = (m_last + 1) % m_maxLines;
		m_timer = m_timer - m_wait;
		sFont* font = *(sFont**) g_unk0x5544c4;
		float lineHeight = font->m_unk0x20 * font->m_unk0x18 + g_unk0x530a00;

		// Scroll the lines that are already shown.
		if (m_maxLines > 1) {
			int i = 1;
			int slot = next - 1;
			do {
				int line = m_curLine - i;
				if (line < 0) {
					break;
				}
				int index = slot;
				if (slot < 0) {
					index = slot + m_maxLines;
				}
				m_lineTexts[index]->FUN_004b3980(m_lines[line], 0, 0);
				i++;
				slot--;
			} while (i < m_maxLines);
		}

		if (m_curLine >= m_maxLines) {
			for (int i = 0; i < m_maxLines; i++) {
				if (i != next) {
					sHudVec2 delta(0.0f, -lineHeight);
					m_lineTexts[i]->FUN_004b3dc0((const sVec2*) &delta);
				}
			}
		}

		int shown = m_curLine;
		if (shown > m_maxLines - 1) {
			shown = m_maxLines - 1;
		}
		sHudVec2 pos((g_unk0x56c020.m_x + g_unk0x56c2d8.m_x) + m_x + g_unk0x56c2d0.m_x,
					 (g_unk0x56c2d0.m_y + m_y) + (float) (shown + 1) * lineHeight);
		m_lineTexts[next]->FUN_004b3d40((const sVec2*) &pos, -1);
		m_lineTexts[next]->FUN_004b3980(m_lines[m_curLine], 0, 0);
		int length = m_lineTexts[next]->FUN_004b3f10();
		m_wait = (float) length * m_baseSpeed;
		m_lineTexts[next]->FUN_004b3980(m_lines[m_curLine], 0x10, m_baseSpeed / m_speed);
		m_last = next;
		m_curLine++;
		if (m_curLine >= m_numLines) {
			m_sprites[10]->FUN_004b2e20(0);
		}
	}

	if (m_curLine < m_numLines) {
		int blink = (int) (m_timer * 100.0f);
		m_sprites[10]->FUN_004b2e20((blink & 0x7f) < 0x40);
	}
	return 1;
}

// sOverlaySpriteDesc as this function builds it (constructor body order clip, scalars, rect): the m_uv pair is
// left to the vector constructor iterator (0x401020 / 0x409190) because the nested inline share runs out there.
// SIZE 0x54
struct sTextBoxSpriteDesc {
	sTextBoxSpriteDesc() : m_color(0xffffffff), m_texture(0)
	{
		m_clip[0] = sVec2(0.0f, 0.0f);
		m_clip[1] = sVec2(1.0f, 1.0f);
		m_unk0x40 = 0;
		m_unk0x44 = 0;
		m_mode = 0;
		m_viewport = 0;
		m_layer = 0;
		m_rect[0] = m_rect[1] = sVec2(0.0f, 0.0f);
	}

	sVec2 m_rect[2];        // 0x00
	sVec2 m_clip[2];        // 0x10
	float m_tileW;          // 0x20
	float m_tileH;          // 0x24
	unsigned int m_color;   // 0x28
	int m_texture;          // 0x2c
	sVec2 m_uv[2];          // 0x30
	float m_unk0x40;        // 0x40
	int m_unk0x44;          // 0x44
	int m_mode;             // 0x48
	int m_viewport;         // 0x4c
	int m_layer;            // 0x50
};

// One sprite of the box. match-only: 0x437dc0 needs these inline call sites - the original leaves the sprite
// description's m_uv pair to the vector constructor iterator, i.e. its nested inline share is under 48 units, which
// takes 23 - 33 inline candidates after the description (I2); what the original's were is not known (an array
// class with an inline operator[] would give exactly the m_sprites[n] uses).
inline sOverlaySprite* FUN_inline_Sprite(sOverlaySprite** p_sprites, int p_index)
{
	return p_sprites[p_index];
}

// FUNCTION: LEGORACERS2 0x437dc0
void cTextBox::FUN_00437dc0(const wchar_t* p_text, const sVec2* p_pos, const sVec2* p_size, int p_speaker,
							int p_mode, int p_maxLines, int p_player)
{
	sVec2 size = *p_size;
	cTextBoxResources* res = (cTextBoxResources*) g_unk0x554488;

	m_speaker = p_speaker;
	m_active = 1;
	m_done = 0;
	m_mode = p_mode;
	m_player = p_player;
	m_timer = 0;
	m_wait = 0;
	*(sVec2*) &m_x = *p_pos;
	m_maxLines = p_maxLines;
	m_curLine = 0;
	m_last = -1;
	m_variant = -1;

	// The nine frame pieces, the icon and the cursor are sprites made from the templates.
	sTextBoxSpriteDesc desc;
	desc.m_rect[1] = *(const sVec2*) &g_unk0x56c028;
	desc.m_unk0x44 = 7;

	sOverlaySprite** sprite = &m_sprites[0];
	const sTextBoxSpriteTemplate* tpl = &res->m_templates[40];
	int i = 9;
	do {
		*(sTextBoxSpriteTemplate*) &desc.m_texture = *tpl;
		if (*sprite == 0) {
			*sprite = g_overlayManager.FUN_004b33b0((const sOverlaySpriteDesc*) &desc);
		}
		(*sprite)->FUN_004b3070(5);
		sprite++;
		tpl++;
		i--;
	} while (i != 0);

	if (m_sprites[9] == 0) {
		m_sprites[9] = g_overlayManager.FUN_004b33b0((const sOverlaySpriteDesc*) &desc);
	}
	FUN_inline_Sprite(m_sprites, 9)->FUN_004b3070(6);

	*(sTextBoxSpriteTemplate*) &desc.m_texture = res->m_templates[49];
	if (m_sprites[10] == 0) {
		m_sprites[10] = g_overlayManager.FUN_004b33b0((const sOverlaySpriteDesc*) &desc);
	}
	FUN_inline_Sprite(m_sprites, 10)->FUN_004b3070(6);

	// The texts: the speaker's name and four lines.
	sOverlayTextDesc textDesc;
	textDesc.m_font = *(sFont**) g_unk0x5544c4;
	textDesc.m_layer = 6;
	if (m_text == 0) {
		m_text = g_overlayManager.FUN_004b3470(&textDesc, -1);
	}
	cOverlayText** line = &m_lineTexts[0];
	int j = 4;
	do {
		if (*line == 0) {
			*line = g_overlayManager.FUN_004b3470(&textDesc, -1);
		}
		line++;
		j--;
	} while (j != 0);

	float height = (g_unk0x56bfd0.m_y + g_unk0x56bfc8.m_y) + FUN_004385c0(p_text, &size.m_x);
	if (height < (g_unk0x56c020.m_y + g_unk0x56c020.m_y) + g_unk0x56c2d8.m_y) {
		height = (g_unk0x56c020.m_y + g_unk0x56c020.m_y) + g_unk0x56c2d8.m_y;
	}
	if (size.m_y <= 0.0f) {
		size.m_y = height;
	}

	sVec2 textPos = *(const sVec2*) &m_x;
	textPos.m_x = ((g_unk0x56c2d8.m_x + g_unk0x56c020.m_x) + textPos.m_x) + g_unk0x56c2d0.m_x;
	textPos.m_y = textPos.m_y + g_unk0x56c2d0.m_y;

	if (p_speaker == 0x3d || p_speaker == 0x3e) {
		const char* name;
		if (p_speaker == 0x3d) {
			name = "~~1UP";
		} else {
			name = "~~2UP";
		}
		char buffer[8];
		strcpy(buffer, name);
		m_text->FUN_004b3b70(buffer, 0, 0);
	} else {
		m_text->FUN_004b3b10(g_textBoxSpeakers[p_speaker].m_textId, 0, 0);
	}
	m_text->FUN_004b3d40(&textPos, -1);
	m_text->FUN_004b3df0((unsigned int*) &g_unk0x561714);

	// The speaker's icon.
	int icon;
	if (p_speaker == 0x3d || p_speaker == 0x3e) {
		icon = ((cGmObj0x90*) res)->FUN_004359a0((int*) ((char*) g_unk0x53e3c0 + p_speaker * 0x344 - 0xc3c4));
	} else {
		icon = g_textBoxSpeakers[p_speaker].m_icon;
	}
	if (icon == -1) {
		FUN_inline_Sprite(m_sprites, 9)->FUN_004b2e20(0);
	} else {
		sVec2 iconSize = *(const sVec2*) &g_unk0x56c2d8;
		sVec2 iconPos = *p_pos;
		iconPos.m_x = iconPos.m_x + g_unk0x56c020.m_x;
		iconPos.m_y = iconPos.m_y + g_unk0x56c020.m_y;
		*(sTextBoxSpriteTemplate*) &m_sprites[9]->m_desc.m_texture =
			((cTextBoxResources*) g_unk0x554488)->m_templates[icon];
		FUN_inline_Sprite(m_sprites, 9)->FUN_004b2e40(&iconPos);
		FUN_inline_Sprite(m_sprites, 9)->FUN_004b2f30(&iconSize);
	}

	// The frame: corners 0 - 3, top 4, right 5, bottom 6, left 7, centre 8.
	sVec2 pos = *p_pos;
	FUN_inline_Sprite(m_sprites, 0)->FUN_004b2e40(&pos);
	pos.m_x = (size.m_x - g_unk0x56c028.m_x) + pos.m_x;
	FUN_inline_Sprite(m_sprites, 1)->FUN_004b2e40(&pos);
	pos.m_y = (size.m_y - g_unk0x56c028.m_y) + pos.m_y;
	FUN_inline_Sprite(m_sprites, 2)->FUN_004b2e40(&pos);
	pos.m_x = p_pos->m_x;
	FUN_inline_Sprite(m_sprites, 3)->FUN_004b2e40(&pos);

	sVec2 edge;
	edge.m_x = size.m_x - (g_unk0x56c028.m_x + g_unk0x56c028.m_x);
	edge.m_y = g_unk0x56c028.m_y;
	pos = *p_pos;
	pos.m_x = pos.m_x + g_unk0x56c028.m_x;
	FUN_inline_Sprite(m_sprites, 4)->FUN_004b2e40(&pos);
	FUN_inline_Sprite(m_sprites, 4)->FUN_004b2f30(&edge);
	pos.m_y = (size.m_y - g_unk0x56c028.m_y) + pos.m_y;
	FUN_inline_Sprite(m_sprites, 6)->FUN_004b2e40(&pos);
	FUN_inline_Sprite(m_sprites, 6)->FUN_004b2f30(&edge);

	edge.m_x = g_unk0x56c028.m_x;
	edge.m_y = size.m_y - (g_unk0x56c028.m_y + g_unk0x56c028.m_y);
	pos = *p_pos;
	pos.m_y = pos.m_y + g_unk0x56c028.m_y;
	FUN_inline_Sprite(m_sprites, 7)->FUN_004b2e40(&pos);
	FUN_inline_Sprite(m_sprites, 7)->FUN_004b2f30(&edge);
	pos.m_x = (size.m_x - g_unk0x56c028.m_x) + pos.m_x;
	FUN_inline_Sprite(m_sprites, 5)->FUN_004b2e40(&pos);
	FUN_inline_Sprite(m_sprites, 5)->FUN_004b2f30(&edge);

	pos = *p_pos;
	edge.m_x = size.m_x - (g_unk0x56c028.m_x + g_unk0x56c028.m_x);
	edge.m_y = size.m_y - (g_unk0x56c028.m_y + g_unk0x56c028.m_y);
	pos.m_x = pos.m_x + g_unk0x56c028.m_x;
	pos.m_y = pos.m_y + g_unk0x56c028.m_y;
	FUN_inline_Sprite(m_sprites, 8)->FUN_004b2e40(&pos);
	FUN_inline_Sprite(m_sprites, 8)->FUN_004b2f30(&edge);

	// The cursor in the lower right corner.
	sVec2 cursorPos = *p_pos;
	sVec2 cursorSize = *(const sVec2*) &g_unk0x56bfd0;
	cursorPos.m_x = ((size.m_x - g_unk0x56bfd0.m_x) * 0.5f + cursorPos.m_x) + g_unk0x56bfc8.m_x;
	cursorPos.m_y = ((size.m_y - g_unk0x56bfd0.m_y) - g_unk0x56bfc8.m_y) + cursorPos.m_y;
	FUN_inline_Sprite(m_sprites, 10)->FUN_004b2e40(&cursorPos);
	FUN_inline_Sprite(m_sprites, 10)->FUN_004b2f30(&cursorSize);

	FUN_00438c40();
}

// Hide the box: stop the voice and release the sprites and texts.
// FUNCTION: LEGORACERS2 0x438540
void cTextBox::FUN_00438540()
{
	m_active = 0;
	FUN_00438c90();

	int i;
	for (i = 3; i >= 0; i--) {
		if (m_lineTexts[i] != 0) {
			m_lineTexts[i]->FUN_004b3920();
			m_lineTexts[i] = 0;
		}
	}

	if (m_text != 0) {
		m_text->FUN_004b3920();
		m_text = 0;
	}

	for (i = 10; i >= 0; i--) {
		if (m_sprites[i] != 0) {
			m_sprites[i]->FUN_004b2e00();
			m_sprites[i] = 0;
		}
	}
}

// FUNCTION: LEGORACERS2 0x4385c0
float cTextBox::FUN_004385c0(const wchar_t* p_text, float* p_width)
{
	if (p_text == 0) {
		return 0.0f;
	}

	float maxWidth = ((*p_width - (g_unk0x56c2d0.m_x + g_unk0x56c2d0.m_x)) - g_unk0x56c020.m_x) - g_unk0x56c2d8.m_x;
	sFont* font = *(sFont**) g_unk0x5544c4;
	float lineHeight = font->m_unk0x20 * font->m_unk0x18 + g_unk0x530a00;
	float spaceWidth = font->m_unk0x28 * font->m_unk0x14;

	int consumed;
	int copied;
	FUN_00438940(p_text, g_unk0x56c030, 0x100, &consumed, &copied);

	int numWords = 0;
	m_numLines = 0;
	const wchar_t* next = p_text + consumed;
	wchar_t* line = m_lines[0];
	wchar_t* word = g_unk0x56bfd8;
	wchar_t* src = g_unk0x56c030;
	float lineWidth = 0;
	float wordWidth = 0;
	float charWidth = 0;
	wchar_t* saved = 0;
	int inMacro = 0;
	int newLine = 0;
	int finished = 0;

	for (;;) {
		if (src[0] == 'X' && src[1] == 'X' && src[2] == 'X' && !inMacro) {
			// "XXX": the player's name.
			saved = src + 3;
			inMacro = 1;
			src = g_unk0x53e3bc->m_controls.m_names[m_player].m_chars;
			goto check;
		}

		if (src[0] == '~' && !inMacro) {
			const wchar_t* text = 0;
			int length = FUN_00438ac0(src, &text);
			if (length != 0) {
				inMacro = 1;
				saved = src + length;
				src = (wchar_t*) text;
				goto check;
			}
		}

		if (src[0] == 0) {
			if (inMacro == 1) {
				inMacro = 0;
				src = saved;
				goto check;
			}
			finished = 1;
			newLine = 1;
		} else if (src[0] == '\\' && src[1] == 'n') {
			newLine = 1;
			src += 2;
		} else if (src[0] == 10) {
			src += 1;
		}

		if (src[0] == ' ' || newLine == 1) {
			// End of a word: append it to the current line.
			if (numWords > 0) {
				*line++ = ' ';
			}
			*word = 0;
			for (wchar_t* w = g_unk0x56bfd8; *w != 0; w++) {
				*line++ = *w;
			}
			lineWidth = lineWidth + spaceWidth;
			word = g_unk0x56bfd8;
			numWords++;
			wordWidth = 0;
		} else {
			if (src[0] == '_' || src[0] == 10) {
				src[0] = ' ';
			}
			int length = 1;
			if (font->FUN_004c3e30(src, &length, &charWidth)) {
				wordWidth = charWidth + wordWidth;
				lineWidth = charWidth + lineWidth;
				if (lineWidth > maxWidth && !(wordWidth > maxWidth)) {
					newLine = 1;
				}
			}
			int n = length;
			if (n > 0) {
				do {
					*word++ = *src++;
					n--;
				} while (n != 0);
			}
			src--;
		}

		if (newLine == 1) {
			if (m_numLines < 0x18) {
				*line = 0;
				m_numLines++;
				lineWidth = wordWidth;
				numWords = 0;
				line = m_lines[m_numLines];
				newLine = 0;
			} else {
				finished = 1;
			}
		}

		src++;
		if (src - g_unk0x56c030 < copied) {
			goto check;
		}
		if (finished) {
			goto done;
		}
		if (!inMacro) {
			FUN_00438940(next, g_unk0x56c030, 0x100, &consumed, &copied);
			src = g_unk0x56c030;
			next = next + consumed;
		}
		continue;

	check:
		if (finished) {
			goto done;
		}
	}

done:
	int count = m_numLines;
	if (count > m_maxLines) {
		count = m_maxLines;
	}
	return (float) (count + 1) * lineHeight + g_unk0x56c2d0.m_y;
}

// FUNCTION: LEGORACERS2 0x438940
void cTextBox::FUN_00438940(const wchar_t* p_text, wchar_t* p_out, int p_max, int* p_consumed, int* p_copied)
{
	int limit = p_max - (p_max >> 2);
	int hardLimit = limit + 0x10;
	if (!(hardLimit < p_max)) {
		hardLimit = p_max - 1;
	}

	const wchar_t* src = p_text;
	wchar_t* out = p_out;
	const wchar_t* saved = 0;
	wchar_t* expanded;
	int remaining = 0;
	int inside = 0;
	int full = 0;
	int length;
	*p_consumed = 0;
	*p_copied = 0;
	cUnk0x679b74* glyphs = g_unk0x679b74;

	for (;;) {
		if (inside) {
			goto inside;
		}
		if (*src == 0) {
			break;
		}
		goto check;

	inside:
		if (remaining > 0) {
			remaining--;
			if (remaining != 0) {
				goto copy;
			}
			inside = 0;
			goto check;
		}
		if (*src != 0) {
			goto copy;
		}
		src = saved;
		inside = 0;

	check:
		if (glyphs != 0) {
			if (glyphs->FUN_004c4f70(src, &length)) {
				remaining = length;
				inside = 1;
				if (!full) {
					*p_consumed += length;
				}
			} else {
				expanded = g_unk0x56c234;
				if (glyphs->FUN_004c5110(src, &length, &expanded)) {
					*expanded = 0;
					inside = 1;
					saved = src + length;
					src = g_unk0x56c234;
					if (!full) {
						*p_consumed += length;
					}
				}
			}
		}

	copy:
		*out++ = *src++;
		if (full) {
			if (inside) {
				goto inside;
			}
			if (out - p_out > hardLimit) {
				break;
			}
			continue;
		}
		if (!inside) {
			(*p_consumed)++;
		}
		(*p_copied)++;
		if (inside) {
			goto inside;
		}
		if (*p_copied > limit) {
			full = 1;
		}
	}

	*out = 0;
}

// FUNCTION: LEGORACERS2 0x438ac0
int cTextBox::FUN_00438ac0(const wchar_t* p_text, const wchar_t** p_out)
{
	int index = 0;
	const char** code = g_unk0x541b1c;
	do {
		const char* c = *code;
		int length = 0;
		const wchar_t* t = p_text;
		for (;;) {
			if (*c == 0) {
				*p_out = FUN_00415570((sCtlConfig*) ((char*) g_unk0x53e3bc + m_player * 0xac + 0xb4), index);
				return length;
			}
			length++;
			wchar_t w = *t++;
			if ((int) *c++ != (int) w) {
				break;
			}
		}
		code++;
		index++;
	} while (index < 3);
	return 0;
}

// FUNCTION: LEGORACERS2 0x438b50
void cTextBox::FUN_00438b50(float p_speed)
{
	m_speed = p_speed;
	if (m_voice != 0) {
		float pitch;
		if (p_speed == 0.0f) {
			pitch = 1.0f;
		} else {
			pitch = p_speed;
		}
		m_voice->VTable0x1c(pitch);
	}

	cOverlayText** text = &m_lineTexts[0];
	int i = 4;
	do {
		if (*text != 0) {
			float speed;
			if (p_speed == 0.0f) {
				speed = g_unk0x530a64;
			} else {
				speed = m_baseSpeed / p_speed;
			}
			(*text)->m_desc.m_speed = speed;
		}
		text++;
		i--;
	} while (i != 0);
}

// FUNCTION: LEGORACERS2 0x438be0
int cTextBox::FUN_00438be0()
{
	if (g_unk0x554450 != 0) {
		for (int i = 0; i < g_unk0x53e3c0->m_numPlayers; i++) {
			if (g_unk0x53e3c0->m_slots[i].m_unk0x0c == 1) {
				unsigned char* info = (unsigned char*) ((cAIObject*) g_unk0x53e3c0->m_players[i])->FUN_0044a520(0);
				if ((info[8] & 8) != 0) {
					return 1;
				}
			}
		}
	}
	return 0;
}

// FUNCTION: LEGORACERS2 0x438c40
void cTextBox::FUN_00438c40()
{
	FUN_00438c90();
	if (m_mode != 1 && m_speaker > -1 && g_textBoxSpeakers[m_speaker].m_voiceSet != -1) {
		m_voice = FUN_00438d60(m_speaker, &m_variant);
		m_voice->VTable0x1c(m_speed);
		m_voice->VTable0x34();
	}
}

// FUNCTION: LEGORACERS2 0x438c90
void cTextBox::FUN_00438c90()
{
	if (m_voice != 0) {
		m_voice->VTable0x38();
		m_voice = 0;
	}
	m_voiceTime = 0;
}

// FUNCTION: LEGORACERS2 0x438cb0
void cTextBox::FUN_00438cb0(float p_dt)
{
	if (m_mode == 1 || m_speaker < 0 || g_textBoxSpeakers[m_speaker].m_voiceSet == -1) {
		FUN_00438c90();
		return;
	}

	if (m_voice != 0) {
		m_voiceTime = p_dt + m_voiceTime;
		if (m_voiceTime < 0.05f) {
			return;
		}
		cSoundManager* sound = FUN_004af2f0(1);
		if (sound->VTable0x48(m_voice->VTable0x30()) != 0) {
			return;
		}
		FUN_00438c90();
	}

	if (m_done == 0) {
		m_voice = FUN_00438d60(m_speaker, &m_variant);
		m_voice->VTable0x1c(m_speed);
		m_voice->VTable0x34();
	}
}

// FUNCTION: LEGORACERS2 0x438d60
cSoundVoice* cTextBox::FUN_00438d60(int p_speaker, int* p_last)
{
	cSoundManager* sound = FUN_004af2f0(1);
	int set;
	if (m_mode == 2) {
		set = 5;
	} else if (p_speaker == 0x3d || p_speaker == 0x3e) {
		set = (*(int*) ((char*) g_unk0x53e3c0 + p_speaker * 0x344 - 0xc3b4) != 0) + 1;
	} else {
		set = g_textBoxSpeakers[p_speaker].m_voiceSet;
	}

	int count = g_textBoxVoices[set].m_count;
	if (*p_last >= 0) {
		count--;
	}

	cRandomInt* random = &FUN_004b99b0()->m_int1;
	random->m_seed = random->m_add + random->m_mul * random->m_seed;
	int pick = (int) ((random->m_seed >> 8) * count) >> 24;
	if (*p_last >= 0 && pick >= *p_last) {
		pick++;
	}
	*p_last = pick;

	sName24 name;
	sprintf((char*) &name, "%s%d", g_textBoxVoices[set].m_key, *p_last + 1);
	return sound->VTable0x44((cObject*) g_unk0x554490, &name);
}

// FUNCTION: LEGORACERS2 0x438e80
int cTextBoxManager::VTable0x50()
{
	return sizeof(*this);
}

// FUNCTION: LEGORACERS2 0x438eb0
cTextBoxManager::~cTextBoxManager()
{
}

// SYNTHETIC: LEGORACERS2 0x438e90
// cTextBoxManager::`scalar deleting destructor'

// FUNCTION: LEGORACERS2 0x438ec0
void cTextBoxManager::FUN_004a2f10()
{
	if (!(m_flags & 0x800000)) {
		sObjectDescHeader desc(2, sName24("NoName"), sName24(g_unk0x553888));
		{
			char buffer[0x30];
			sprintf(buffer, "Text Box %d", 0);
			desc.m_name = sName24(buffer);
		}
		m_boxes[0] = new cTextBox((sObjectDesc*) &desc);
		m_boxes[0]->FUN_004a2f10();
		unsigned int* boxFlags = &m_boxes[0]->m_flags;
		*boxFlags |= 0x400000;
	}
	cObject::FUN_004a2f10();
}

// FUNCTION: LEGORACERS2 0x438fa0
void cTextBoxManager::FUN_004a2fe0()
{
	cObject::FUN_004a2fe0();
	if (m_boxes[0] != 0) {
		m_boxes[0]->FUN_004a2fe0();
		delete m_boxes[0];
		m_boxes[0] = 0;
	}
}

// Show a text in the first free box; returns the box, or 0 when all are in use.
// FUNCTION: LEGORACERS2 0x438fd0
cTextBox* cTextBoxManager::FUN_00438fd0(const wchar_t* p_text, sVec2* p_a, sVec2* p_b, int p_id, int p_unk, int p_mode, int p_arg)
{
	for (int i = 0; i < 1; i++) {
		if (m_boxes[i]->m_active == 0) {
			m_boxes[i]->FUN_00437dc0(p_text, p_a, p_b, p_id, p_unk, p_mode, p_arg);
			return m_boxes[i];
		}
	}

	return 0;
}

// FUNCTION: LEGORACERS2 0x439030
void cTextBoxManager::FUN_00439030()
{
	if (m_boxes[0]->m_active != 0) {
		m_boxes[0]->FUN_00438540();
	}
}

// FUNCTION: LEGORACERS2 0x439040
void cTextBoxManager::FUN_00439040(float p_speed)
{
	m_boxes[0]->FUN_00438b50(p_speed);
}

// FUNCTION: LEGORACERS2 0x439050
void cTextBoxManager::FUN_00439050(float p_speed)
{
	m_boxes[0]->m_baseSpeed = p_speed;
}

// FUNCTION: LEGORACERS2 0x439060
float cTextBoxManager::FUN_00439060()
{
	return g_unk0x530a04;
}
