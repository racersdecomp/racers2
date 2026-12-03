#include "speedconv.h"
#include "menuitems.h"
#include "frontend.h"

#include "gameview.h"
#include "hudwidget.h"

#include "maths.h"
#include "name.h"
#include "soundmanager.h"

#include <math.h>

#include <stdio.h>

// Compilation unit 0x4196d0 - 0x41c000: menu widgets. It starts with the maths.h 2 pi initialiser
// (0x4196d0 / 0x4196e0) and holds four more compiler-generated initialisers for the vector tables
// below (0x419b70 / 0x419b80, 0x419be0 / 0x419bf0, 0x419c50 / 0x419c60, 0x41a2c0 / 0x41a2d0).
// Not annotated.

static inline void SetPoint(sPoint2* p_p, sVec2 p_v)
{
	p_p->m_x = p_v.m_x;
	p_p->m_y = p_v.m_y;
}

static inline float AbsF(float p_x)
{
	unsigned int bits = *(unsigned int*) &p_x & 0x7fffffff;
	return *(float*) &bits;
}

// FUNCTION: LEGORACERS2 0x4196f0
cMenuItem::cMenuItem(int p_id)
	: m_active(0), m_id(p_id), m_wrap(0), m_unk0x1c(0), m_unk0x20(0), m_unk0x24(0)
{
	m_brackets[0] = 0;
	m_brackets[1] = 0;
}

// 0x419720 cMenuItem::VTable0x04 is in-class (menuitems.h).

// FUNCTION: LEGORACERS2 0x419730
cMenuItem::~cMenuItem()
{
}

// FUNCTION: LEGORACERS2 0x419740
void cMenuItem::FUN_00419740()
{
	m_active = 1;
	m_unk0x1c = 0;
	m_unk0x20 = 0;
	m_unk0x24 = 0;
}

// FUNCTION: LEGORACERS2 0x419760
void cMenuItem::End()
{
	m_id = -1;
	m_active = 0;
	m_unk0x1c = 0;
	m_unk0x20 = 0;
	m_unk0x24 = 0;
}

// Sprite description as 0x419780 builds it: the layout of sMenuSpriteDesc, with the scalar fields
// cleared before the rectangles (the original caches the zero from the first integer store on) and a
// float at 0x40 (stored as an immediate). File-local: 0x41a340 builds its description another way.
// SIZE 0x54
struct sMenuBracketDesc {
	sMenuBracketDesc() : m_color(0xffffffff)
	{
		m_unk0x40 = 0.0f;
		m_unk0x44 = 0;
		m_mode = 0;
		m_viewport = 0;
		m_layer = 0;
		m_clip[0] = sVec2(0.0f, 0.0f);
	}

	sPoint2 m_rect[2];       // 0x00
	sPoint2 m_clip[2];       // 0x10
	float m_tileW;           // 0x20
	float m_tileH;           // 0x24
	unsigned int m_color;    // 0x28
	cUnk0x40b840 m_texture;  // 0x2c
	sPoint2 m_uv[2];         // 0x30
	float m_unk0x40;         // 0x40
	int m_unk0x44;           // 0x44
	int m_mode;              // 0x48
	int m_viewport;          // 0x4c
	int m_layer;             // 0x50
};

// GLOBAL: LEGORACERS2 0x530218
extern const float c_bracketScaleY = 19.0f / 384.0f;

// GLOBAL: LEGORACERS2 0x53021c
extern const float c_bracketScaleX = 15.0f / 512.0f;

// FUNCTION: LEGORACERS2 0x419780
void cMenuItem::SetUpArrowOverlays(const sVec2* p_pos, float p_width, int p_layer, float p_scale)
{
	if (p_layer == -1) {
		p_layer = 9;
	}
	p_width = p_width + 0.03f;
	sUnk0x554488* table = g_unk0x554488;

	sMenuBracketDesc desc;
	float scaleX = p_scale;
	float scaleY = p_scale;
	sVec2 size;
	size.m_x = scaleX * c_bracketScaleX;
	size.m_y = scaleY * c_bracketScaleY;
	// match-only: the description constructor stops after the first clip corner (the sibling descriptions
	// set both corners and the rectangle); the original's stores of the second corner, the mode and the
	// rectangle follow the size in statement order (notes/vc6_il_order.md, lever L1).
	desc.m_clip[1] = sVec2(1.0f, 1.0f);
	desc.m_mode = 1;
	desc.m_rect[0] = sVec2(0.0f, 0.0f);
	desc.m_rect[1] = sVec2(0.0f, 0.0f);

	int i = 0;
	do {
		cOverlay* sprite = g_overlayManager.GetOverlay((sOverlaySpriteDesc*) &desc);
		m_brackets[i] = sprite;
		sVec2 pos = *p_pos;
		if (!i) {
			pos.m_x = pos.m_x - p_width;
		}
		else {
			pos.m_x = pos.m_x + p_width;
		}
		sprite->SetPosition(&pos);
		sprite->SetSize(&size);
		*(sSpriteTexEntry*) &sprite->m_desc.m_mat.m_texture = table->m_entries[0xa8 + i];
		sprite->SetLayer(p_layer);
		sprite->SetVisibility(1);
		i++;
	} while (i < 2);
}

// FUNCTION: LEGORACERS2 0x419910
void cMenuItem::RemoveArrowOverlays()
{
	for (int i = 1; i >= 0; i--) {
		if (m_brackets[i]) {
			m_brackets[i]->Free();
			m_brackets[i] = 0;
		}
	}
}

// FUNCTION: LEGORACERS2 0x419940
int cMenuItem::UpdateArrows(sEdgeControlData* p_input, int p_axis)
{
	int i;

	for (i = 0; i < 2; i++) {
		if (!m_brackets[i]) {
			return 0;
		}
	}

	int result = 0;
	unsigned int stick;
	if (p_axis) {
		stick = p_input->EdgeAxesBits;
	}
	else {
		stick = p_input->AxesBits;
	}

	if (stick & 3) {
		result = ((stick & 1) ? -2 : 0) + 1;
	}
	else {
		cMouseControl* cursor = g_unk0x554470->m_cursor;
		if (cursor && cursor->m_enabled) {
			int hit = 0;
			int dir = -1;
			cOverlay** bracket = m_brackets;
			do {
				if (cursor->IsCursorWithinOverlayBounds(*bracket)) {
					hit = dir;
				}
				dir += 2;
				bracket++;
			} while (dir < 3);

			if (hit) {
				cursor->SetCursorActive(1);
				unsigned int buttons;
				if (p_axis) {
					buttons = cursor->m_pressed;
				}
				else {
					buttons = cursor->m_buttons;
				}

				if (buttons & 1) {
					result = hit;
				}
			}
		}

	}

	return result;
}

