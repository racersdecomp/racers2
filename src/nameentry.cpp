#include "nameentry.h"

#include "controlconfig.h"
#include "frontend.h"
#include "gameview.h"
#include "localisation.h"
#include "maths.h"
#include "mousecursor.h"

// Compilation unit 0x4242b0 - 0x425820. It starts with the maths.h 2 pi initialiser (0x4242a0 /
// 0x4242b0); the dynamic initialisers behind the thunks 0x4242c0 - 0x424380 set the globals below
// in this order. Not annotated.

static inline float AbsF(float p_x)
{
	*(unsigned int*) &p_x &= 0x7fffffff;
	return p_x;
}

// GLOBAL: LEGORACERS2 0x5619e8
sVec2 g_unk0x5619e8(0.06f, 0.06f); // key spacing

// GLOBAL: LEGORACERS2 0x5303e0
static const float k_unk0x5303e0 = 0.08f;
// GLOBAL: LEGORACERS2 0x5303e4
static const float k_unk0x5303e4 = 0.1f;
// GLOBAL: LEGORACERS2 0x5303e8
static const float k_unk0x5303e8 = 0.07f;
// GLOBAL: LEGORACERS2 0x5303ec
static const float k_unk0x5303ec = 0.04f;
// GLOBAL: LEGORACERS2 0x5303f0
static const float k_unk0x5303f0 = 1.6f;
// GLOBAL: LEGORACERS2 0x5303f4
static const float k_unk0x5303f4 = 0.04f;
// GLOBAL: LEGORACERS2 0x5303f8
static const float k_unk0x5303f8 = 1.8f;
// GLOBAL: LEGORACERS2 0x5303fc
static const float k_unk0x5303fc = 1.25f;
// GLOBAL: LEGORACERS2 0x530418
static const float k_unk0x530418 = 3.5f;
// GLOBAL: LEGORACERS2 0x53041c
static const float k_unk0x53041c = 4.5f;

// GLOBAL: LEGORACERS2 0x5619f0
float g_unk0x5619f0 = g_unk0x5619e8.m_x * 3.0f; // offsets of the second and third button
// GLOBAL: LEGORACERS2 0x5619f4
float g_unk0x5619f4 = g_unk0x5619e8.m_x * k_unk0x5303fc;

// GLOBAL: LEGORACERS2 0x5619e0
sVec2 g_unk0x5619e0(0.25f, 1.0f / 24.0f); // size of the first button
// GLOBAL: LEGORACERS2 0x5619f8
sVec2 g_unk0x5619f8(1.0f / 16.0f, 1.0f / 12.0f); // size of the other two

// Sprite description without constructors (layout of sOverlaySpriteDesc): the original builds it
// field by field.
struct sKeySpriteDesc {
	sPoint2 m_rect[2];     // 0x00
	sPoint2 m_clip[2];     // 0x10
	float m_tileW;         // 0x20
	float m_tileH;         // 0x24
	unsigned int m_color;  // 0x28
	int m_texture;         // 0x2c
	sPoint2 m_uv[2];       // 0x30
	int m_unk0x40;         // 0x40
	int m_unk0x44;         // 0x44
	int m_mode;            // 0x48
	int m_viewport;        // 0x4c
	int m_layer;           // 0x50
};

// FUNCTION: LEGORACERS2 0x4243b0
cNameEntry::cNameEntry()
    : cMenuItem(-1), m_mouseX(-1.0f), m_mouseY(-1.0f), m_hoverRow(-1), m_hoverCol(-1), m_lastKey(-1)
{
	int i;
	for (i = 0; i < 5; i++) {
		for (int j = 0; j < 10; j++) {
			m_keys[i][j] = 0;
		}
	}
	m_sprites[0] = 0;
	m_sprites[1] = 0;
	m_sprites[2] = 0;
	for (i = 0; i < 8; i++) {
		m_nameText[i] = 0;
		m_cursorText[i] = 0;
	}
}

