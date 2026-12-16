#include "speedconv.h"
#include "nameentry.h"

#include "controlconfig.h"
#include "frontend.h"
#include "gameview.h"
#include "localisation.h"
#include "maths.h"
#include "mousecursor.h"
#include "hudgraphics.h"
#include "gameflow.h"

// Compilation unit 0x4242b0 - 0x425820. It starts with the maths.h 2 pi initialiser (0x4242a0 /
// 0x4242b0); the dynamic initialisers behind the thunks 0x4242c0 - 0x424380 set the globals below
// in this order. Not annotated.

// GLOBAL: LEGORACERS2 0x5619e8
const sVec2 AlphabetGridGap(0.06f, 0.06f); // key spacing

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
// GLOBAL: LEGORACERS2 0x53041c
static const float k_unk0x53041c = 4.5f;

// GLOBAL: LEGORACERS2 0x5619f0
float BottomRowOffset2X = AlphabetGridGap.m_x * 3.0f; // offsets of the second and third button
// UNSURE-NAME
// GLOBAL: LEGORACERS2 0x5619f4
float BottomRowOffset3X = AlphabetGridGap.m_x * 1.25f;

// GLOBAL: LEGORACERS2 0x5619e0
const sVec2 BottomRowSpaceBarSize(0.25f, 1.0f / 24.0f); // size of the first button
// GLOBAL: LEGORACERS2 0x5619f8
const sVec2 BottomRowButtonSize(1.0f / 16.0f, 1.0f / 12.0f); // size of the other two

// Menu text description with the menu code's default order (color, flags, scale, speed, viewport,
// clip rectangle) in an inline constructor: field stores inside an inline do not take user symbol
// ids, which keeps the later `pos` additions' operand order (0x424430; the field-by-field form
// flips them, sTextStringProps's order loses the zero register for the clip temporary).
struct sNameTextDesc : sTextStringProps {
	sNameTextDesc()
	{
		m_color = 0xffffffff;
		m_flags = 0;
		m_scale = 1.0f;
		m_speed = 0;
		m_viewport = tOverlayCameraFull;
		m_clip[0] = sVec2(0.0f, 0.0f);
		m_clip[1] = sVec2(1.0f, 1.0f);
	}
};

// FUNCTION: LEGORACERS2 0x4243b0
cNameEntry::cNameEntry()
    : cMenuItem(-1), m_mouse(-1.0f, -1.0f), m_hoverRow(-1), m_hoverCol(-1), m_lastKey(-1)
{
	int i;
	for (i = 0; i < 5; i++) {
		for (int j = 0; j < 10; j++) {
			m_keys[i][j] = 0;
		}
	}
	for (i = 0; i < 3; i++) {
		m_sprites[i] = 0;
	}
	for (i = 0; i < 8; i++) {
		m_nameText[i] = 0;
		m_cursorText[i] = 0;
	}
}