// FUNCTION: LEGORACERS2 0x419a00
void cMenuItem::SetClipWindow(const sVec2* p_min, const sVec2* p_max)
{
	for (int i = 0; i < 2; i++) {
		if (m_brackets[i]) {
			m_brackets[i]->SetClipWindow(p_min, p_max);
		}
	}
}

// FUNCTION: LEGORACERS2 0x419a30
void cMenuItem::FindMenuItemBounds()
{
	sPoint2 max;
	m_boundsMin = sVec2(1.0f, 1.0f);
	m_boundsMax = sVec2(0.0f, 0.0f);
	m_unk0x38 = sVec2(1.0f, 1.0f);
	m_unk0x40 = sVec2(0.0f, 0.0f);

	cOverlay** bracket = m_brackets;
	for (int i = 0; i < 2; i++, bracket++) {
		cOverlay* sprite = *bracket;
		if (sprite) {
			sPoint2 pos;
			pos = sprite->m_desc.m_rect[0];
			sPoint2 size;
			sprite->GetSize((sVec2*) &size);
			max = pos;
			max += size;
			if (pos.m_x < m_boundsMin.m_x) {
				m_boundsMin.m_x = pos.m_x;
			}
			if (pos.m_y < m_boundsMin.m_y) {
				m_boundsMin.m_y = pos.m_y;
			}
			if (max.m_x > m_boundsMax.m_x) {
				m_boundsMax.m_x = max.m_x;
			}
			if (max.m_y > m_boundsMax.m_y) {
				m_boundsMax.m_y = max.m_y;
			}
		}
	}
}

// GLOBAL: LEGORACERS2 0x5611e8
sVec2 g_volumeOffsets[4] = {
	sVec2(0.0f, 0.0f),
	sVec2(0.0f, -25.0f / 384.0f),
	sVec2(-0.08594f, -0.1149f),
	sVec2(0.08594f, -0.1149f),
};

// GLOBAL: LEGORACERS2 0x561218
sVec2 g_volumeSizes[4] = {
	sVec2(1.0f / 4.0f, 1.0f / 3.0f),
	sVec2(1.0f / 32.0f, 1.0f / 24.0f),
	sVec2(1.0f / 16.0f, 1.0f / 12.0f),
	sVec2(1.0f / 16.0f, 1.0f / 12.0f),
};

// GLOBAL: LEGORACERS2 0x5611e0
sVec2 g_volumeTextOffset(0.0f, 0.127f);

// FUNCTION: LEGORACERS2 0x419c80
cDial::cDial() : cMenuItem(-1)
{
	m_value = 0;
	m_step = 0;
	m_text = 0;
	m_sprites[0] = 0;
	m_sprites[1] = 0;
	m_sprites[2] = 0;
	m_sprites[3] = 0;
}

// GLOBAL: LEGORACERS2 0x53023c
const float c_volumeDefaultStep = 1.0f / 31.0f;

// GLOBAL: LEGORACERS2 0x530238
const float c_volumeBracketY = 0.145f;

// Inline accessors for 0x419cb0: the original had these inline call sites after the sprite
// description, which leaves the description's inlined constructor too little nested budget for its
// m_clip / m_uv arrays (vector constructor iterator calls, rules I2 / I7).
static inline cOverlay*& VolSpriteRef(cOverlay** p_sprites, int p_index)
{
	return p_sprites[p_index];
}

static inline float VolWidth(cTextString* p_text)
{
	return p_text->m_width;
}

static inline cOverlay* VolSprite(cOverlay** p_sprites, int p_index)
{
	return p_sprites[p_index];
}

// Creates the volume slider: the label, the four sprites of the bar (bar, knob and the end markers)
// and the brackets.
// FUNCTION: LEGORACERS2 0x419cb0
void cDial::Begin(int p_id, const sVec2* p_pos, float p_value, int p_flags, float p_step)
{
	FUN_00419740();
	if (p_step <= 0.0f) {
		p_step = c_volumeDefaultStep;
	}
	m_id = p_id;
	m_value = p_value;
	m_step = p_step;
	m_flags = p_flags;
	*(sVec2*) &m_x = *p_pos;
	float half = g_volumeSizes[0].m_y * 0.5f;
	m_y = half + m_y;

	sMenuTextDesc textDesc;
	textDesc.m_color = 0xffffffff;
	textDesc.m_flags = 0;
	textDesc.m_scale = 1.0f;
	textDesc.m_speed = 0;
	textDesc.m_viewport = 0;
	textDesc.m_clip[0] = sVec2(0.0f, 0.0f);
	textDesc.m_clip[1] = sVec2(1.0f, 1.0f);
	textDesc.m_font = m_font;
	textDesc.m_layer = 9;
	m_text = g_overlayManager.GetTextString((sOverlayTextDesc*) &textDesc, -1);
	m_text->FUN_004b3b10(0x1a, 1, 0);
	sVec2 textPos = *(sVec2*) &m_x;
	textPos += g_volumeTextOffset;
	m_text->SetPosition(&textPos, -1);

	sOverlaySpriteDesc desc;
	desc.m_layer = 9;
	desc.m_mode = 1;
	sUnk0x554488* table = g_unk0x554488;
	int i = 0;
	do {
		VolSpriteRef(m_sprites, i) = g_overlayManager.GetOverlay((sOverlaySpriteDesc*) &desc);
		sVec2 pos = *(sVec2*) &m_x;
		pos += g_volumeOffsets[i];
		VolSprite(m_sprites, i)->SetPosition(&pos);
		VolSprite(m_sprites, i)->SetSize(&g_volumeSizes[i]);
		*(sSpriteTexEntry*) &VolSprite(m_sprites, i)->m_desc.m_mat.m_texture = table->m_entries[0xa4 + i];
		VolSprite(m_sprites, i)->SetVisibility(1);
		i++;
	} while (i < 4);
	VolSprite(m_sprites, 1)->SetLayer(10);
	SetDotPosition();
	sVec2 bracketPos = *(sVec2*) &m_x;
	bracketPos.m_y += c_volumeBracketY;
	SetUpArrowOverlays(&bracketPos, VolWidth(m_text) * 0.5f, -1, 1.0f);
	FindMenuItemBounds();
}

// FUNCTION: LEGORACERS2 0x419fa0
void cDial::End()
{
	RemoveArrowOverlays();
	if (m_text) {
		m_text->Free();
		m_text = 0;
	}
	cOverlay** sprite = m_sprites;
	int i = 4;
	do {
		if (*sprite) {
			(*sprite)->Free();
			*sprite = 0;
		}
		sprite++;
		i--;
	} while (i);
	cMenuItem::End();
}