// FUNCTION: LEGORACERS2 0x424430
void cNameEntry::FUN_00424430(int p_id, const sVec2* p_pos, const wchar_t* p_name, int p_wrap)
{
	FUN_00419740();
	m_id = p_id;
	m_wrap = p_wrap;

	sMenuTextDesc desc;
	desc.m_clip[0].m_x = 0.0f;
	desc.m_clip[0].m_y = 0.0f;
	desc.m_clip[1].m_x = 1.0f;
	desc.m_clip[1].m_y = 1.0f;
	desc.m_font = m_font;
	desc.m_color = 0xffffffff;
	desc.m_flags = 0;
	desc.m_layer = 9;
	desc.m_scale = 1.0f;
	desc.m_speed = 0;
	desc.m_viewport = 0;

	int i;
	for (i = 0; i < 8; i++) {
		m_nameText[i] = g_overlayManager.FUN_004b3470((sOverlayTextDesc*) &desc, -1);
		m_cursorText[i] = g_overlayManager.FUN_004b3470((sOverlayTextDesc*) &desc, -1);
	}
	for (i = 0; i < 5; i++) {
		for (int j = 0; j < 10; j++) {
			m_keys[i][j] = g_overlayManager.FUN_004b3470((sOverlayTextDesc*) &desc, -1);
		}
	}

	wchar_t* letters;
	if (g_unk0x679b70->FUN_004b78c0(0xb5, &letters) != 0) {
		const wchar_t* end = letters;
		while (*end != 0) {
			end++;
		}
		int length = end - letters;
		int row = 0;
		int acc = 0;
		int rows = (length + 9) / 10;
		int perRow = length / rows;
		m_rows = rows;
		int remainder = length - rows * perRow;
		int odd = perRow & 1;
		float startX = p_pos->m_x - g_unk0x5619e8.m_x * k_unk0x53041c;
		float y = k_unk0x5303e0 + p_pos->m_y;
		int skip = (10 - perRow) >> 1;
		const wchar_t* letter = letters;
		int index = 0;

		do {
			float x = startX;
			if (odd != 0) {
				x = g_unk0x5619e8.m_x * 0.5f + startX;
			}
			int count = 0;
			if (row < m_rows) {
				acc += remainder;
				count = perRow;
				if (acc >= m_rows) {
					count = perRow + 1;
					acc -= m_rows;
					x = x - g_unk0x5619e8.m_x * 0.5f;
				}
			}
			for (int col = 0; col < 10; col++) {
				if (col < skip || col >= skip + count) {
					m_grid[row][col] = 0;
					m_keys[row][col]->FUN_004b3b10(-1, 0, 0);
				}
				else {
					wchar_t text[2];
					text[0] = *letter;
					letter++;
					m_grid[row][col] = text[0];
					text[1] = 0;
					sVec2 at(x, y);
					m_keys[row][col]->FUN_004b3d40(&at, -1);
					m_keys[row][col]->FUN_004b3980(text, 1, 0);
				}
				x = g_unk0x5619e8.m_x + x;
			}
			if (row < m_rows - 1) {
				y = g_unk0x5619e8.m_y + y;
			}
			index += 10;
			row++;
		} while (index < 40);

		y = g_unk0x5619e8.m_y + y;
		float x = startX;
		for (int digit = 0; digit < 10; digit++) {
			m_grid[m_rows][digit] = digit + 0x30;
			wchar_t text[2];
			text[0] = m_grid[m_rows][digit];
			text[1] = 0;
			sVec2 at(x, y);
			m_keys[m_rows][digit]->FUN_004b3d40(&at, -1);
			m_keys[m_rows][digit]->FUN_004b3980(text, 1, 0);
			x = g_unk0x5619e8.m_x + x;
		}

		sUnk0x554488* table = g_unk0x554488;
		for (i = 0; i < 3; i++) {
			sKeySpriteDesc spriteDesc;
			spriteDesc.m_rect[0].m_x = 0.0f;
			spriteDesc.m_rect[0].m_y = 0.0f;
			spriteDesc.m_rect[1].m_x = 0.0f;
			spriteDesc.m_rect[1].m_y = 0.0f;
			spriteDesc.m_clip[0].m_x = 0.0f;
			spriteDesc.m_clip[0].m_y = 0.0f;
			spriteDesc.m_clip[1].m_x = 1.0f;
			spriteDesc.m_clip[1].m_y = 1.0f;
			spriteDesc.m_color = 0xffffffff;
			spriteDesc.m_texture = 0;
			spriteDesc.m_unk0x40 = 0;
			spriteDesc.m_unk0x44 = 7;
			spriteDesc.m_mode = 1;
			spriteDesc.m_viewport = 0;
			spriteDesc.m_layer = 0;
			sOverlaySprite* sprite = g_overlayManager.FUN_004b33b0((sOverlaySpriteDesc*) &spriteDesc);
			m_sprites[i] = sprite;
			*(sSpriteTexEntry*) &sprite->m_desc.m_texture = table->m_entries[0xaf + i];
			m_sprites[i]->FUN_004b3070(9);
			m_sprites[i]->FUN_004b2e20(1);
			if (i == 2) {
				m_sprites[2]->FUN_004b3050(0x7f);
			}
		}

		y = k_unk0x5303e4 + y;
		sVec2 at(p_pos->m_x, y);
		m_sprites[0]->FUN_004b2e40(&at);
		m_sprites[0]->FUN_004b2f30(&g_unk0x5619e0);
		at.m_x = g_unk0x5619f0 + at.m_x;
		m_sprites[1]->FUN_004b2e40(&at);
		m_sprites[1]->FUN_004b2f30(&g_unk0x5619f8);
		at.m_x = g_unk0x5619f4 + at.m_x;
		m_sprites[2]->FUN_004b2e40(&at);
		m_sprites[2]->FUN_004b2f30(&g_unk0x5619f8);

		m_len = 0;
		wchar_t* dest = m_name;
		const wchar_t* src = p_name;
		wchar_t c;
		do {
			c = *src;
			*dest = c;
			m_len++;
			src++;
			dest++;
		} while (c != 0);
		m_len--;

		float nameX = p_pos->m_x - k_unk0x5303e8 * k_unk0x530418;
		float nameY = k_unk0x5303ec + y;
		float rowX = nameX;
		wchar_t* nameChar = m_name;
		sVec2 namePos(nameX, nameY);
		for (i = 0; i < 8; i++) {
			wchar_t text[2];
			text[1] = 0;
			if (i < m_len) {
				text[0] = *nameChar;
			}
			else {
				text[0] = 0;
			}
			m_nameText[i]->FUN_004b3980(text, 1, 0);
			m_nameText[i]->FUN_004b3e50(k_unk0x5303f0);
			m_nameText[i]->FUN_004b3d40(&namePos, -1);
			namePos.m_x = k_unk0x5303e8 + namePos.m_x;
			nameChar++;
		}

		namePos.m_y = k_unk0x5303f4 + namePos.m_y;
		namePos.m_x = rowX;
		for (i = 0; i < 8; i++) {
			m_cursorText[i]->FUN_004b3b70("-", 1, 0);
			m_cursorText[i]->FUN_004b3e50(k_unk0x5303f8);
			m_cursorText[i]->FUN_004b3d40(&namePos, -1);
			namePos.m_x = k_unk0x5303e8 + namePos.m_x;
		}

		m_row = 5;
		m_col = 2;
		m_done = 0;
		FUN_00424c80(1);
		FUN_00424d10(1);
		cMouseCursor* cursor = g_unk0x554470->m_cursor;
		if (cursor != 0 && cursor->m_enabled != 0) {
			cursor->FUN_00424130((sVec2*) &m_mouseX);
			FUN_00425480(&m_hoverRow, &m_hoverCol, cursor);
		}
		VTable0x00();
	}
}

