#include "speedconv.h"
#include "mousecursor.h"

#include "gamemanager.h"
#include "gameview.h"
#include "inputstate.h"
#include "mousecursor.h"

// 0x423e10 (jmp thunk) / 0x423e20: dynamic initialiser of this unit's DOUBLE_PI (0x5619d8), from
// maths.h. Not annotated. 0x423e30 / 0x423e60 / 0x423e90 are the thunks of the initialisers
// (0x423e40, 0x423e70, 0x423ea0) of the three sVec2 globals below; not annotated either.

// Initial position of the pointer.
// GLOBAL: LEGORACERS2 0x5619c8
const sVec2 g_cursorStart(0.9f, 0.1f);

// Size of the pointer sprite.
// GLOBAL: LEGORACERS2 0x5619c0
const sVec2 g_cursorSize(25.0f / 512.0f, 1.0f / 12.0f);

// Offset of the hot spot from the sprite's top left corner.
// GLOBAL: LEGORACERS2 0x5619d0
const sVec2 CursorActivePointOffset(3.0f / 512.0f, 1.0f / 192.0f);

// FUNCTION: LEGORACERS2 0x423ec0
void cMouseControl::Begin()
{
	m_enabled = g_unk0x554470->m_input->IsControllerActive(3) != 0;

	cOverlayTextureManager* table = g_unk0x554488;
	sSpriteDescPod desc;
	desc.m_rect[1] = desc.m_rect[0] = *(sPoint2*) &g_cursorStart;
	desc.m_rect[1].m_x = g_cursorSize.m_x + g_cursorStart.m_x;
	float ry = desc.m_rect[1].m_y;
	desc.m_rect[1].m_y = ry + g_cursorSize.m_y;
	*(sHudSprite*) &desc.m_texture = table->TextureInfo[0x10d];
	desc.m_layer = 0xf;
	m_sprite = g_overlayManager.GetOverlay((sOverlaySpriteDesc*) &desc);
	m_sprite->SetVisibility(m_enabled);
}

// FUNCTION: LEGORACERS2 0x423fd0
void cMouseControl::End()
{
	if (m_sprite) {
		m_sprite->Free();
		m_sprite = 0;
	}
	m_enabled = 0;
}

// Scale of the pointer movement: a byte of the raw input is a fraction of 127 of a quarter of the screen.
// GLOBAL: LEGORACERS2 0x5303cc
const float g_cursorSpeed = 0.25f;


// FUNCTION: LEGORACERS2 0x423ff0
void cMouseControl::Update(const sRawInput* p_input)
{
	if (m_enabled) {
		sPoint2 pos;
		GetCursorPosition((sVec2*) &pos);

		pos.m_x += (float) p_input->m_d[0] * (1.0f / 127.0f) * g_cursorSpeed;
		if (pos.m_x < 0.0f) {
			pos.m_x = 0.0f;
		}
		else if (pos.m_x > 1.0f) {
			pos.m_x = 1.0f;
		}
		pos.m_y += (float) p_input->m_d[1] * (1.0f / 127.0f) * g_cursorSpeed;
		if (pos.m_y < 0.0f) {
			pos.m_y = 0.0f;
		}
		else if (pos.m_y > 1.0f) {
			pos.m_y = 1.0f;
		}
		SetCursorPosition((sVec2*) &pos);

		unsigned int prev = m_buttons;
		m_buttons = (p_input->m_buttons[0] << 8) | p_input->m_buttons[1];
		m_pressed = ~prev & m_buttons;
	}
}

// FUNCTION: LEGORACERS2 0x4240e0
void cMouseControl::SetCursorPosition(const sVec2* p_pos)
{
	sVec2 pos = *p_pos;
	pos -= CursorActivePointOffset;
	m_sprite->SetPosition(&pos);
}

// FUNCTION: LEGORACERS2 0x424130
void cMouseControl::GetCursorPosition(sVec2* p_pos)
{
	*p_pos = m_sprite->m_desc.m_rect[0];
	*p_pos += CursorActivePointOffset;
}

// FUNCTION: LEGORACERS2 0x424160
void cMouseControl::SetCursorActive(int p_pressed)
{
	if (m_enabled) {
		*(sHudSprite*) &m_sprite->m_desc.m_mat.m_texture = g_unk0x554488->TextureInfo[p_pressed ? 0x10c : 0x10d];
	}
}

// FUNCTION: LEGORACERS2 0x4241a0
int cMouseControl::IsCursorWithinStringBounds(cTextString* p_text)
{
	sPoint2 min;
	sPoint2 max;
	sPoint2 pos;
	p_text->GetStringBounds((sVec2*) &min, (sVec2*) &max);
	GetCursorPosition((sVec2*) &pos);
	return min.m_x <= pos.m_x && max.m_x >= pos.m_x && min.m_y <= pos.m_y && max.m_y >= pos.m_y;
}

// FUNCTION: LEGORACERS2 0x424220
int cMouseControl::IsCursorWithinOverlayBounds(cOverlay* p_sprite)
{
	sPoint2 min;
	sPoint2 max;
	sPoint2 pos;
	p_sprite->GetOverlayBounds((sVec2*) &min, (sVec2*) &max);
	GetCursorPosition((sVec2*) &pos);
	return min.m_x <= pos.m_x && max.m_x >= pos.m_x && min.m_y <= pos.m_y && max.m_y >= pos.m_y;
}