// FUNCTION: LEGORACERS2 0x419ff0
int cDial::Update(int* p_changed, sEdgeControlData* p_input)
{
	*p_changed = -1;
	float old = m_value;
	int dir = UpdateArrows(p_input, 0);
	if (dir) {
		m_value = (float) dir * m_step + m_value;
	}
	if (m_value < 0.0f) {
		m_value = 0.0f;
	}
	else if (m_value > 1.0f) {
		m_value = 1.0f;
	}
	if (m_value != old) {
		SetDotPosition();
		if (m_flags & 1) {
			cMenuSound* sound = (cMenuSound*) FUN_004af2f0(1);
			sound->VTable0x68(m_value, m_value);
		}
		if (m_flags & 2) {
			cMenuSound* sound = (cMenuSound*) FUN_004af2f0(1);
			sound->VTable0x20(m_value, m_value);
		}
		*p_changed = 3;
	}
	return 0;
}

// GLOBAL: LEGORACERS2 0x5301e8
const float c_volumeAngleStart = 0.7854f;

// GLOBAL: LEGORACERS2 0x5301ec
const float c_volumeAngleEnd = -0.7854f;

// FUNCTION: LEGORACERS2 0x41a0c0
void cDial::SetDotPosition()
{
	sPoint2 pos;
	pos.m_x = (float) sin((c_volumeAngleEnd - c_volumeAngleStart) * m_value + c_volumeAngleStart) * g_volumeOffsets[1].m_y * 0.75f;
	pos.m_y = (float) cos((c_volumeAngleEnd - c_volumeAngleStart) * m_value + c_volumeAngleStart) * g_volumeOffsets[1].m_y;
	pos.m_x += m_x;
	pos.m_y += m_y;
	m_sprites[1]->SetPosition((sVec2*) &pos);
}

// FUNCTION: LEGORACERS2 0x41a120
void cDial::SetClipWindow(const sVec2* p_min, const sVec2* p_max)
{
	cMenuItem::SetClipWindow(p_min, p_max);
	if (m_text) {
		m_text->SetClipWindow(p_min, p_max);
	}
	cOverlay** sprite = m_sprites;
	int i = 4;
	do {
		if (*sprite) {
			(*sprite)->SetClipWindow(p_min, p_max);
		}
		sprite++;
		i--;
	} while (i);
}

// FUNCTION: LEGORACERS2 0x41a170
void cDial::FindMenuItemBounds()
{
	cMenuItem::FindMenuItemBounds();
	cTextString* text = m_text;
	sPoint2 pos;
	pos = *(sPoint2*) &text->m_desc.m_x;
	sPoint2 max;
	max = pos;
	sPoint2 size;
	size.m_x = text->m_width;
	max.m_x += size.m_x;
	size.m_y = text->GetStringHeight();
	max.m_y += size.m_y;
	if (pos.m_x < m_boundsMin.m_x) {
		m_boundsMin.m_x = pos.m_x;
	}
	if (pos.m_y < m_boundsMin.m_y) {
		m_boundsMin.m_y = pos.m_y;
	}
	if (max.m_x > m_boundsMax.m_x) {
		m_boundsMax.m_x = max.m_x;
	}
	if (max.m_y > m_boundsMax.m_y) {
		m_boundsMax.m_y = max.m_y;
	}

	cOverlay** sprite = m_sprites;
	for (int i = 4; i != 0; i--, sprite++) {
		sPoint2 pos;
		pos = (*sprite)->m_desc.m_rect[0];
		sPoint2 size;
		(*sprite)->GetSize((sVec2*) &size);
		sPoint2 max;
		max = pos;
		max += size;
		if (pos.m_x < m_boundsMin.m_x) {
			m_boundsMin.m_x = pos.m_x;
		}
		if (pos.m_y < m_boundsMin.m_y) {
			m_boundsMin.m_y = pos.m_y;
		}
		if (max.m_x > m_boundsMax.m_x) {
			m_boundsMax.m_x = max.m_x;
		}
		if (max.m_y > m_boundsMax.m_y) {
			m_boundsMax.m_y = max.m_y;
		}
	}
}

// GLOBAL: LEGORACERS2 0x561208
sVec2 SliderSize(1.0f / 32.0f, 1.0f / 24.0f);

// FUNCTION: LEGORACERS2 0x41a2f0
cSlider::cSlider() : cMenuItem(-1), m_pos(0.0f, 0.0f), m_width(0), m_value(0), m_step(0), m_shown(0), m_dragging(0), m_labels(0)
{
	for (int i = 0; i < 3; i++) {
		m_texts[i] = 0;
	}
	for (int j = 0; j < 4; j++) {
		m_sprites[j] = 0;
	}
}

// GLOBAL: LEGORACERS2 0x5301f0
const float c_sliderEndWidth = 0.009765625f; // width of a track end piece

// GLOBAL: LEGORACERS2 0x5301f4
const float c_sliderLabelScale = 0.35f;

// GLOBAL: LEGORACERS2 0x5301f8
const float c_sliderLabelOffset = 0.0f;

// GLOBAL: LEGORACERS2 0x5301fc
const float c_sliderSpeedDiv = 2.0f;

// Inline accessors for 0x41a340 (as VolSprite for 0x419cb0): the original had these inline call
// sites after the sprite description, leaving its inlined constructor too little nested budget for
// the m_uv array (one vector constructor iterator call, rules I2 / I7).
static inline cOverlay*& SliderSpriteRef(cOverlay** p_sprites, int p_index)
{
	return p_sprites[p_index];
}

static inline cOverlay* SliderSprite(cOverlay** p_sprites, int p_index)
{
	return p_sprites[p_index];
}

