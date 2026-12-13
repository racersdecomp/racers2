#include "speedconv.h"
#include "menulist.h"
#include "frontend.h"

#include "maths.h"
#include "overlay.h"
#include "gameflow.h"
#include "terrain.h"

// 0x416b00 (jmp thunk) / 0x416b10: dynamic initialiser of this unit's DOUBLE_PI (0x56... from
// maths.h). Not annotated.

// The width template (" 99") measured to size the value column.
// GLOBAL: LEGORACERS2 0x53ec84
char g_menuWidthText[] = " 99";

// The colour of the selected row.

union sMenuColor {
	unsigned int m_all;
	struct {
		unsigned char m_b;
		unsigned char m_g;
		unsigned char m_r;
		unsigned char m_a;
	};
};

// Distance between two rows.
// GLOBAL: LEGORACERS2 0x52fb2c
const float g_menuRowStep = 0.025f;

// Scale of the row texts.
// GLOBAL: LEGORACERS2 0x52fb30
const float g_menuTextScale = 0.4f;

// FUNCTION: LEGORACERS2 0x416b20
cLeagueTracks::cLeagueTracks()
	: cMenuBase(-1), m_active(0), m_selected(-1), m_title(0), m_mouse(-1.0f, -1.0f), m_hover(-1)
{
	for (int i = 0; i < 10; i++) {
		m_labels[i] = 0;
		m_values[i] = 0;
	}
}

// FUNCTION: LEGORACERS2 0x416b80 FOLDED
void cLeagueTracks::Initialise(cFont* p_font)
{
	m_font = p_font;
}

// FUNCTION: LEGORACERS2 0x416b90
void cLeagueTracks::Begin(int p_a, const sVec2& p_pos, int p_b)
{
	cMenuItem::Begin();
	m_id = p_a;
	m_wrap = p_b;
	m_selected = -1;
	m_pos = *(sPoint2*) &p_pos;
	int i;
	sTextStringProps desc;
	desc.m_font = m_font;
	m_title = g_overlayManager.GetTextString(desc, -1);
	m_unk0xb0 = 0;
	m_unk0xb4 = 0;
	if (m_title) {
		m_unk0xb0 = gTheGameManager.m_pMenuManager->GetMaxTrackNameWidth(-1, m_title);
		m_unk0xb0 = m_unk0xb0 * g_menuTextScale;
		m_title->SetText((unsigned char*) g_menuWidthText, 4, 0);
		m_unk0xb4 = m_title->m_width;
		m_unk0xb4 = m_unk0xb4 * g_menuTextScale;
		m_title->Free();
	}
	desc.m_layer = 9;
	for (i = 0; i < 10; i++) {
		m_labels[i] = g_overlayManager.GetTextString(desc, -1);
		m_values[i] = g_overlayManager.GetTextString(desc, -1);
	}
	float halfName = m_unk0xb4 * 0.5f;
	sPoint2 left = *(sPoint2*) &p_pos;
	left.m_x = left.m_x - halfName;
	sPoint2 right = left;
	right.m_x = m_unk0xb0 * 0.5f + right.m_x;
	for (i = 0; i < 10; i++) {
		m_labels[i]->SetPosition(*((sVec2*) &left), -1);
		m_values[i]->SetPosition(*((sVec2*) &right), -1);
		left.m_y = g_menuRowStep + left.m_y;
		right.m_y = left.m_y;
	}
	SetTrackStrings();
	cMouseControl* cursor = gTheGameManager.m_pSecondaryManager->m_cursor;
	if (cursor && cursor->m_enabled) {
		cursor->GetCursorPosition(*((sVec2*) &m_mouse));
		GetMouseActiveOption(m_hover, cursor);
	}
	FindMenuItemBounds();
}

// FUNCTION: LEGORACERS2 0x416da0
void cLeagueTracks::End()
{
	for (int i = 9; i >= 0; i--) {
		if (m_values[i]) {
			m_values[i]->Free();
			m_values[i] = 0;
		}
		if (m_labels[i]) {
			m_labels[i]->Free();
			m_labels[i] = 0;
		}
	}
	cMenuBase::End();
}