// FUNCTION: LEGORACERS2 0x424b10
void cNameEntry::VTable0x0c()
{
	sOverlaySprite** sprite = &m_sprites[2];
	int i;
	for (i = 0; i < 3; i++, sprite--) {
		if (*sprite != 0) {
			(*sprite)->FUN_004b2e00();
			*sprite = 0;
		}
	}

	cOverlayText** key = &m_keys[4][9];
	for (i = 0; i < 5; i++) {
		for (int j = 0; j < 10; j++, key--) {
			if (*key != 0) {
				(*key)->FUN_004b3920();
				*key = 0;
			}
		}
	}

	for (i = 7; i >= 0; i--) {
		if (m_cursorText[i] != 0) {
			m_cursorText[i]->FUN_004b3920();
			m_cursorText[i] = 0;
		}
		if (m_nameText[i] != 0) {
			m_nameText[i]->FUN_004b3920();
			m_nameText[i] = 0;
		}
	}

	cMenuItem::VTable0x0c();
}

// FUNCTION: LEGORACERS2 0x424bb0
void cNameEntry::FUN_00424bb0(int p_row, int p_col)
{
	FUN_00424d10(0);
	wchar_t ch;
	if (p_row == 5) {
		ch = 0x20;
	}
	else {
		ch = m_grid[p_row][p_col];
	}
	m_name[m_len] = ch;
	m_name[m_len + 1] = 0;
	wchar_t text[2];
	text[0] = ch;
	text[1] = 0;
	m_nameText[m_len]->FUN_004b3980(text, 9, 0);
	m_len++;
	FUN_00424d10(1);
}