/// Creates the slider: the track in three pieces and the thumb (four sprites), the two end texts and
// the label text.
// FUNCTION: LEGORACERS2 0x41a340
void cSlider::Begin(int p_id, const sVec2* p_pos, float p_value, float p_step, const void* p_labels,
	int p_leftText, int p_rightText, float p_width)
{
	FUN_00419740();
	m_id = p_id;
	m_value = p_value;
	m_step = p_step;
	m_width = p_width;
	*(sPoint2*) &m_pos.m_x = *(const sPoint2*) p_pos;
	m_pos.m_x = p_width * 0.5f + m_pos.m_x;
	m_pos.m_y = SliderSize.m_y * 0.5f + m_pos.m_y;
	m_shown = p_value;
	m_speed = (1.0f / c_sliderSpeedDiv) * p_step;
	m_dragging = 0;
	m_labels = (const char*) p_labels;

	sUnk0x554488* table = g_unk0x554488;
	sOverlaySpriteDesc desc;
	desc.m_mode = 1;
	int i;
	for (i = 0; i < 4; i++) {
		SliderSpriteRef(m_sprites, i) = g_overlayManager.GetOverlay(&desc);
		// REAL BUG fixed (L1b): the index was 0xac; the original copies from table + 0xd60 = entry 0xab.
		*(sSpriteTexEntry*) &SliderSprite(m_sprites, i)->m_desc.m_mat.m_texture = table->m_entries[0xab + i];
		SliderSprite(m_sprites, i)->SetLayer((i == 3) + 9);
		SliderSprite(m_sprites, i)->SetVisibility(1);
	}

	SliderSprite(m_sprites, 1)->SetPosition(&m_pos);
	sVec2 pos = m_pos;
	pos.m_x = pos.m_x - (m_width - c_sliderEndWidth) * 0.5f;
	SliderSprite(m_sprites, 0)->SetPosition(&pos);
	pos.m_x = (m_width - c_sliderEndWidth) + pos.m_x;
	SliderSprite(m_sprites, 2)->SetPosition(&pos);
	SliderSprite(m_sprites, 3)->SetPosition(&pos);
	sVec2 size(m_width - (c_sliderEndWidth + c_sliderEndWidth), SliderSize.m_y);
	SliderSprite(m_sprites, 1)->SetSize(&size);
	size.m_x = c_sliderEndWidth;
	SliderSprite(m_sprites, 0)->SetSize(&size);
	SliderSprite(m_sprites, 2)->SetSize(&size);
	SliderSprite(m_sprites, 3)->SetSize(&SliderSize);
	SetSliderPosition();

	sMenuTextDesc textDesc;
	textDesc.m_flags = 0;
	textDesc.m_speed = 0;
	textDesc.m_viewport = 0;
	textDesc.m_clip[0] = sVec2(0.0f, 0.0f);
	textDesc.m_color = 0xffffffff;
	textDesc.m_scale = 1.0f;
	textDesc.m_clip[1] = sVec2(1.0f, 1.0f);
	textDesc.m_font = m_font;
	textDesc.m_layer = 9;
	for (i = 0; i < 3; i++) {
		m_texts[i] = g_overlayManager.GetTextString((sOverlayTextDesc*) &textDesc, -1);
	}
	m_texts[0]->FUN_004b3b10(p_leftText, 0, 0);
	m_texts[0]->SetScale(c_sliderLabelScale);
	sVec2 textPos = m_pos;
	textPos.m_y = textPos.m_y + (SliderSize.m_y * 0.5f + c_sliderLabelOffset);
	textPos.m_x = textPos.m_x - m_width * 0.5f;
	m_texts[0]->SetPosition(&textPos, -1);
	m_texts[1]->FUN_004b3b10(p_rightText, 2, 0);
	m_texts[1]->SetScale(c_sliderLabelScale);
	textPos.m_x = textPos.m_x + m_width;
	m_texts[1]->SetPosition(&textPos, -1);
	SetMessageText();
	sVec2 center = m_pos;
	float half = m_width * 0.5f; // match-only (plausible): the original stores the copy before the half-width push
	float halfWidth = half; // match-only (deep11, ilsolve E13 copy): one more x87 value pseudo before the push
	SetUpArrowOverlays(&center, halfWidth, -1, 1.0f);
	FindMenuItemBounds();
}

// FUNCTION: LEGORACERS2 0x41a760
void cSlider::End()
{
	RemoveArrowOverlays();
	cTextString** text = &m_texts[2];
	int i = 3;
	do {
		if (*text) {
			(*text)->Free();
			*text = 0;
		}
		text--;
		i--;
	} while (i);
	cOverlay** sprite = &m_sprites[3];
	i = 4;
	do {
		if (*sprite) {
			(*sprite)->Free();
			*sprite = 0;
		}
		sprite--;
		i--;
	} while (i);
	cMenuItem::End();
}

// FUNCTION: LEGORACERS2 0x41a7c0
void cSlider::SetSliderPosition()
{
	sPoint2 pos;
	pos = *(sPoint2*) &m_pos.m_x;
	pos.m_x += (m_shown - 0.5f) * (m_width - SliderSize.m_x);
	m_sprites[3]->SetPosition((sVec2*) &pos);
}

// FUNCTION: LEGORACERS2 0x41a810
int cSlider::Update(int* p_changed, sEdgeControlData* p_input)
{
	*p_changed = -1;
	float value = m_value;
	cMouseControl* cursor = g_unk0x554470->m_cursor;
	if (cursor && cursor->m_enabled) {
		int any = 0;
		int hits[4];
		for (int i = 0; i < 4; i++) {
			if (cursor->IsCursorWithinOverlayBounds(m_sprites[i])) {
				hits[i] = 1;
				any = 1;
			}
			else {
				hits[i] = 0;
			}
		}
		if (any) {
			cursor->SetCursorActive(1);
		}
		if (m_dragging) {
			cursor->SetCursorActive(1);
			float pos = FindMouseSliderVal();
			if (cursor->m_buttons & 1) {
				value = pos;
			}
			else {
				FindNearestNotchValue(pos, &value);
				m_dragging = 0;
			}
		}
		else if (any && (cursor->m_pressed & 1)) {
			float pos = FindMouseSliderVal();
			if (hits[3]) {
				m_dragging = 1;
				value = pos;
			}
			else {
				FindNearestNotchValue(pos, &value);
			}
		}
	}
	if (!m_dragging) {
		int dir = UpdateArrows(p_input, 1);
		if (dir) {
			value = (float) dir * m_step + value;
		}
	}
	if (value < 0.0f) {
		value = 0.0f;
	}
	else if (value > 1.0f) {
		value = 1.0f;
	}
	if (value != m_value) {
		m_value = value;
		if (!m_dragging) {
			*p_changed = 3;
		}
		SetMessageText();
	}
	if (m_shown != m_value) {
		if (m_dragging) {
			m_shown = m_value;
			SetSliderPosition();
			return 0;
		}
		float diff = m_value - m_shown;
		if (fabs(diff) <= m_speed) {
			m_shown = m_value;
			SetSliderPosition();
			return 0;
		}
		if (diff >= 0.0f) {
			// match-only: a later-numbered copy of m_speed loads first (FX-N1) and stops the m_shown hoist (CSE-4)
			float speed = m_speed;
			diff = speed + m_shown;
		}
		else {
			diff = m_shown - m_speed;
		}
		m_shown = diff;
		SetSliderPosition();
	}
	return 0;
}

// FUNCTION: LEGORACERS2 0x41aa50
void cSlider::SetClipWindow(const sVec2* p_min, const sVec2* p_max)
{
	cMenuItem::SetClipWindow(p_min, p_max);
	cTextString** text = m_texts;
	int i = 3;
	do {
		if (*text) {
			(*text)->SetClipWindow(p_min, p_max);
		}
		text++;
		i--;
	} while (i);
	cOverlay** sprite = m_sprites;
	i = 4;
	do {
		if (*sprite) {
			(*sprite)->SetClipWindow(p_min, p_max);
		}
		sprite++;
		i--;
	} while (i);
}

