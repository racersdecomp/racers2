#include "speedconv.h"
#include "fade.h"

#include "maths.h"
#include "overlay.h"

// Unit 0x478bc0 - 0x478f10. 0x478bc0 / 0x478bd0 is the 2 pi initialiser pair; 0x478be0 is a
// 5-byte jmp to 0x478d00.

// GLOBAL: LEGORACERS2 0x533014
const float c_fadeDefaultTime = 0.75f;

// The out-of-line copy (a jmp) the SecondaryFX manager calls: release the fade sprite. Was a stub,
// so the standalone exe never released it.
// FUNCTION: LEGORACERS2 0x478be0
void cEffectScreenFades::FUN_00478be0()
{
	ReturnOverlay();
}

// FUNCTION: LEGORACERS2 0x478bf0
void cEffectScreenFades::GetOverlay()
{
	if (!m_sprite) {
		sOverlayProps desc;
		desc.m_color = cBGRA(0, 0, 0, 0xff);
		desc.m_rect[0] = sVec2(0.0f, 0.0f);
		desc.m_rect[1] = sVec2(1.0f, 1.0f);
		desc.m_texture.m_page = -1;
		desc.m_texture.m_uv[0].m_x = 0.0f;
		desc.m_texture.m_uv[0].m_y = 1.0f;
		desc.m_texture.m_uv[1].m_x = 1.0f;
		desc.m_texture.m_uv[1].m_y = 0.0f;
		desc.m_transparency = tAdditiveAlphaOptimised;
		desc.m_layer = 10;
		m_sprite = g_overlayManager.GetOverlay(desc);
		m_sprite->SetVisibility(0);
	}
}

// FUNCTION: LEGORACERS2 0x478d00
void cEffectScreenFades::ReturnOverlay()
{
	if (m_sprite) {
		m_sprite->Free();
		m_sprite = 0;
	}
}

// FUNCTION: LEGORACERS2 0x478d20
void cEffectScreenFades::Update(float p_dt)
{
	float step = p_dt * m_speed;

	switch (m_mode) {
	case tScreenFadeIn:
		m_elapsed = step + m_elapsed;
		if (m_elapsed > m_duration) {
			m_mode = tScreenFadeOff;
			m_sprite->SetVisibility(0);
			return;
		}
		m_sprite->SetAlpha(-1 - (unsigned char) (int) (m_elapsed * m_rate * 255.0f));
		return;

	case tScreenFadeOut:
		m_elapsed = step + m_elapsed;
		if (m_elapsed > m_duration) {
			m_mode = tScreenFadeOff;
			m_sprite->SetAlpha(0xff);
			return;
		}
		m_sprite->SetAlpha((int) (m_elapsed * m_rate * 255.0f));
	}
}

// FUNCTION: LEGORACERS2 0x478dd0
void cEffectScreenFades::ScreenFade(int p_mode, float p_time)
{
	switch (p_mode) {
	case tScreenFadeOff:
		ReturnOverlay();
		m_mode = tScreenFadeOff;
		return;
	case tScreenFadeBlack:
		GetOverlay();
		m_sprite->SetVisibility(1);
		m_sprite->SetAlpha(0xff);
		m_mode = tScreenFadeOff;
		return;
	case tScreenFadeIn:
		GetOverlay();
		m_sprite->SetVisibility(1);
		m_sprite->SetAlpha(0xff);
		m_mode = tScreenFadeIn;
		m_elapsed = 0.0f;
		if (p_time == 0.0f) {
			m_duration = c_fadeDefaultTime;
		} else {
			m_duration = p_time;
		}
		m_rate = 1.0f / m_duration;
		return;
	case tScreenFadeOut:
		GetOverlay();
		m_sprite->SetVisibility(1);
		m_sprite->SetAlpha(0);
		m_mode = tScreenFadeOut;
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

// PS2 cEffectScreenFades::Initialise; the same body as cCarLockData::LockAll, so the link shares it.
// FUNCTION: LEGORACERS2 0x40b340 FOLDED
void cEffectScreenFades::Initialise()
{
	m_mode = tScreenFadeOff;
}