// FUNCTION: LEGORACERS2 0x424430
void cNameEntry::Begin(int p_id, const sVec2& p_pos, wchar_t* p_name, int p_wrap)
{
	// pos at function scope (the description's clip temporaries then share the letter cursor's slot,
	// not pos's) and the row loop addressing through `index` (one induction variable for the keys and
	// the exit test, no down-counter) reproduce the original frame (0x424430 81.6 -> 89.7).
	sVec2 pos;
	cMenuItem::Begin();
	m_id = p_id;
	m_wrap = p_wrap;

	sNameTextDesc desc;
	desc.m_font = m_font;
	desc.m_layer = 9;

	int i;
	int j;			// also the letters-per-row count below: the original shares one variable (res5, ilsolve E1)
	for (i = 0; i < 8; i++) {
		m_nameText[i] = g_overlayManager.GetTextString(desc, -1);
		m_cursorText[i] = g_overlayManager.GetTextString(desc, -1);
	}
	for (i = 0; i < 5; i++) {
		for (j = 0; j < 10; j++) {
			m_keys[i][j] = g_overlayManager.GetTextString(desc, -1);
		}
	}

	wchar_t* letters;
	cLocalisationStringsManager* loc = g_unk0x679b70;
	if (loc->GetString(0xb5, letters) != 0) {
		const wchar_t* end = letters;
		while (*end != 0) {
			end++;
		}
		int length = end - letters;
		int rows = (length + 9) / 10;
		m_rows = rows;
		j = length / rows;
		i = j & 1;		// i reused as the odd-row flag (the frame slot and the early `and` need it, 100)
		int acc = 0;
		int row;
		int remainder = length - rows * j;
		float startX = p_pos.m_x - k_unk0x53041c * AlphabetGridGap.m_x;
		pos.m_y = k_unk0x5303e0 + p_pos.m_y;
		int skip = (10 - j) >> 1;
		const wchar_t* letter = letters;

		for (row = 0; row < 4; row++) {
			pos.m_x = startX;
			if (i) {
				pos.m_x = AlphabetGridGap.m_x * 0.5f + startX;
			}
			length = 0;		// length reused as this row's letter count (shared in the original, res5)
			if (row < m_rows) {
				length = j;
				acc += remainder;
				if (acc >= m_rows) {
					length = j + 1;
					acc -= m_rows;
					pos.m_x = pos.m_x - AlphabetGridGap.m_x * 0.5f;
				}
			}
			for (int col = 0; col < 10; col++) {
				if (col >= skip && col < skip + length) {
					wchar_t text[2];
					text[0] = *letter;
					m_grid[row][col] = text[0];
					letter++;
					text[1] = 0;
					m_keys[row][col]->SetPosition(pos, -1);
					m_keys[row][col]->SetText(text, 1, 0);
				}
				else {
					m_grid[row][col] = 0;
					m_keys[row][col]->SetText(-1, 0, 0);
				}
				pos.m_x = pos.m_x + AlphabetGridGap.m_x;
			}
			if (row < m_rows - 1) {
				pos.m_y = pos.m_y + AlphabetGridGap.m_y;
			}
		}

		pos.m_y = pos.m_y + AlphabetGridGap.m_y;
		pos.m_x = startX;
		for (int digit = 0; digit < 10; digit++) {
			m_grid[m_rows][digit] = digit + 0x30;
			wchar_t text[2];
			text[0] = m_grid[m_rows][digit];
			text[1] = 0;
			m_keys[m_rows][digit]->SetPosition(pos, -1);
			m_keys[m_rows][digit]->SetText(text, 1, 0);
			pos.m_x = pos.m_x + AlphabetGridGap.m_x;
		}

		cOverlayTextureManager* table = gTheGameManager.m_pOverlayTextureManager;
		sOverlayProps spriteDesc;
		spriteDesc.m_mode = tOverlayFlagCentred;
		spriteDesc.m_transparency = tAdditiveAlphaOptimised;
		for (i = 0; i < 3; i++) {
			cOverlay* sprite = g_overlayManager.GetOverlay(spriteDesc);
			m_sprites[i] = sprite;
			sprite->SetTextureRect(*table->FUN_inline_Entry(0xaf + i));
			m_sprites[i]->SetLayer(9);
			m_sprites[i]->SetVisibility(1);
			if (i == tNameEntryButtonOk) {
				m_sprites[tNameEntryButtonOk]->SetAlpha(0x7f);
			}
		}

		pos.m_x = p_pos.m_x;
		pos.m_y = pos.m_y + k_unk0x5303e4;
		m_sprites[tNameEntryButtonSpace]->SetPosition(pos);
		m_sprites[tNameEntryButtonSpace]->SetSize(BottomRowSpaceBarSize);
		pos.m_x = pos.m_x + BottomRowOffset2X;
		m_sprites[tNameEntryButtonBackspace]->SetPosition(pos);
		m_sprites[tNameEntryButtonBackspace]->SetSize(BottomRowButtonSize);
		pos.m_x = pos.m_x + BottomRowOffset3X;
		m_sprites[tNameEntryButtonOk]->SetPosition(pos);
		m_sprites[tNameEntryButtonOk]->SetSize(BottomRowButtonSize);

		m_len = 0;
		wchar_t* dest = m_name;
		const wchar_t* src = p_name;
		do {
			*dest = *src;
			m_len++;
			dest++;
		} while (*src++ != 0);
		m_len--;

		float rowX = p_pos.m_x - k_unk0x5303e8 * 3.5f;
		pos.m_x = rowX;
		pos.m_y = pos.m_y + k_unk0x5303ec;
		wchar_t text[2];
		text[1] = 0;
		for (i = 0; i < 8; i++) {
			if (i < m_len) {
				text[0] = m_name[i];
			}
			else {
				text[0] = 0;
			}
			m_nameText[i]->SetText(text, 1, 0);
			m_nameText[i]->SetScale(k_unk0x5303f0);
			m_nameText[i]->SetPosition(pos, -1);
			pos.m_x = pos.m_x + k_unk0x5303e8;
		}

		pos.m_y = pos.m_y + k_unk0x5303f4;
		pos.m_x = rowX;
		for (i = 0; i < 8; i++) {
			m_cursorText[i]->SetText((unsigned char*) "-", 1, 0);
			m_cursorText[i]->SetScale(k_unk0x5303f8);
			m_cursorText[i]->SetPosition(pos, -1);
			pos.m_x = pos.m_x + k_unk0x5303e8;
		}

		m_row = 5;
		m_col = tNameEntryButtonOk;
		m_done = 0;
		HighlightActiveChars(1);
		HighlightUnderString(1);
		cMouseControl* cursor = gTheGameManager.m_pSecondaryManager->m_cursor;
		if (cursor != 0 && cursor->m_enabled != 0) {
			cursor->GetCursorPosition(m_mouse);
			GetMouseActiveChar(m_hoverRow, m_hoverCol, cursor);
		}
		FindMenuItemBounds();
	}
}