// FUNCTION: LEGORACERS2 0x41aab0
void cSlider::FindMenuItemBounds()
{
	cMenuItem::FindMenuItemBounds();
	int i = 0;
	cTextString** item = m_texts;
	do {
		sPoint2 min;
		sPoint2 max;
		if (i < 3) {
			if ((*item)->m_text[0] != 0) {
				(*item)->GetStringBounds((sVec2*) &min, (sVec2*) &max);
				goto bounds;
			}
		}
		else {
			((cOverlay*) *item)->GetOverlayBounds((sVec2*) &min, (sVec2*) &max);
bounds:
			if (min.m_x < m_boundsMin.m_x) {
				m_boundsMin.m_x = min.m_x;
			}
			if (min.m_y < m_boundsMin.m_y) {
				m_boundsMin.m_y = min.m_y;
			}
			if (max.m_x > m_boundsMax.m_x) {
				m_boundsMax.m_x = max.m_x;
			}
			if (max.m_y > m_boundsMax.m_y) {
				m_boundsMax.m_y = max.m_y;
			}
		}
		i++;
		item++;
	} while (i < 7);
}

// FUNCTION: LEGORACERS2 0x41ab60
float cSlider::FindMouseSliderVal()
{
	sPoint2 mouse;
	g_unk0x554470->m_cursor->GetCursorPosition((sVec2*) &mouse);
	float width = m_width - SliderSize.m_x;
	float left = m_pos.m_x - 0.5f * width;
	float right = left + width;
	if (mouse.m_x <= left) {
		return 0.0f;
	}
	if (mouse.m_x >= right) {
		return 1.0f;
	}
	return (mouse.m_x - left) / (right - left);
}

// 1.001f at 0x530258 is a linker-folded literal shared with objectlist.cpp (G92): written as a literal.

// FUNCTION: LEGORACERS2 0x41abf0
int cSlider::FindNearestNotchValue(float p_value, float* p_out)
{
	float notch = 0.0f;
	int i = 0;
	int best = 0;
	*p_out = 0.0f;
	float bestDist = 1000.0f;
	do {
		float dist = (float) fabs(notch - p_value);
		if (dist < bestDist) {
			*p_out = notch;
			best = i;
			bestDist = dist;
		}
		notch += m_step;
		i++;
	} while (notch <= 1.001f);
	return best;
}


// FUNCTION: LEGORACERS2 0x41ac50
void cSlider::SetMessageText()
{
	if (m_labels) {
		float unused;
		int index = FindNearestNotchValue(m_value, &unused);
		m_texts[2]->FUN_004b3b70(m_labels + index * 0x18, 1, 0);
		m_texts[2]->SetScale(c_sliderLabelScale);
		sPoint2 pos;
		pos = *(sPoint2*) &m_pos.m_x;
		pos.m_y += SliderSize.m_y * 0.5f + c_sliderLabelOffset;
		m_texts[2]->SetPosition((sVec2*) &pos, -1);
	}
}

// FUNCTION: LEGORACERS2 0x41acd0
void cOnOff::Begin(int p_id, const sVec2* p_pos, int p_state, int p_noCentre, int p_wrap)
{
	FUN_00419740();
	m_id = p_id;
	m_wrap = p_wrap;

	m_state = p_state;
	int label = p_state == 0;

	sMenuTextDesc desc;
	desc.m_color = 0xffffffff;
	desc.m_flags = 0;
	desc.m_scale = 1.0f;
	desc.m_speed = 0;
	desc.m_viewport = 0;
	desc.m_clip[0] = sVec2(0.0f, 0.0f);
	desc.m_clip[1] = sVec2(1.0f, 1.0f);
	desc.m_font = m_font;
	desc.m_layer = 9;
	m_text = g_overlayManager.GetTextString((sOverlayTextDesc*) &desc, -1);
	m_text->SetPosition(p_pos, -1);
	m_text->FUN_004b3b10(label, 1, 0);
	FindMenuItemBounds();

	float width = m_boundsMax.m_x - m_boundsMin.m_x;
	sPoint2 pos;
	pos = *(sPoint2*) p_pos;
	if (!p_noCentre) {
		pos.m_x = width * 0.5f + pos.m_x;
		m_text->SetPosition((sVec2*) &pos, -1);
	}
	sPoint2 bracketPos;
	bracketPos = pos;
	bracketPos.m_y = m_text->GetStringHeight() * 0.5f + bracketPos.m_y;
	SetUpArrowOverlays((sVec2*) &bracketPos, width * 0.5f, -1, 1.0f);
	FindMenuItemBounds();
}

// FUNCTION: LEGORACERS2 0x41ae40
void cOnOff::End()
{
	RemoveArrowOverlays();
	if (m_text) {
		m_text->Free();
		m_text = 0;
	}
	cMenuItem::End();
}

// FUNCTION: LEGORACERS2 0x41ae70
int cOnOff::Update(int* p_changed, sEdgeControlData* p_input)
{
	*p_changed = -1;
	int dir = UpdateArrows(p_input, 1);
	if (dir) {
		unsigned int old = m_state;
		if (m_wrap != 0) {
			m_state = old != 1;
		}
		else {
			m_state = dir == -1;
		}
		if (m_state != old) {
			m_text->FUN_004b3b10(m_state == 0, 1, 0);
			*p_changed = 3;
		}
	}
	return 0;
}

// FUNCTION: LEGORACERS2 0x41aee0
void cOnOff::FindMaxOnOffStringBounds(sVec2* p_min, sVec2* p_max)
{
	sPoint2 min;
	sPoint2 max;
	*p_min = sVec2(1.0f, 1.0f);
	*p_max = sVec2(0.0f, 0.0f);
	int i = 0;
	do {
		m_text->FUN_004b3b10(i == 0, 1, 0);
		m_text->GetStringBounds((sVec2*) &min, (sVec2*) &max);
		if (min.m_x < p_min->m_x) {
			p_min->m_x = min.m_x;
		}
		if (min.m_y < p_min->m_y) {
			p_min->m_y = min.m_y;
		}
		if (max.m_x > p_max->m_x) {
			p_max->m_x = max.m_x;
		}
		if (max.m_y > p_max->m_y) {
			p_max->m_y = max.m_y;
		}
		i++;
	} while (i < 2);
	m_text->FUN_004b3b10(m_state == 0, 1, 0);
}

// FUNCTION: LEGORACERS2 0x41afd0
void cOnOff::SetClipWindow(const sVec2* p_min, const sVec2* p_max)
{
	cMenuItem::SetClipWindow(p_min, p_max);
	if (m_text) {
		m_text->SetClipWindow(p_min, p_max);
	}
}

