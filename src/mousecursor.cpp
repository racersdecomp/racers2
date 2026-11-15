#include "mousecursor.h"

#include "gamemanager.h"
#include "gameview.h"
#include "inputstate.h"
#include "mousecursor.h"

// 0x423e10 (jmp thunk) / 0x423e20: dynamic initialiser of this unit's g_twoPi (0x5619d8), from
// maths.h. Not annotated. 0x423e30 / 0x423e60 / 0x423e90 are the thunks of the initialisers
// (0x423e40, 0x423e70, 0x423ea0) of the three sVec2 globals below; not annotated either.

// Initial position of the pointer.
// GLOBAL: LEGORACERS2 0x5619c8
sVec2 g_cursorStart(0.9f, 0.1f);

// Size of the pointer sprite.
// GLOBAL: LEGORACERS2 0x5619c0
sVec2 g_cursorSize(25.0f / 512.0f, 1.0f / 12.0f);

// Offset of the hot spot from the sprite's top left corner.
// GLOBAL: LEGORACERS2 0x5619d0
sVec2 g_cursorHotSpot(3.0f / 512.0f, 1.0f / 192.0f);

// FUNCTION: LEGORACERS2 0x423ec0
void cMouseCursor::FUN_00423ec0()
{
	m_enabled = g_unk0x554470->m_input->FUN_0042b200(3) != 0;

	sUnk0x554488* table = g_unk0x554488;
	sSpriteDescPod desc;
	desc.m_rect[1] = desc.m_rect[0] = *(sPoint2*) &g_cursorStart;
	desc.m_rect[1].m_x = g_cursorSize.m_x + g_cursorStart.m_x;
	desc.m_rect[1].m_y = desc.m_rect[1].m_y + g_cursorSize.m_y;
	*(sSpriteTexEntry*) &desc.m_texture = table->m_entries[0x10d];
	desc.m_layer = 0xf;
	m_sprite = g_overlayManager.FUN_004b33b0((sOverlaySpriteDesc*) &desc);
	m_sprite->FUN_004b2e20(m_enabled);
}

// FUNCTION: LEGORACERS2 0x423fd0
void cMouseCursor::FUN_00423fd0()
{
	if (m_sprite) {
		m_sprite->FUN_004b2e00();
		m_sprite = 0;
	}
	m_enabled = 0;
}

// Scale of the pointer movement: a byte of the raw input is a fraction of 127 of a quarter of the screen.
// GLOBAL: LEGORACERS2 0x5303cc
const float g_cursorSpeed = 0.25f;

// GLOBAL: LEGORACERS2 0x5303d0
const float g_cursorByteScale = 1.0f / 127.0f;

// FUNCTION: LEGORACERS2 0x423ff0
void cMouseCursor::FUN_00423ff0(const sRawInput* p_input)
{
	if (m_enabled) {
		sPoint2 pos;
		FUN_00424130((sVec2*) &pos);

		pos.m_x += (float) p_input->m_d[0] * g_cursorByteScale * g_cursorSpeed;
		if (pos.m_x < 0.0f) {
			pos.m_x = 0.0f;
		}
		else if (pos.m_x > 1.0f) {
			pos.m_x = 1.0f;
		}
		pos.m_y += (float) p_input->m_d[1] * g_cursorByteScale * g_cursorSpeed;
		if (pos.m_y < 0.0f) {
			pos.m_y = 0.0f;
		}
		else if (pos.m_y > 1.0f) {
			pos.m_y = 1.0f;
		}
		FUN_004240e0((sVec2*) &pos);

		unsigned int prev = m_buttons;
		m_buttons = (p_input->m_buttons[0] << 8) | p_input->m_buttons[1];
		m_pressed = ~prev & m_buttons;
	}
}

// FUNCTION: LEGORACERS2 0x4240e0
void cMouseCursor::FUN_004240e0(const sVec2* p_pos)
{
	sVec2 pos = *p_pos;
	pos -= g_cursorHotSpot;
	m_sprite->FUN_004b2e40(&pos);
}

// FUNCTION: LEGORACERS2 0x424130
void cMouseCursor::FUN_00424130(sVec2* p_pos)
{
	*p_pos = m_sprite->m_desc.m_rect[0];
	*p_pos += g_cursorHotSpot;
}

// FUNCTION: LEGORACERS2 0x424160
void cMouseCursor::FUN_00424160(int p_pressed)
{
	if (m_enabled) {
		*(sSpriteTexEntry*) &m_sprite->m_desc.m_texture = g_unk0x554488->m_entries[p_pressed ? 0x10c : 0x10d];
	}
}

// FUNCTION: LEGORACERS2 0x4241a0
int cMouseCursor::FUN_004241a0(cOverlayText* p_text)
{
	sPoint2 min;
	sPoint2 max;
	sPoint2 pos;
	p_text->FUN_004b3f30((sVec2*) &min, (sVec2*) &max);
	FUN_00424130((sVec2*) &pos);
	return min.m_x <= pos.m_x && max.m_x >= pos.m_x && min.m_y <= pos.m_y && max.m_y >= pos.m_y;
}

// FUNCTION: LEGORACERS2 0x424220
int cMouseCursor::FUN_00424220(sOverlaySprite* p_sprite)
{
	sPoint2 min;
	sPoint2 max;
	sPoint2 pos;
	p_sprite->FUN_004b2fd0((sVec2*) &min, (sVec2*) &max);
	FUN_00424130((sVec2*) &pos);
	return min.m_x <= pos.m_x && max.m_x >= pos.m_x && min.m_y <= pos.m_y && max.m_y >= pos.m_y;
}