// FUNCTION: LEGORACERS2 0x424b10
void cNameEntry::End()
{
	cOverlay** sprite = &m_sprites[2];
	int i;
	for (i = 0; i < 3; i++, sprite--) {
		if (*sprite != 0) {
			(*sprite)->Free();
			*sprite = 0;
		}
	}

	cTextString** key = &m_keys[4][9];
	for (i = 0; i < 5; i++) {
		for (int j = 0; j < 10; j++, key--) {
			if (*key != 0) {
				(*key)->Free();
				*key = 0;
			}
		}
	}

	for (i = 7; i >= 0; i--) {
		if (m_cursorText[i] != 0) {
			m_cursorText[i]->Free();
			m_cursorText[i] = 0;
		}
		if (m_nameText[i] != 0) {
			m_nameText[i]->Free();
			m_nameText[i] = 0;
		}
	}

	cMenuItem::End();
}

// FUNCTION: LEGORACERS2 0x424bb0
void cNameEntry::AddNameChar(int p_row, int p_col)
{
	HighlightUnderString(0);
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
	m_nameText[m_len]->SetText(text, 9, 0);
	m_len++;
	HighlightUnderString(1);
}

// FUNCTION: LEGORACERS2 0x424c40
void cNameEntry::DeleteNameChar()
{
	HighlightUnderString(0);
	m_len--;
	m_name[m_len] = 0;
	m_nameText[m_len]->SetText(-1, 0, 0);
	HighlightUnderString(1);
}

// FUNCTION: LEGORACERS2 0x424c80
void cNameEntry::HighlightActiveChars(int p_on)
{
	unsigned int colour = 0xffffffff;
	if (p_on != 0) {
		if ((~gTheGameManager.m_pMenuManager->m_activePlayers & 1) == 0) {
			colour = NiceRedColour.m_value;
		}
		else {
			colour = NiceBlueColour.m_value;
		}
	}

	if (m_row == 5) {
		cOverlay* sprite = m_sprites[m_col];
		if (m_col == tNameEntryButtonOk) {
			sprite->SetAlpha((p_on != 0) ? 0xff : 0x7f);
			return;
		}
		sprite->SetColour(*(const cBGRA*) &colour);
		return;
	}
	m_keys[m_row][m_col]->SetColour(*(const cBGRA*) &colour);
}