// FUNCTION: LEGORACERS2 0x424c40
void cNameEntry::FUN_00424c40()
{
	FUN_00424d10(0);
	m_len--;
	m_name[m_len] = 0;
	m_nameText[m_len]->FUN_004b3b10(-1, 0, 0);
	FUN_00424d10(1);
}

// FUNCTION: LEGORACERS2 0x424c80
void cNameEntry::FUN_00424c80(int p_on)
{
	unsigned int colour = 0xffffffff;
	if (p_on != 0) {
		colour = *(unsigned int*) &g_unk0x561714;
		if ((~g_unk0x5544a8->m_unk0x218 & 1) != 0) {
			colour = *(unsigned int*) &g_unk0x561238;
		}
	}

	if (m_row != 5) {
		m_keys[m_row][m_col]->FUN_004b3df0(&colour);
		return;
	}

	if (m_col == 2) {
		m_sprites[m_col]->FUN_004b3050((p_on != 0) ? 0xff : 0x7f);
		return;
	}
	m_sprites[m_col]->FUN_004b3040(&colour);
}

// FUNCTION: LEGORACERS2 0x424d10
void cNameEntry::FUN_00424d10(int p_on)
{
	unsigned int colour = 0xffffffff;
	if (p_on != 0) {
		if ((~g_unk0x5544a8->m_unk0x218 & 1) == 0) {
			colour = *(unsigned int*) &g_unk0x561714;
		}
		else {
			colour = *(unsigned int*) &g_unk0x561238;
		}
	}

	if (m_len < 8) {
		m_cursorText[m_len]->FUN_004b3df0(&colour);
	}
}

