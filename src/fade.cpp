#include "fade.h"

#include "maths.h"

// Unit 0x478bc0 - 0x478f10. 0x478bc0 / 0x478bd0 is the 2 pi initialiser pair; 0x478be0 is a
// 5-byte jmp to 0x478d00.

// GLOBAL: LEGORACERS2 0x533014
const float c_fadeDefaultTime = 0.75f;

// The out-of-line copy (a jmp) the SecondaryFX manager calls: release the fade sprite. Was a stub,
// so the standalone exe never released it.
// FUNCTION: LEGORACERS2 0x478be0
void cEffectScreenFades::FUN_00478be0()
{
	FUN_00478d00();
}

// FUNCTION: LEGORACERS2 0x478bf0
void cEffectScreenFades::FUN_00478bf0()
{
	if (!m_sprite) {
		sFadeSpriteDesc desc;
		desc.m_color = *(unsigned int*) &sColor(0, 0, 0, 0xff);
		desc.m_rect0 = *(sFadePair*) &sVec2(0.0f, 0.0f);
		desc.m_rect1 = *(sFadePair*) &sVec2(1.0f, 1.0f);
		desc.m_texture = -1;
		desc.m_uv[0].m_v[0].m_x = 0.0f;
		desc.m_uv[0].m_v[0].m_y = 1.0f;
		desc.m_uv[0].m_v[1].m_x = 1.0f;
		desc.m_uv[0].m_v[1].m_y = 0.0f;
		desc.m_unk0x44 = 7;
		desc.m_unk0x50 = 10;
		m_sprite = g_overlayManager.FUN_004b33b0((const sOverlaySpriteDesc*) &desc);
		m_sprite->FUN_004b2e20(0);
	}
}

// FUNCTION: LEGORACERS2 0x478d00
void cEffectScreenFades::FUN_00478d00()
{
	if (m_sprite) {
		m_sprite->FUN_004b2e00();
		m_sprite = 0;
	}
}

// FUNCTION: LEGORACERS2 0x478d20
void cEffectScreenFades::FUN_00478d20(float p_dt)
{
	float step = p_dt * m_speed;

	switch (m_mode) {
	case 2:
		m_elapsed = step + m_elapsed;
		if (m_elapsed > m_duration) {
			m_mode = 0;
			m_sprite->FUN_004b2e20(0);
			return;
		}
		m_sprite->FUN_004b3050(-1 - (unsigned char) (int) (m_elapsed * m_rate * 255.0f));
		return;

	case 3:
		m_elapsed = step + m_elapsed;
		if (m_elapsed > m_duration) {
			m_mode = 0;
			m_sprite->FUN_004b3050(0xff);
			return;
		}
		m_sprite->FUN_004b3050((int) (m_elapsed * m_rate * 255.0f));
	}
}

// FUNCTION: LEGORACERS2 0x478dd0
void cEffectScreenFades::FUN_00478dd0(int p_mode, float p_time)
{
	switch (p_mode) {
	case 0:
		FUN_00478d00();
		m_mode = 0;
		return;
	case 1:
		FUN_00478bf0();
		m_sprite->FUN_004b2e20(1);
		m_sprite->FUN_004b3050(0xff);
		m_mode = 0;
		return;
	case 2:
		FUN_00478bf0();
		m_sprite->FUN_004b2e20(1);
		m_sprite->FUN_004b3050(0xff);
		m_mode = 2;
		m_elapsed = 0.0f;
		if (p_time == 0.0f) {
			m_duration = c_fadeDefaultTime;
		} else {
			m_duration = p_time;
		}
		m_rate = 1.0f / m_duration;
		return;
	case 3:
		FUN_00478bf0();
		m_sprite->FUN_004b2e20(1);
		m_sprite->FUN_004b3050(0);
		m_mode = 3;
		m_elapsed = 0.0f;
		if (p_time == 0.0f) {
			m_duration = c_fadeDefaultTime;
		} else {
			m_duration = p_time;
		}
		m_rate = 1.0f / m_duration;
		return;
	}
}