// FUNCTION: LEGORACERS2 0x424d10
void cNameEntry::HighlightUnderString(int p_on)
{
	unsigned int colour = 0xffffffff;
	if (p_on != 0) {
		if ((~gTheGameManager.m_pMenuManager->m_activePlayers & 1) == 0) {
			colour = NiceRedColour.m_value;
		}
		else {
			colour = NiceBlueColour.m_value;
		}
	}

	if (m_len < 8) {
		m_cursorText[m_len]->SetColour(*(const cBGRA*) &colour);
	}
}

// FUNCTION: LEGORACERS2 0x424d70
int cNameEntry::Update(int& p_out, const sEdgeControlData& p_input)
{
	p_out = -1;
	int row = m_row;
	int click = 0;
	int col = m_col;
	cMouseControl* cursor = gTheGameManager.m_pSecondaryManager->m_cursor;
	int rightClick = 0;
	if (cursor != 0 && cursor->m_enabled != 0) {
		if (cursor->m_pressed & 1) {
			click = 1;
		}
		if (cursor->m_pressed & 2) {
			rightClick = 1;
		}
		GetMouseActiveChar(m_hoverRow, m_hoverCol, cursor);
		if (m_hoverRow != -1 && m_hoverCol != -1) {
			cursor->SetCursorActive(1);
		}
		sPoint2 mouse;
		cursor->GetCursorPosition(*((sVec2*) &mouse));
		if (AbsBits(m_mouse.m_x - mouse.m_x) > 0.0001f || AbsBits(m_mouse.m_y - mouse.m_y) > 0.0001f || click != 0) {
			if (m_hoverRow != -1 && m_hoverCol != -1) {
				row = m_hoverRow;
				col = m_hoverCol;
				if (row != m_row || col != m_col) {
					HighlightActiveChars(0);
					m_row = row;
					m_col = col;
					HighlightActiveChars(1);
					p_out = 3;
				}
			}
			m_mouse.m_x = mouse.m_x;
			m_mouse.m_y = mouse.m_y;
		}
	}

	unsigned int stick = p_input.EdgeAxesBits;
	if (stick & 0xc) {
		row += (stick & 4) ? -1 : 1;
		if (row < 0) {
			row = (m_wrap != 0) ? 5 : 0;
		}
		else if (row > m_rows) {
			if (m_row == 5) {
				if (row < 5) {
					row = m_rows;
				}
				else {
					row = (m_wrap != 0) ? 0 : 5;
				}
			}
			else {
				row = 5;
			}
		}

		if (row != m_row) {
			if (row == 5) {
				p_out = 3;
				col = tNameEntryButtonSpace;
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
					int step = ((col > 5) ? -2 : 0) + 1;
					do {
						col += step;
					} while (m_grid[row][col] == 0);
				}
				p_out = 3;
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
			p_out = 3;
		}
	}
	else {
		unsigned int pressed = p_input.m_pressed;
		if ((pressed & 1) == 0 && (click == 0 || m_hoverRow != m_row || m_hoverCol != m_col)) {
			if ((pressed & 0x202) != 0 || rightClick != 0) {
				p_out = 1;
				return 1;
			}
			CheckForKeyboardTyping(p_out, row, col);
		}
		else {
			int typed = 0;
			if (m_row == 5) {
				switch (m_col) {
				case tNameEntryButtonBackspace:
					if (m_len != 0) {
						DeleteNameChar();
						p_out = 1;
					}
					else {
						p_out = 2;
					}
					break;
				case tNameEntryButtonOk:
					if (m_len != 0) {
						m_done = 1;
						p_out = 0;
					}
					else {
						p_out = 2;
					}
					break;
				default:
					typed = 1;
					break;
				}
			}
			else {
				typed = 1;
			}

			if (typed) {
				p_out = 0;
				AddNameChar(m_row, m_col);
				if (m_len >= 8) {
					row = 5;
					col = tNameEntryButtonOk;
				}
			}
		}
	}

	if (p_out != -1) {
		if (m_len < 8 || (row == 5 && col != tNameEntryButtonSpace)) {
			HighlightActiveChars(0);
			m_row = row;
			m_col = col;
			HighlightActiveChars(1);
		}
		else {
			p_out = 2;
		}
	}

	return (m_done != 0) ? 2 : 0;
}