// FUNCTION: LEGORACERS2 0x424d70
int cNameEntry::VTable0x10(int* p_out, sInputDeviceRecord* p_input)
{
	*p_out = -1;
	int row = m_row;
	int col = m_col;
	cMouseCursor* cursor = g_unk0x554470->m_cursor;
	int click = 0;
	int rightClick = 0;
	if (cursor != 0 && cursor->m_enabled != 0) {
		if (cursor->m_pressed & 1) {
			click = 1;
		}
		if (cursor->m_pressed & 2) {
			rightClick = 1;
		}
		FUN_00425480(&m_hoverRow, &m_hoverCol, cursor);
		if (m_hoverRow != -1 && m_hoverCol != -1) {
			cursor->FUN_00424160(1);
		}
		sPoint2 mouse;
		cursor->FUN_00424130((sVec2*) &mouse);
		if (AbsF(m_mouseX - mouse.m_x) > 0.0001f || AbsF(m_mouseY - mouse.m_y) > 0.0001f || click != 0) {
			if (m_hoverRow != -1 && m_hoverCol != -1) {
				row = m_hoverRow;
				col = m_hoverCol;
				if (row != m_row || col != m_col) {
					FUN_00424c80(0);
					m_col = col;
					m_row = row;
					FUN_00424c80(1);
					*p_out = 3;
				}
			}
			m_mouseX = mouse.m_x;
			m_mouseY = mouse.m_y;
		}
	}

	unsigned int stick = p_input->m_stickPressed;
	if (stick & 0xc) {
		row += ((stick & 4) ? -2 : 0) + 1;
		if (row < 0) {
			row = (m_wrap != 0) ? 5 : 0;
		}
		else if (row > m_rows) {
			if (m_row == 5) {
				if (row > 4) {
					row = (m_wrap != 0) ? 0 : 5;
				}
				else {
					row = m_rows;
				}
			}
			else {
				row = 5;
			}
		}

		if (row != m_row) {
			if (row == 5) {
				*p_out = 3;
				col = 0;
			}
			else {
				if (m_row == 5) {
					int columns[3];
					columns[0] = 4;
					columns[1] = 8;
					columns[2] = 9;
					col = columns[m_col];
				}
				if (m_grid[row][col] == 0) {
					int step = (col <= 5) ? 1 : -1;
					do {
						col += step;
					} while (m_grid[row][col] == 0);
				}
				*p_out = 3;
			}
		}
	}
	else if (stick & 3) {
		int step = ((stick & 1) ? -2 : 0) + 1;
		do {
			int count = 10;
			int wrap = m_wrap;
			if (row == 5) {
				count = 3;
				if (m_len == 0) {
					wrap = 0;
					count = 2;
				}
			}
			col += step;
			if (col < 0) {
				if (wrap != 0) {
					col = count - 1;
				}
				else {
					col = m_col;
				}
			}
			else if (col > count - 1) {
				if (wrap != 0) {
					col = 0;
				}
				else {
					col = m_col;
				}
			}
		} while (row != 5 && m_grid[row][col] == 0);

		if (col != m_col) {
			*p_out = 3;
		}
	}
	else {
		unsigned int pressed = p_input->m_pressed;
		if ((pressed & 1) == 0 && (click == 0 || m_hoverRow != m_row || m_hoverCol != m_col)) {
			if ((pressed & 0x202) != 0 || rightClick != 0) {
				*p_out = 1;
				return 1;
			}
			FUN_004251e0(p_out, &row, &col);
		}
		else {
			int typed = 0;
			if (m_row == 5) {
				if (m_col == 1) {
					if (m_len != 0) {
						FUN_00424c40();
						*p_out = 1;
					}
					else {
						*p_out = 2;
					}
				}
				else if (m_col == 2) {
					if (m_len != 0) {
						m_done = 1;
						*p_out = 0;
					}
					else {
						*p_out = 2;
					}
				}
				else {
					typed = 1;
				}
			}
			else {
				typed = 1;
			}

			if (typed) {
				*p_out = 0;
				FUN_00424bb0(m_row, m_col);
				if (m_len >= 8) {
					row = 5;
					col = 2;
				}
			}
		}
	}

	if (*p_out != -1) {
		if (m_len < 8 || (row == 5 && col != 0)) {
			FUN_00424c80(0);
			m_row = row;
			m_col = col;
			FUN_00424c80(1);
		}
		else {
			*p_out = 2;
		}
	}

	return (m_done != 0) ? 2 : 0;
}