// FUNCTION: LEGORACERS2 0x416df0
int cLeagueTracks::Update(int& p_out, const sMenuInput& p_input)
{
	p_out = -1;
	int active = m_active;
	int pressed;
	int result;
	result = 0;
	if (m_controlsActive != 0) {
		if (p_input.m_pressed == 0) {
			m_controlsActive = 0;
		}
		else {
			active = 0;
		}
	}
	int sel = m_selected;
	if (active != 0) {
		int rows = gpRaceData->m_numLeagueRaces;
		if (p_input.EdgeAxesBits & 4) {
			sel = sel - 1;
		}
		else if (p_input.EdgeAxesBits & 8) {
			sel = sel + 1;
		}
		pressed = 0;
		cMouseControl* cursor = gTheGameManager.m_pSecondaryManager->m_cursor;
		if (cursor && cursor->m_enabled) {
			if (*(unsigned char*) &cursor->m_pressed & 1) {
				pressed = 1;
			}
			GetMouseActiveOption(m_hover, cursor);
			if (m_hover != -1) {
				cursor->SetCursorActive(1);
			}
			sPoint2 pos;
			cursor->GetCursorPosition(*((sVec2*) &pos));
			if (FUN_inline_AbsBits(m_mouse.m_x - pos.m_x) > 0.0001f || FUN_inline_AbsBits(m_mouse.m_y - pos.m_y) > 0.0001f) {
				if (m_hover != -1) {
					sel = m_hover;
				}
				m_mouse.m_x = pos.m_x;
				m_mouse.m_y = pos.m_y;
			}
			if (pressed && m_hover != -1) {
				sel = m_hover;
			}
		}
		if (sel < 0) {
			if (m_wrap == 0) {
				sel = 0;
			}
			else {
				sel = rows - 1;
			}
		}
		else if (sel >= rows) {
			if (m_wrap != 0) {
				sel = 0;
			}
			else {
				sel = rows - 1;
			}
		}
		if ((p_input.m_pressed & 1) != 0 || (pressed && m_hover == sel)) {
			SetControlsActive(0);
			result = 2;
			p_out = 0;
		}
		else if ((p_input.m_pressed & 0x202) != 0) {
			SetControlsActive(0);
			sel = -1;
			p_out = 1;
		}
	}
	if (sel != m_selected) {
		m_selected = sel;
		if (sel != -1) {
			p_out = 3;
		}
		SetTrackStrings();
		return result;
	}
	if (m_active != 0) {
		return result;
	}
	SetTrackStrings();
	return result;
}

// FUNCTION: LEGORACERS2 0x416fe0
void cLeagueTracks::SetControlsActive(int p_active)
{
	m_active = p_active;
	if (p_active) {
		m_selected = 0;
		SetTrackStrings();
		m_controlsActive = 1;
	}
}

// Writes a space and two digits.
inline char* FUN_inline_FormatNumber(char* p_text, int p_number)
{
	p_text[0] = ' ';
	p_text[3] = 0;
	p_text[1] = (char) ((p_number / 10) % 10) + '0';
	p_text[2] = (char) (p_number % 10) + '0';
	return p_text;
}

// FUNCTION: LEGORACERS2 0x417010
void cLeagueTracks::SetTrackStrings()
{
	int rows = gpRaceData->m_numLeagueRaces;
	float halfName = m_unk0xb4 * 0.5f;
	sPoint2 left = m_pos;
	left.m_x = left.m_x - halfName;
	sPoint2 right = left;
	int selected = m_selected;
	right.m_x = m_unk0xb0 * 0.5f + right.m_x;
	if (m_active == 0) {
		selected = -1;
	}
	for (int i = 0; i < 10; i++) {
		cTextString* label = m_labels[i];
		cTextString* value = m_values[i];
		if (i >= rows) {
			label->SetText((unsigned char*) "-------", 1, 0);
			value->SetText(-1, 0, 0);
		}
		else {
			int id = gpRaceData->m_leagueTrackIDs[i] - 1;
			switch (gpRaceData->m_leagueWorldIDs[i]) {
			case 0:
				id += 0x92;
				break;
			case 1:
				id += 0x8d;
				break;
			case 2:
				id += 0x97;
				break;
			case 3:
				id += 0x9c;
				break;
			case 4:
				id += 0xa1;
				break;
			default:
				id = -1;
			}
			label->SetText(id, 1, 0);
			char text[4];
			int number = gpRaceData->m_leagueNumLaps[i];
			value->SetText((unsigned char*) FUN_inline_FormatNumber(text, number), 4, 0);
		}
		label->SetScale(g_menuTextScale);
		value->SetScale(g_menuTextScale);
		label->SetPosition(*((sVec2*) &left), -1);
		left.m_y = g_menuRowStep + left.m_y;
		value->SetPosition(*((sVec2*) &right), -1);
		right.m_y = left.m_y;
		HighlightString(i, i == selected);
	}
}

