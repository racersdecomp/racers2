#include "menulist.h"
#include "frontend.h"

#include "maths.h"
#include "overlay.h"

// 0x416b00 (jmp thunk) / 0x416b10: dynamic initialiser of this unit's g_twoPi (0x56... from
// maths.h). Not annotated.

// The width template (" 99") measured to size the value column.
extern char g_menuWidthText[];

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

// FUNCTION: LEGORACERS2 0x416b80
void cLeagueTracks::VTable0x04(cFont* p_font)
{
	m_font = p_font;
}

// FUNCTION: LEGORACERS2 0x416b90
void cLeagueTracks::FUN_00416b90(int p_a, sVec2* p_pos, int p_b)
{
	FUN_00419740();
	m_id = p_a;
	m_wrap = p_b;
	m_selected = -1;
	m_pos = *(sPoint2*) p_pos;
	int i;
	sTextDescPod desc;
	desc.m_font = m_font;
	m_title = g_overlayManager.FUN_004b3470((sOverlayTextDesc*) &desc, -1);
	m_unk0xb0 = 0;
	m_unk0xb4 = 0;
	if (m_title) {
		m_unk0xb0 = g_unk0x5544a8->FUN_00423100(-1, m_title);
		m_unk0xb0 = m_unk0xb0 * g_menuTextScale;
		m_title->FUN_004b3b70(g_menuWidthText, 4, 0);
		m_unk0xb4 = m_title->m_width;
		m_unk0xb4 = m_unk0xb4 * g_menuTextScale;
		m_title->FUN_004b3920();
	}
	desc.m_layer = 9;
	for (i = 0; i < 10; i++) {
		m_labels[i] = g_overlayManager.FUN_004b3470((sOverlayTextDesc*) &desc, -1);
		m_values[i] = g_overlayManager.FUN_004b3470((sOverlayTextDesc*) &desc, -1);
	}
	float halfName = m_unk0xb4 * 0.5f;
	sPoint2 left = *(sPoint2*) p_pos;
	left.m_x = left.m_x - halfName;
	sPoint2 right = left;
	right.m_x = m_unk0xb0 * 0.5f + right.m_x;
	for (i = 0; i < 10; i++) {
		m_labels[i]->FUN_004b3d40((sVec2*) &left, -1);
		m_values[i]->FUN_004b3d40((sVec2*) &right, -1);
		left.m_y = g_menuRowStep + left.m_y;
		right.m_y = left.m_y;
	}
	FUN_00417010();
	cMouseControl* cursor = g_unk0x554470->m_cursor;
	if (cursor && cursor->m_enabled) {
		cursor->FUN_00424130((sVec2*) &m_mouse);
		FUN_00417410(&m_hover, cursor);
	}
	VTable0x00();
}

// FUNCTION: LEGORACERS2 0x416da0
void cLeagueTracks::VTable0x0c()
{
	for (int i = 9; i >= 0; i--) {
		if (m_values[i]) {
			m_values[i]->FUN_004b3920();
			m_values[i] = 0;
		}
		if (m_labels[i]) {
			m_labels[i]->FUN_004b3920();
			m_labels[i] = 0;
		}
	}
	cMenuBase::VTable0x0c();
}