// FUNCTION: LEGORACERS2 0x4251e0
void cNameEntry::FUN_004251e0(int* p_out, int* p_row, int* p_col)
{
	cControllerInputDevice* pad = g_unk0x549e80->VTable0x10(0, 1);
	if (pad == 0) {
		return;
	}

	int key = 0;
	while (!pad->VTable0x04(key)) {
		key++;
		if (key >= 0x100) {
			m_lastKey = -1;
			return;
		}
	}

	if (key < 0) {
		m_lastKey = -1;
		return;
	}

	if (key == m_lastKey) {
		return;
	}

	m_lastKey = key;
	if (key == 0xe) {
		if (m_len > 0) {
			*p_out = 0;
			FUN_00424c40();
			if (m_len == 0) {
				*p_row = 5;
				*p_col = 1;
				return;
			}
			*p_row = 5;
			*p_col = 2;
			return;
		}
		*p_out = 2;
		return;
	}

	int digit = -1;
	switch (key) {
	case 0x39:
		digit = 10;
		break;
	case 0x47:
		digit = 7;
		break;
	case 0x48:
		digit = 8;
		break;
	case 0x49:
		digit = 9;
		break;
	case 0x4b:
		digit = 4;
		break;
	case 0x4c:
		digit = 5;
		break;
	case 0x4d:
		digit = 6;
		break;
	case 0x4f:
		digit = 1;
		break;
	case 0x50:
		digit = 2;
		break;
	case 0x51:
		digit = 3;
		break;
	case 0x52:
		digit = 0;
		break;
	}

	int row;
	int col;
	if (digit == -1) {
		sCtlPair pair;
		pair.m_kind = 0;
		pair.m_value = key;
		const wchar_t* text = FUN_004155b0(1, &pair);
		if (text == 0) {
			return;
		}
		wchar_t ch = text[0];
		if (ch == 0) {
			return;
		}
		if (text[1] != 0) {
			return;
		}

		int shift = 0;
		if (ch < 0x100) {
			unsigned char b = (unsigned char) ch;
			if ((b > 0x60 && b < 0x7b) || b > 0xdf) {
				shift = -0x20;
			}
		}

		if (m_rows < 0) {
			return;
		}
		row = 0;
		for (;;) {
			col = 0;
			for (;;) {
				if (m_grid[row][col] == (wchar_t) (ch + shift)) {
					goto found;
				}
				col++;
				if (col >= 10) {
					break;
				}
			}
			row++;
			if (row > m_rows) {
				return;
			}
		}
	}
	else if (digit == 10) {
		row = 5;
		col = 0;
	}
	else {
		row = m_rows;
		col = digit;
	}

found:
	if (row < 0 || col < 0) {
		return;
	}

	if (m_len < 8) {
		*p_out = 0;
		FUN_00424bb0(row, col);
		*p_row = 5;
		*p_col = 2;
		return;
	}
	*p_out = 2;
}

// FUNCTION: LEGORACERS2 0x425460
wchar_t* cNameEntry::FUN_00425460()
{
	if (m_done == 0) {
		return 0;
	}
	return m_name;
}

// FUNCTION: LEGORACERS2 0x425480
void cNameEntry::FUN_00425480(int* p_row, int* p_col, cMouseCursor* p_cursor)
{
	*p_row = -1;
	*p_col = -1;
	if (m_len < 8) {
		for (int row = 0; row < 5; row++) {
			for (int col = 0; col < 10; col++) {
				cOverlayText* text = m_keys[row][col];
				if (text->m_text[0] != 0 && p_cursor->FUN_004241a0(text)) {
					*p_row = row;
					*p_col = col;
					break;
				}
			}
			if (*p_row != -1) {
				break;
			}
		}
	}

	if (*p_row != -1) {
		return;
	}

	for (int i = 0; i < 3; i++) {
		sOverlaySprite* sprite = m_sprites[i];
		if (sprite != 0) {
			int check;
			if (i == 0) {
				check = (m_len < 8);
			}
			else {
				check = (i != 2 || m_len != 0);
			}
			if (check && p_cursor->FUN_00424220(sprite)) {
				*p_row = 5;
				*p_col = i;
				return;
			}
		}
	}
}