// FUNCTION: LEGORACERS2 0x4251e0
void cNameEntry::CheckForKeyboardTyping(int& p_out, int& p_row, int& p_col)
{
	cInputDevice* pad = gpInputSystem->GetNextDevice(0, tKeyboard);
	if (pad == 0) {
		return;
	}

	int key = -1;
	for (int i = 0; i < 0x100; i++) {
		if (pad->IsButtonDown(i)) {
			key = i;
			break;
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
			p_out = 0;
			DeleteNameChar();
			if (m_len == 0) {
				p_row = 5;
				p_col = tNameEntryButtonBackspace;
				return;
			}
			p_row = 5;
			p_col = tNameEntryButtonOk;
			return;
		}
		p_out = 2;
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
	// col starts as a copy of the digit: the copy sits in the switch's join block, so c2 does not
	// thread the case constants past the digit tests (the original's `mov eax,K; jmp join`).
	int col = digit;
	if (digit != -1) {
		if (digit == 10) {
			row = 5;
			col = tNameEntryButtonSpace;
		}
		else {
			row = m_rows;
		}
	}
	else {
		sMapping pair;
		pair.m_kind = 0;
		pair.m_value = key;
		const wchar_t* text = cControllerConfig::GetUnicodeStringFromMapping(tKeyboard, pair);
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
		if (ch <= 0xff) {
			unsigned char b = (unsigned char) ch;
			if ((b >= 0x61 && b <= 0x7a) || (b >= 0xe0 && b <= 0xff)) {
				shift = -0x20;
			}
		}

		ch += shift;
		// A do-while behind its own entry test (not a for loop): the original's row loop ends
		// `cmp; jg exit; jmp top` (a for loop, a top-tested for (;;) or a while loop end in `jle top`).
		int found = 0;
		int r = 0;
		if (m_rows >= 0) {
			do {
				for (col = 0; col < 10; col++) {
					if (m_grid[r][col] == ch) {
						row = r;
						found = 1;
						break;
					}
				}
			} while (!found && ++r <= m_rows);
		}
		if (!found) {
			return;
		}
	}

	if (row < 0 || col < 0) {
		return;
	}

	if (m_len < 8) {
		p_out = 0;
		AddNameChar(row, col);
		p_row = 5;
		p_col = tNameEntryButtonOk;
		return;
	}
	p_out = 2;
}

// FUNCTION: LEGORACERS2 0x425460
wchar_t* cNameEntry::GetName()
{
	if (m_done != 0) {
		return m_name;
	}
	return 0;
}

// FUNCTION: LEGORACERS2 0x425480
void cNameEntry::GetMouseActiveChar(int& p_row, int& p_col, const cMouseControl* p_cursor)
{
	p_row = -1;
	p_col = -1;
	if (m_len < 8) {
		for (int row = 0; row < 5; row++) {
			for (int col = 0; col < 10; col++) {
				cTextString* text = m_keys[row][col];
				if (text->m_text[0] != 0 && p_cursor->IsCursorWithinStringBounds(text)) {
					p_row = row;
					p_col = col;
					break;
				}
			}
			if (p_row != -1) {
				break;
			}
		}
	}

	if (p_row != -1) {
		return;
	}

	for (int i = 0; i < 3; i++) {
		cOverlay* sprite = m_sprites[i];
		if (sprite != 0) {
			if (i == tNameEntryButtonSpace) {
				if (m_len >= 8) {
					continue;
				}
			}
			else if (i == tNameEntryButtonOk) {
				if (m_len == 0) {
					continue;
				}
			}
			if (p_cursor->IsCursorWithinOverlayBounds(sprite)) {
				p_row = 5;
				p_col = i;
				return;
			}
		}
	}
}

// FUNCTION: LEGORACERS2 0x425560
void cNameEntry::SetClipWindow(const sVec2& p_min, const sVec2& p_max)
{
	cMenuItem::SetClipWindow(p_min, p_max);
	int i;
	for (i = 0; i < 8; i++) {
		if (m_nameText[i] != 0) {
			m_nameText[i]->SetClipWindow(p_min, p_max);
		}
		if (m_cursorText[i] != 0) {
			m_cursorText[i]->SetClipWindow(p_min, p_max);
		}
	}
	for (i = 0; i < 5; i++) {
		for (int j = 0; j < 10; j++) {
			if (m_keys[i][j] != 0) {
				m_keys[i][j]->SetClipWindow(p_min, p_max);
			}
		}
	}
	for (i = 0; i < 3; i++) {
		if (m_sprites[i] != 0) {
			m_sprites[i]->SetClipWindow(p_min, p_max);
		}
	}
}

// FUNCTION: LEGORACERS2 0x425610
void cNameEntry::FindMenuItemBounds()
{
	m_boundsMin = sVec2(1.0f, 1.0f);
	m_boundsMax = sVec2(0.0f, 0.0f);
	m_menuItemTabBoundMin = sVec2(1.0f, 1.0f);
	m_menuItemTabBoundMax = sVec2(0.0f, 0.0f);

	sPoint2 lo;
	sPoint2 hi;
	for (int i = 0; i < 16; i++) {
		cTextString* text;
		if (i < 8) {
			text = m_cursorText[i];
		}
		else {
			text = m_nameText[i - 8];
		}
		if (text->m_text[0] != 0) {
			text->GetStringBounds(*((sVec2*) &lo), *((sVec2*) &hi));
			if (lo.m_x < m_boundsMin.m_x) {
				m_boundsMin.m_x = lo.m_x;
			}
			if (lo.m_y < m_boundsMin.m_y) {
				m_boundsMin.m_y = lo.m_y;
			}
			if (hi.m_x > m_boundsMax.m_x) {
				m_boundsMax.m_x = hi.m_x;
			}
			if (hi.m_y > m_boundsMax.m_y) {
				m_boundsMax.m_y = hi.m_y;
			}
		}
	}

	for (int row = 0; row < 5; row++) {
		for (int col = 0; col < 10; col++) {
			if (m_keys[row][col]->m_text[0] != 0) {
				m_keys[row][col]->GetStringBounds(*((sVec2*) &lo), *((sVec2*) &hi));
				if (lo.m_x < m_boundsMin.m_x) {
					m_boundsMin.m_x = lo.m_x;
				}
				if (lo.m_y < m_boundsMin.m_y) {
					m_boundsMin.m_y = lo.m_y;
				}
				if (hi.m_x > m_boundsMax.m_x) {
					m_boundsMax.m_x = hi.m_x;
				}
				if (hi.m_y > m_boundsMax.m_y) {
					m_boundsMax.m_y = hi.m_y;
				}
			}
		}
	}

	for (int k = 0; k < 3; k++) {
		if (m_sprites[k] != 0) {
			m_sprites[k]->GetOverlayBounds(*((sVec2*) &lo), *((sVec2*) &hi));
			if (lo.m_x < m_boundsMin.m_x) {
				m_boundsMin.m_x = lo.m_x;
			}
			if (lo.m_y < m_boundsMin.m_y) {
				m_boundsMin.m_y = lo.m_y;
			}
			if (hi.m_x > m_boundsMax.m_x) {
				m_boundsMax.m_x = hi.m_x;
			}
			if (hi.m_y > m_boundsMax.m_y) {
				m_boundsMax.m_y = hi.m_y;
			}
		}
	}
}

// FUNCTION: LEGORACERS2 0x479030 FOLDED
void cNameEntry::ShutDown()
{
}

// FUNCTION: LEGORACERS2 0x416b80 FOLDED
void cNameEntry::Initialise(cFont* p_font)
{
	m_font = p_font;
}