// FUNCTION: LEGORACERS2 0x41b000
void cOnOff::FindMenuItemBounds()
{
	cMenuItem::FindMenuItemBounds();
	sPoint2 min;
	sPoint2 max;
	FindMaxOnOffStringBounds((sVec2*) &min, (sVec2*) &max);
	if (min.m_x < m_boundsMin.m_x) {
		m_boundsMin.m_x = min.m_x;
	}
	if (min.m_y < m_boundsMin.m_y) {
		m_boundsMin.m_y = min.m_y;
	}
	if (max.m_x > m_boundsMax.m_x) {
		m_boundsMax.m_x = max.m_x;
	}
	if (max.m_y > m_boundsMax.m_y) {
		m_boundsMax.m_y = max.m_y;
	}
}

// FUNCTION: LEGORACERS2 0x41b080
cYesNo::cYesNo() : cMenuItem(-1), m_mouse(-1.0f, -1.0f), m_hover(-1)
{
	for (int i = 0; i < 5; i++) {
		m_texts[i] = 0;
	}
}

// FUNCTION: LEGORACERS2 0x41b0c0
cYesNo::~cYesNo()
{
}

// Creates the two option chooser: five texts (the two option names, the label in the middle, the two
// brackets' captions) laid out in a row, the selected one pulsing, and the brackets.
// FUNCTION: LEGORACERS2 0x41b0d0
void cYesNo::Begin(int p_id, const sVec2* p_pos, int p_selected, int p_text2, int p_text0, int p_textA,
	int p_textB, float p_width, int p_front, int p_wrap)
{
	FUN_00419740();
	m_id = p_id;
	m_wrap = p_wrap;
	m_selected = p_selected;

	sMenuTextDesc desc;
	desc.m_flags = 0;
	desc.m_speed = 0;
	desc.m_viewport = 0;
	desc.m_clip[0] = sVec2(0.0f, 0.0f);
	desc.m_color = 0xffffffff;
	desc.m_scale = 1.0f;
	int layer = (p_front ? 2 : 0) + 9;
	desc.m_clip[1] = sVec2(1.0f, 1.0f);
	desc.m_font = m_font;
	desc.m_layer = layer;
	int i;
	for (i = 0; i < 5; i++) {
		m_texts[i] = g_overlayManager.GetTextString((sOverlayTextDesc*) &desc, -1);
	}

	// each bracket caption is shrunk to fit p_width (orig keeps the measured width on the FPU stack)
	m_texts[3]->SetScale(1.0f);
	m_texts[3]->FUN_004b3b10(p_textA, 8, 0);
	float widthA = m_texts[3]->m_width;
	if (widthA > p_width) {
		m_texts[3]->SetScale(p_width / widthA);
		m_texts[3]->FUN_004b3b10(p_textA, 8, 0);
	}
	m_texts[4]->SetScale(1.0f);
	m_texts[4]->FUN_004b3b10(p_textB, 8, 0);
	float widthB = m_texts[4]->m_width;
	if (widthB > p_width) {
		m_texts[4]->SetScale(p_width / widthB);
		m_texts[4]->FUN_004b3b10(p_textB, 8, 0);
	}
	// orig: both arms push their own id into one shared call (tail-merged)
	if (p_text0 == -1) {
		m_texts[0]->FUN_004b3b10(2, 0, 0);
	}
	else {
		m_texts[0]->FUN_004b3b10(p_text0, 0, 0);
	}
	m_texts[1]->FUN_004b3b70("/", 0, 0);
	if (p_text2 == -1) {
		m_texts[2]->FUN_004b3b10(3, 0, 0);
	}
	else {
		m_texts[2]->FUN_004b3b10(p_text2, 0, 0);
	}

	unsigned int color;
	if (!(~g_unk0x5544a8->m_unk0x218 & 1)) {
		color = *(unsigned int*) &NiceRedColour;
	}
	else {
		color = *(unsigned int*) &NiceBlueColour;
	}
	if (p_selected != 0) {
		m_texts[0]->SetColour(&color);
		unsigned int white = 0xffffffff;
		m_texts[2]->SetColour(&white);
		m_texts[0]->m_desc.m_flags = 0x40;
		m_texts[2]->m_desc.m_flags = 0;
	}
	else {
		unsigned int white = 0xffffffff;
		m_texts[0]->SetColour(&white);
		m_texts[2]->SetColour(&color);
		m_texts[2]->m_desc.m_flags = 0x40;
		m_texts[0]->m_desc.m_flags = 0;
	}

	float widths[3];
	float total = 0.0f;
	for (i = 0; i < 3; i++) {
		widths[i] = m_texts[i]->m_width;
		total += widths[i];
	}

	sVec2 pos = *p_pos;
	if (p_textA != -1) {
		m_texts[3]->SetPosition(&pos, 9);
		pos.m_y = pos.m_y + 0.05f;
	}
	if (p_textB != -1) {
		m_texts[4]->SetPosition(&pos, 9);
		pos.m_y = pos.m_y + 0.05f;
	}
	pos.m_x = pos.m_x - total * 0.5f;
	for (i = 0; i < 3; i++) {
		m_texts[i]->SetPosition(&pos, -1);
		pos.m_x = pos.m_x + widths[i];
	}

	sVec2 min;
	sVec2 max;
	m_texts[0]->GetStringBounds(&min, &max);
	float left = min.m_x;
	m_texts[2]->GetStringBounds(&min, &max);
	float right = max.m_x;
	// orig: the height call is evaluated first (constructor arguments right to left), x stored first
	sVec2 center((right + left) * 0.5f, m_texts[0]->GetStringHeight() * 0.5f + min.m_y);
	SetUpArrowOverlays(&center, center.m_x - left, layer, 1.0f);

	cMouseControl* cursor = g_unk0x554470->m_cursor;
	if (cursor && cursor->m_enabled) {
		cursor->GetCursorPosition(&m_mouse);
		GetMouseActiveOption(&m_hover, cursor);
	}
	FindMenuItemBounds();
}

// FUNCTION: LEGORACERS2 0x41b510
void cYesNo::End()
{
	RemoveArrowOverlays();
	cTextString** text = &m_texts[4];
	int i = 5;
	do {
		if (*text) {
			(*text)->Free();
			*text = 0;
		}
		text--;
		i--;
	} while (i);
	cMenuItem::End();
}