// FUNCTION: LEGORACERS2 0x416df0
int cLeagueTracks::VTable0x10(int* p_out, sMenuInput* p_input)
{
	*p_out = -1;
	int active = m_active;
	int pressed;
	int result;
	result = 0;
	if (m_unk0x58 != 0) {
		if (p_input->m_pressed == 0) {
			m_unk0x58 = 0;
		}
		else {
			active = 0;
		}
	}
	int sel = m_selected;
	if (active != 0) {
		int rows = gpRaceData->m_unk0x1a6c;
		if (p_input->m_stickPressed & 4) {
			sel = sel - 1;
		}
		else if (p_input->m_stickPressed & 8) {
			sel = sel + 1;
		}
		pressed = 0;
		cMouseControl* cursor = g_unk0x554470->m_cursor;
		if (cursor && cursor->m_enabled) {
			if (*(unsigned char*) &cursor->m_pressed & 1) {
				pressed = 1;
			}
			FUN_00417410(&m_hover, cursor);
			if (m_hover != -1) {
				cursor->FUN_00424160(1);
			}
			sPoint2 pos;
			cursor->FUN_00424130((sVec2*) &pos);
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
		if ((p_input->m_pressed & 1) != 0 || (pressed && m_hover == sel)) {
			FUN_00416fe0(0);
			result = 2;
			*p_out = 0;
		}
		else if ((p_input->m_pressed & 0x202) != 0) {
			FUN_00416fe0(0);
			sel = -1;
			*p_out = 1;
		}
	}
	if (sel != m_selected) {
		m_selected = sel;
		if (sel != -1) {
			*p_out = 3;
		}
		FUN_00417010();
		return result;
	}
	if (m_active != 0) {
		return result;
	}
	FUN_00417010();
	return result;
}

// FUNCTION: LEGORACERS2 0x416fe0
void cLeagueTracks::FUN_00416fe0(int p_active)
{
	m_active = p_active;
	if (p_active) {
		m_selected = 0;
		FUN_00417010();
		m_unk0x58 = 1;
	}
}

// Writes a space and two digits.
inline const char* FUN_inline_FormatNumber(char* p_text, int p_number)
{
	p_text[0] = ' ';
	p_text[3] = 0;
	p_text[1] = (char) ((p_number / 10) % 10) + '0';
	p_text[2] = (char) (p_number % 10) + '0';
	return p_text;
}

// FUNCTION: LEGORACERS2 0x417010
void cLeagueTracks::FUN_00417010()
{
	int rows = gpRaceData->m_unk0x1a6c;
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
			label->FUN_004b3b70("-------", 1, 0);
			value->FUN_004b3b10(-1, 0, 0);
		}
		else {
			int id = gpRaceData->m_item[i] - 1;
			switch (gpRaceData->m_kind[i]) {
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
			label->FUN_004b3b10(id, 1, 0);
			char text[4];
			int number = gpRaceData->m_value[i];
			value->FUN_004b3b70(FUN_inline_FormatNumber(text, number), 4, 0);
		}
		label->FUN_004b3e50(g_menuTextScale);
		value->FUN_004b3e50(g_menuTextScale);
		label->FUN_004b3d40((sVec2*) &left, -1);
		left.m_y = g_menuRowStep + left.m_y;
		value->FUN_004b3d40((sVec2*) &right, -1);
		right.m_y = left.m_y;
		FUN_00417230(i, i == selected);
	}
}

// FUNCTION: LEGORACERS2 0x417230
void cLeagueTracks::FUN_00417230(int p_row, int p_selected)
{
	cTextString* label = m_labels[p_row];
	cTextString* value = m_values[p_row];
	sMenuColor color;
	int pulse = 0;
	if (p_selected) {
		color.m_all = *(unsigned int*) &NiceRedColour;
		pulse = 1;
	}
	else if (p_row >= gpRaceData->m_unk0x1a6c) {
		sMenuColor grey;
		grey.m_b = 0xff;
		grey.m_a = 0xc8;
		grey.m_r = grey.m_g = grey.m_b;
		color = grey;
	}
	else {
		color.m_all = 0xffffffff;
	}
	label->FUN_004b3df0(&color.m_all);
	value->FUN_004b3df0(&color.m_all);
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
void cLeagueTracks::VTable0x14(const sVec2* p_min, const sVec2* p_max)
{
	cMenuBase::VTable0x14(p_min, p_max);
	for (int i = 0; i < 10; i++) {
		if (m_labels[i]) {
			m_labels[i]->FUN_004b3ee0(p_min, p_max);
		}
		if (m_values[i]) {
			m_values[i]->FUN_004b3ee0(p_min, p_max);
		}
	}
}

// FUNCTION: LEGORACERS2 0x417350
void cLeagueTracks::VTable0x00()
{
	*(sVec2*) &m_boundsMin = sVec2(1.0f, 1.0f);
	*(sVec2*) &m_boundsMax = sVec2(0.0f, 0.0f);
	for (int i = 0; i < 10; i++) {
		if (m_labels[i]->m_text[0] != 0) {
			sPoint2 min;
			sPoint2 max;
			m_labels[i]->FUN_004b3f30((sVec2*) &min, (sVec2*) &max);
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
void cLeagueTracks::FUN_00417410(int* p_row, cMouseControl* p_cursor)
{
	*p_row = -1;
	for (int i = 0; i < 10; i++) {
		if (p_cursor->FUN_004241a0(m_labels[i])) {
			*p_row = i;
			return;
		}
	}
}

// FUNCTION: LEGORACERS2 0x417450
void cLeagueTracks::FUN_00417450(const sVec2* p_pos)
{
	if (FUN_inline_AbsBits(m_pos.m_x - p_pos->m_x) <= 0.0001f && FUN_inline_AbsBits(m_pos.m_y - p_pos->m_y) <= 0.0001f) {
		return;
	}
	float halfValue = m_unk0xb4 * 0.5f;
	m_pos = *(sPoint2*) p_pos;
	sPoint2 left = *(sPoint2*) p_pos;
	sPoint2 right = *(sPoint2*) p_pos;
	left.m_x = left.m_x - halfValue;
	right.m_x = m_unk0xb0 * 0.5f + right.m_x;
	for (int i = 0; i < 10; i++) {
		m_labels[i]->FUN_004b3d40((sVec2*) &left, -1);
		m_values[i]->FUN_004b3d40((sVec2*) &right, -1);
		left.m_y = g_menuRowStep + left.m_y;
		right.m_y = left.m_y;
	}
	FUN_00417010();
	VTable0x00();
}