// FUNCTION: LEGORACERS2 0x417230
void cLeagueTracks::HighlightString(int p_row, int p_selected)
{
	cTextString* label = m_labels[p_row];
	cTextString* value = m_values[p_row];
	sMenuColor color;
	int pulse = 0;
	if (p_selected) {
		color.m_all = *(unsigned int*) &NiceRedColour;
		pulse = 1;
	}
	else if (p_row >= gpRaceData->m_numLeagueRaces) {
		sMenuColor grey;
		grey.m_b = 0xff;
		grey.m_a = 0xc8;
		grey.m_r = grey.m_g = grey.m_b;
		color = grey;
	}
	else {
		color.m_all = 0xffffffff;
	}
	label->SetColour(*(const cBGRA*) &color.m_all);
	value->SetColour(*(const cBGRA*) &color.m_all);
	if (pulse) {
		label->m_desc.m_flags |= 0x40;
		value->m_desc.m_flags |= 0x40;
	}
	else {
		label->m_desc.m_flags &= ~0x40;
		value->m_desc.m_flags &= ~0x40;
	}
}

// FUNCTION: LEGORACERS2 0x417300
void cLeagueTracks::SetClipWindow(const sVec2& p_min, const sVec2& p_max)
{
	cMenuBase::SetClipWindow(p_min, p_max);
	for (int i = 0; i < 10; i++) {
		if (m_labels[i]) {
			m_labels[i]->SetClipWindow(p_min, p_max);
		}
		if (m_values[i]) {
			m_values[i]->SetClipWindow(p_min, p_max);
		}
	}
}

// FUNCTION: LEGORACERS2 0x417350
void cLeagueTracks::FindMenuItemBounds()
{
	*(sVec2*) &m_boundsMin = sVec2(1.0f, 1.0f);
	*(sVec2*) &m_boundsMax = sVec2(0.0f, 0.0f);
	for (int i = 0; i < 10; i++) {
		if (m_labels[i]->m_text[0] != 0) {
			sPoint2 min;
			sPoint2 max;
			m_labels[i]->GetStringBounds(*((sVec2*) &min), *((sVec2*) &max));
			if (min.m_y < m_boundsMin.m_y) {
				m_boundsMin.m_y = min.m_y;
			}
			if (max.m_y > m_boundsMax.m_y) {
				m_boundsMax.m_y = max.m_y;
			}
		}
	}
	float half = (m_unk0xb4 + m_unk0xb0) * 0.5f;
	m_boundsMin.m_x = m_pos.m_x - half;
	m_boundsMax.m_x = m_pos.m_x + half;
}

// FUNCTION: LEGORACERS2 0x417410
void cLeagueTracks::GetMouseActiveOption(int& p_row, const cMouseControl* p_cursor)
{
	p_row = -1;
	for (int i = 0; i < 10; i++) {
		if (p_cursor->IsCursorWithinStringBounds(m_labels[i])) {
			p_row = i;
			return;
		}
	}
}

// FUNCTION: LEGORACERS2 0x417450
void cLeagueTracks::SetNewPosition(const sVec2& p_pos)
{
	if (FUN_inline_AbsBits(m_pos.m_x - p_pos.m_x) <= 0.0001f && FUN_inline_AbsBits(m_pos.m_y - p_pos.m_y) <= 0.0001f) {
		return;
	}
	float halfValue = m_unk0xb4 * 0.5f;
	m_pos = *(sPoint2*) &p_pos;
	sPoint2 left = *(sPoint2*) &p_pos;
	sPoint2 right = *(sPoint2*) &p_pos;
	left.m_x = left.m_x - halfValue;
	right.m_x = m_unk0xb0 * 0.5f + right.m_x;
	for (int i = 0; i < 10; i++) {
		m_labels[i]->SetPosition(*((sVec2*) &left), -1);
		m_values[i]->SetPosition(*((sVec2*) &right), -1);
		left.m_y = g_menuRowStep + left.m_y;
		right.m_y = left.m_y;
	}
	SetTrackStrings();
	FindMenuItemBounds();
}

// FUNCTION: LEGORACERS2 0x479030 FOLDED
void cLeagueTracks::ShutDown()
{
}