// FUNCTION: LEGORACERS2 0x425560
void cNameEntry::VTable0x14(const sVec2* p_min, const sVec2* p_max)
{
	cMenuItem::VTable0x14(p_min, p_max);
	int i;
	for (i = 0; i < 8; i++) {
		if (m_nameText[i] != 0) {
			m_nameText[i]->FUN_004b3ee0(p_min, p_max);
		}
		if (m_cursorText[i] != 0) {
			m_cursorText[i]->FUN_004b3ee0(p_min, p_max);
		}
	}
	for (i = 0; i < 5; i++) {
		for (int j = 0; j < 10; j++) {
			if (m_keys[i][j] != 0) {
				m_keys[i][j]->FUN_004b3ee0(p_min, p_max);
			}
		}
	}
	for (i = 0; i < 3; i++) {
		if (m_sprites[i] != 0) {
			m_sprites[i]->FUN_004b3090(p_min, p_max);
		}
	}
}

// FUNCTION: LEGORACERS2 0x425610
void cNameEntry::VTable0x00()
{
	sPoint2 v;
	v.m_x = 1.0f;
	v.m_y = 1.0f;
	m_boundsMin = v;
	v.m_x = 0.0f;
	v.m_y = 0.0f;
	m_boundsMax = v;
	v.m_x = 1.0f;
	v.m_y = 1.0f;
	m_unk0x38 = v;
	v.m_x = 0.0f;
	v.m_y = 0.0f;
	m_unk0x40 = v;

	sPoint2 lo;
	sPoint2 hi;
	lo.m_x = 0.0f;
	lo.m_y = 0.0f;
	hi.m_x = 0.0f;
	hi.m_y = 0.0f;
	for (int i = 0; i < 16; i++) {
		cOverlayText* text;
		if (i < 8) {
			text = m_cursorText[i];
		}
		else {
			text = m_nameText[i - 8];
		}
		if (text->m_text[0] != 0) {
			text->FUN_004b3f30((sVec2*) &lo, (sVec2*) &hi);
			if (lo.m_x < m_boundsMin.m_x) {
				m_boundsMin.m_x = lo.m_x;
			}
			if (lo.m_y < m_boundsMin.m_y) {
				m_boundsMin.m_y = lo.m_y;
			}
			if (m_boundsMax.m_x < hi.m_x) {
				m_boundsMax.m_x = hi.m_x;
			}
			if (m_boundsMax.m_y < hi.m_y) {
				m_boundsMax.m_y = hi.m_y;
			}
		}
	}

	for (int row = 0; row < 5; row++) {
		for (int col = 0; col < 10; col++) {
			if (m_keys[row][col]->m_text[0] != 0) {
				m_keys[row][col]->FUN_004b3f30((sVec2*) &lo, (sVec2*) &hi);
				if (lo.m_x < m_boundsMin.m_x) {
					m_boundsMin.m_x = lo.m_x;
				}
				if (lo.m_y < m_boundsMin.m_y) {
					m_boundsMin.m_y = lo.m_y;
				}
				if (m_boundsMax.m_x < hi.m_x) {
					m_boundsMax.m_x = hi.m_x;
				}
				if (m_boundsMax.m_y < hi.m_y) {
					m_boundsMax.m_y = hi.m_y;
				}
			}
		}
	}

	for (int k = 0; k < 3; k++) {
		if (m_sprites[k] != 0) {
			m_sprites[k]->FUN_004b2fd0((sVec2*) &lo, (sVec2*) &hi);
			if (lo.m_x < m_boundsMin.m_x) {
				m_boundsMin.m_x = lo.m_x;
			}
			if (lo.m_y < m_boundsMin.m_y) {
				m_boundsMin.m_y = lo.m_y;
			}
			if (m_boundsMax.m_x < hi.m_x) {
				m_boundsMax.m_x = hi.m_x;
			}
			if (m_boundsMax.m_y < hi.m_y) {
				m_boundsMax.m_y = hi.m_y;
			}
		}
	}
}