// FUNCTION: LEGORACERS2 0x41b550
int cYesNo::Update(int* p_changed, sEdgeControlData* p_input)
{
	*p_changed = -1;
	int old = m_selected;
	int result = 0;
	int dir = UpdateArrows(p_input, 1);
	if (dir == -1) {
		m_selected = 1;
	}
	else if (dir == 1) {
		m_selected = 0;
	}
	cMouseControl* cursor = g_unk0x554470->m_cursor;
	if (cursor && cursor->m_enabled) {
		int* hover = &m_hover;
		GetMouseActiveOption(hover, cursor);
		if (*hover != -1) {
			cursor->SetCursorActive(1);
		}
		sPoint2 mouse;
		cursor->GetCursorPosition((sVec2*) &mouse);
		if (AbsF(m_mouse.m_x - mouse.m_x) > 0.0001f || AbsF(m_mouse.m_y - mouse.m_y) > 0.0001f) {
			if (*hover != -1) {
				m_selected = *hover;
			}
			m_mouse.m_x = mouse.m_x;
			m_mouse.m_y = mouse.m_y;
		}
		if (cursor->m_pressed & 1) {
			int hovered = *hover;
			if (hovered != -1) {
				m_selected = hovered;
				result = 2;
			}
		}
	}
	if (m_selected != old) {
		int index = m_selected ? 0 : 2;
		unsigned int color;
		if (!(~g_unk0x5544a8->m_unk0x218 & 1)) {
			color = *(unsigned int*) &NiceRedColour;
		}
		else {
			color = *(unsigned int*) &NiceBlueColour;
		}
		m_texts[index]->SetColour(&color);
		old = -1;
		cTextString** other = &m_texts[2 - index];
		(*other)->SetColour((unsigned int*) &old);
		m_texts[index]->m_desc.m_flags = 0x40;
		(*other)->m_desc.m_flags = 0;
		*p_changed = 3;
	}
	return result;
}

// FUNCTION: LEGORACERS2 0x41b6f0
void cYesNo::GetMouseActiveOption(int* p_out, cMouseControl* p_cursor)
{
	*p_out = -1;
	if (p_cursor->IsCursorWithinStringBounds(m_texts[0])) {
		*p_out = 1;
		return;
	}
	if (p_cursor->IsCursorWithinStringBounds(m_texts[2])) {
		*p_out = 0;
	}
}

// FUNCTION: LEGORACERS2 0x41b740
void cYesNo::SetClipWindow(const sVec2* p_min, const sVec2* p_max)
{
	cMenuItem::SetClipWindow(p_min, p_max);
	cTextString** text = m_texts;
	int i = 5;
	do {
		if (*text) {
			(*text)->SetClipWindow(p_min, p_max);
		}
		text++;
		i--;
	} while (i);
}

// FUNCTION: LEGORACERS2 0x41b780
void cYesNo::FindMenuItemBounds()
{
	cMenuItem::FindMenuItemBounds();
	cTextString** text = m_texts;
	int i = 5;
	do {
		cTextString* item = *text;
		if (item->m_text[0] != 0) {
			sPoint2 min = *(sPoint2*) &item->m_desc.m_x;
			sPoint2 max = min;
			sPoint2 size;
			size.m_x = item->m_width;
			max.m_x += size.m_x;
			size.m_y = item->GetStringHeight();
			max.m_y += size.m_y;
			if (min.m_x < m_boundsMin.m_x) {
				m_boundsMin.m_x = min.m_x;
			}
			if (min.m_y < m_boundsMin.m_y) {
				m_boundsMin.m_y = min.m_y;
			}
			if (max.m_x > m_boundsMax.m_x) {
				m_boundsMax.m_x = max.m_x;
			}
			if (max.m_y > m_boundsMax.m_y) {
				m_boundsMax.m_y = max.m_y;
			}
		}
		text++;
		i--;
	} while (i);
}

// FUNCTION: LEGORACERS2 0x41b840
void cNumberSelect::FUN_0041b840()
{
	int value = m_value;
	int digit = value % 10;
	if (value < 10) {
		m_digits[0] = digit + '0';
		m_digits[1] = 0;
		return;
	}
	m_digits[0] = (value / 10) % 10 + '0';
	m_digits[1] = digit + '0';
	m_digits[2] = 0;
}

// FUNCTION: LEGORACERS2 0x41b8a0
void cNumberSelect::Begin(int p_id, const sVec2* p_pos, int p_value, int p_min, int p_max, int p_wrap)
{
	FUN_00419740();
	m_id = p_id;
	m_wrap = p_wrap;
	m_value = p_value;
	m_min = p_min;
	m_max = p_max;

	sMenuTextDesc desc;
	desc.m_color = 0xffffffff;
	desc.m_flags = 0;
	desc.m_scale = 1.0f;
	desc.m_speed = 0;
	desc.m_viewport = 0;
	desc.m_clip[0] = sVec2(0.0f, 0.0f);
	desc.m_clip[1] = sVec2(1.0f, 1.0f);
	desc.m_font = m_font;
	desc.m_layer = 9;
	m_text = g_overlayManager.GetTextString((sOverlayTextDesc*) &desc, -1);
	FUN_0041b840();
	m_text->SetPosition(p_pos, -1);
	m_text->FUN_004b3b70(m_digits, 1, 0);
	if (m_min < m_max) {
		FindMenuItemBounds();
		sPoint2 pos;
		pos = m_boundsMin;
		pos += m_boundsMax;
		pos *= 0.5f;
		SetUpArrowOverlays((sVec2*) &pos, pos.m_x - m_boundsMin.m_x, -1, 1.0f);
	}
	FindMenuItemBounds();
}

// FUNCTION: LEGORACERS2 0x41ba00
void cNumberSelect::End()
{
	RemoveArrowOverlays();
	if (m_text) {
		m_text->Free();
		m_text = 0;
	}
	cMenuItem::End();
}

// FUNCTION: LEGORACERS2 0x41ba30
int cNumberSelect::Update(int* p_changed, sEdgeControlData* p_input)
{
	*p_changed = -1;
	int dir = UpdateArrows(p_input, 1);
	if (dir) {
		int min = m_min;
		int old = m_value;
		int value = dir + old;
		m_value = value;
		if (value < min) {
			if (m_wrap) {
				m_value = m_max;
			}
			else {
				m_value = min;
			}
		}
		else if (value > m_max) {
			if (m_wrap) {
				m_value = min;
			}
			else {
				m_value = m_max;
			}
		}
		if (m_value != old) {
			FUN_0041b840();
			cTextString* text = m_text;
			text->FUN_004b3b70(m_digits, 1, 0);
			*p_changed = 3;
		}
	}
	return 0;
}

// FUNCTION: LEGORACERS2 0x41bab0
void cNumberSelect::SetClipWindow(const sVec2* p_min, const sVec2* p_max)
{
	cMenuItem::SetClipWindow(p_min, p_max);
	if (m_text) {
		m_text->SetClipWindow(p_min, p_max);
	}
}

// FUNCTION: LEGORACERS2 0x41bae0
void cNumberSelect::FindMenuItemBounds()
{
	cMenuItem::FindMenuItemBounds();
	int saved = m_value;
	m_value = m_max;
	FUN_0041b840();
	m_text->FUN_004b3b70(m_digits, 1, 0);
	cTextString* item = m_text;
	sPoint2 min = *(sPoint2*) &item->m_desc.m_x;
	sPoint2 max = min;
	sPoint2 size;
	size.m_x = item->m_width;
	max.m_x += size.m_x;
	size.m_y = item->GetStringHeight();
	max.m_y += size.m_y;
	if (min.m_x < m_boundsMin.m_x) {
		m_boundsMin.m_x = min.m_x;
	}
	if (min.m_y < m_boundsMin.m_y) {
		m_boundsMin.m_y = min.m_y;
	}
	if (max.m_x > m_boundsMax.m_x) {
		m_boundsMax.m_x = max.m_x;
	}
	if (max.m_y > m_boundsMax.m_y) {
		m_boundsMax.m_y = max.m_y;
	}
	m_value = saved;
	FUN_0041b840();
	m_text->FUN_004b3b70(m_digits, 1, 0);
}

// FUNCTION: LEGORACERS2 0x41bbc0
void cStringSelect::SetText(int p_index)
{
	m_text->FUN_004b3b10(m_labels[p_index], 0xd, 0);
	int number = m_numbers[p_index];
	if (number >= 0) {
		String24 buf;
		sprintf(buf.m_name, "%d", number);
		m_text->FUN_004b3d00(buf.m_name, 1);
	}
}

// FUNCTION: LEGORACERS2 0x41bc20
void cStringSelect::Begin(int p_id, const sVec2* p_pos, int* p_labels, int p_count, int p_selected,
	int* p_numbers, int p_noCentre, float p_scale, float p_width, int p_wrap)
{
	FUN_00419740();
	m_id = p_id;
	m_wrap = p_wrap;
	m_selected = p_selected;
	m_count = p_count;
	for (int i = 0; i < m_count; i++) {
		m_labels[i] = p_labels[i];
		if (p_numbers) {
			m_numbers[i] = p_numbers[i];
		}
		else {
			m_numbers[i] = -1;
		}
	}
	m_scale = p_scale;
	m_width = p_width;

	sMenuTextDesc desc;
	desc.m_color = 0xffffffff;
	desc.m_flags = 0;
	desc.m_scale = 1.0f;
	desc.m_speed = 0;
	desc.m_viewport = 0;
	desc.m_clip[0] = sVec2(0.0f, 0.0f);
	desc.m_clip[1] = sVec2(1.0f, 1.0f);
	desc.m_font = m_font;
	desc.m_layer = 9;
	m_text = g_overlayManager.GetTextString((sOverlayTextDesc*) &desc, -1);
	m_text->SetScale(m_scale);
	SetText(m_selected);
	m_text->SetPosition(p_pos, -1);
	FindMenuItemBounds();

	float width = m_boundsMax.m_x - m_boundsMin.m_x;
	sPoint2 pos;
	pos = *(sPoint2*) p_pos;
	if (!p_noCentre) {
		pos.m_x = width * 0.5f + pos.m_x;
		m_text->SetPosition((sVec2*) &pos, -1);
	}
	if (m_count > 1) {
		sPoint2 bracketPos;
		bracketPos = pos;
		bracketPos.m_y = m_text->GetStringHeight() * 0.5f + bracketPos.m_y;
		SetUpArrowOverlays((sVec2*) &bracketPos, width * 0.5f, -1, m_scale);
	}
	FindMenuItemBounds();
}

// FUNCTION: LEGORACERS2 0x41be00
void cStringSelect::End()
{
	RemoveArrowOverlays();
	if (m_text) {
		m_text->Free();
		m_text = 0;
	}
	cMenuItem::End();
}

// FUNCTION: LEGORACERS2 0x41be30
int cStringSelect::Update(int* p_changed, sEdgeControlData* p_input)
{
	*p_changed = -1;
	int dir = UpdateArrows(p_input, 1);
	if (dir) {
		int old = m_selected;
		int selected = dir + m_selected;
		m_selected = selected;
		if (selected < 0) {
			if (m_wrap != 0) {
				m_selected = m_count - 1;
			}
			else {
				m_selected = 0;
			}
		}
		else {
			int last = m_count - 1;
			if (selected > last) {
				m_selected = m_wrap ? 0 : last;
			}
		}
		if (m_selected != old) {
			SetText(m_selected);
			*p_changed = 3;
		}
	}
	return 0;
}

// FUNCTION: LEGORACERS2 0x41bec0
void cStringSelect::SetClipWindow(const sVec2* p_min, const sVec2* p_max)
{
	cMenuItem::SetClipWindow(p_min, p_max);
	if (m_text) {
		m_text->SetClipWindow(p_min, p_max);
	}
}

// FUNCTION: LEGORACERS2 0x41bef0
void cStringSelect::FindMenuItemBounds()
{
	cMenuItem::FindMenuItemBounds();
	for (int i = 0; i < m_count; i++) {
		SetText(i);
		sPoint2 pos;
		pos = *(sPoint2*) &m_text->m_desc.m_x;
		float height = m_text->GetStringHeight();
		float width = m_text->m_width;
		if (width < m_width) {
			float extra = m_width - width;
			pos.m_x = pos.m_x - extra * 0.5f;
			width = extra + width;
		}
		sPoint2 max;
		max = pos;
		max.m_x += width;
		max.m_y += height;
		if (pos.m_x < m_boundsMin.m_x) {
			m_boundsMin.m_x = pos.m_x;
		}
		if (pos.m_y < m_boundsMin.m_y) {
			m_boundsMin.m_y = pos.m_y;
		}
		if (max.m_x > m_boundsMax.m_x) {
			m_boundsMax.m_x = max.m_x;
		}
		if (max.m_y > m_boundsMax.m_y) {
			m_boundsMax.m_y = max.m_y;
		}
	}
	SetText(m_selected);
}

// The items' Initialise (VTable0x04): out of line in the PS2 Menu Items.cpp (global there). Identical
// bodies, folded with cLeagueTracks::VTable0x04 into 0x416b80.

// FUNCTION: LEGORACERS2 0x416b80 FOLDED
void cDial::Initialise(cFont* p_font)
{
	m_font = p_font;
}

// FUNCTION: LEGORACERS2 0x416b80 FOLDED
void cSlider::Initialise(cFont* p_font)
{
	m_font = p_font;
}

// FUNCTION: LEGORACERS2 0x416b80 FOLDED
void cOnOff::Initialise(cFont* p_font)
{
	m_font = p_font;
}

// FUNCTION: LEGORACERS2 0x416b80 FOLDED
void cYesNo::Initialise(cFont* p_font)
{
	m_font = p_font;
}

// FUNCTION: LEGORACERS2 0x416b80 FOLDED
void cNumberSelect::Initialise(cFont* p_font)
{
	m_font = p_font;
}

// FUNCTION: LEGORACERS2 0x416b80 FOLDED
void cStringSelect::Initialise(cFont* p_font)
{
	m_font = p_font;
}
