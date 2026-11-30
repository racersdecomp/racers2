// This unit's pi (maths.h's g_pi is made an alias of it: one copy in .rdata, rule D3).
// GLOBAL: LEGORACERS2 0x52fa20
static const float c_pi = 3.1415927f;
#define LR2_UNIT_PI c_pi

#include "speedconv.h"
#include "maths.h"
#include "gfmenuc.h"

#include "engineconsts.h"
#include "frontend.h"
#include "gmglobals.h"
#include "mousecursor.h"
#include "spritedescv.h"

#include <math.h>


// Compilation unit 0x4120c0 - 0x4131b0. 0x4120c0 / 0x4120d0 is the maths.h initialiser of this
// unit's DOUBLE_PI (0x55e638); the other dynamic initialisers below each build one of the layout
// constants of the ring (a pair of floats as an sVec2, or one float).

extern const float g_unk0x52f3bc; // 0.01 (shared pool, defined in stubs.cpp)

// Rounds with the FPU's current rounding mode (a hand-written fistp, as in collisiongrid.cpp).
inline int FUN_inline_MenuFloatToInt(float p_f)
{
	int i;
	__asm fld p_f
	__asm fistp i
	return i;
}

// 0x52fa20 is this unit's pi (maths.h), 0x52fa24 and 0x52fa28 are speedconv.h's 2.2374146 and 3.6.
// GLOBAL: LEGORACERS2 0x52fa2c
const float c_unk0x52fa2c = 0.5f;
// GLOBAL: LEGORACERS2 0x52fa30
const float c_unk0x52fa30 = 1.0f;
// GLOBAL: LEGORACERS2 0x52fa34
const float c_unk0x52fa34 = 0.0f;
// GLOBAL: LEGORACERS2 0x52fa38
const float c_unk0x52fa38 = 0.35f;
// GLOBAL: LEGORACERS2 0x52fa3c
const float c_unk0x52fa3c = 0.6896551f;
// GLOBAL: LEGORACERS2 0x52fa40
const float c_unk0x52fa40 = 1.5f;
// GLOBAL: LEGORACERS2 0x52fa44
const float c_unk0x52fa44 = 0.5f;
// GLOBAL: LEGORACERS2 0x52fa48
const float c_unk0x52fa48 = 0.3f;
// GLOBAL: LEGORACERS2 0x52fa4c
const float c_unk0x52fa4c = 1.1f;
// GLOBAL: LEGORACERS2 0x52fa50
const float c_unk0x52fa50 = 0.554f;
// 0x52fa54 - 0x52fa6c: pooled literals of the initialisers below (each function's in reverse first use,
// rule D14; not variables: a named const operand is loaded first, the original loads c_unk0x52fa30 first).

// Layout of the ring on the screen (screen fractions). The names are guesses.
// 0x4120e0 / 0x4120f0: the centre of the ring.
// GLOBAL: LEGORACERS2 0x55e610
sVec2 CircularThingPos(0.425f, c_unk0x52fa50 + c_unk0x52fa34);

// 0x412110 / 0x412120: size of the centre icon.
// GLOBAL: LEGORACERS2 0x55e618
sVec2 CircularThingSize(c_unk0x52fa30 * 0.684f, c_unk0x52fa30 * 0.703f);

// 0x412150 / 0x412160: size of an icon.
// GLOBAL: LEGORACERS2 0x55e648
sVec2 g_unk0x55e648(c_unk0x52fa30 * 0.125f, c_unk0x52fa30 * 0.167f);

// 0x412190 / 0x4121a0: offset of the ring.
// GLOBAL: LEGORACERS2 0x55e630
sVec2 g_unk0x55e630(0.0205f, -0.0169f);

// 0x4121c0 / 0x4121d0: x axis of the ring.
// GLOBAL: LEGORACERS2 0x55e628
sVec2 g_unk0x55e628(c_unk0x52fa30 * 0.6428f, c_unk0x52fa30 * 0.766f);

// 0x4121c0 / 0x412210: y axis of the ring.
// GLOBAL: LEGORACERS2 0x55e640
sVec2 g_unk0x55e640(c_unk0x52fa30 * 0.766f, c_unk0x52fa30 * -0.6428f);

// 0x412240 / 0x412250: angle of the first icon.
// GLOBAL: LEGORACERS2 0x55e63c
float g_unk0x55e63c = c_pi * 0.5f;

// 0x412270 / 0x412280: how fast the ring turns.
// GLOBAL: LEGORACERS2 0x55e650
float g_unk0x55e650 = c_pi * 1.5f;

// 0x4122a0 / 0x4122b0: offset of the shadows.
// GLOBAL: LEGORACERS2 0x55e620
sVec2 CircularThingShadowOffsetMult(0.015f, 0.04f);

// Sets the five dwords of a sprite's texture and uv rectangle from a template.
inline void FUN_inline_SetTemplate(cOverlay* p_sprite, const sSpriteTexEntry* p_template)
{
	*(sSpriteTexEntry*) &p_sprite->m_desc.m_mat.m_texture = *p_template;
}

inline sSpriteTexEntry* FUN_inline_Template(int p_index)
{
	return g_unk0x554488->FUN_inline_Entry(p_index);
}

// A sprite colour built byte by byte (r, g, b, a in memory order).
struct sGfColour {
	sGfColour(unsigned char p_r, unsigned char p_g, unsigned char p_b, unsigned char p_a)
	{
		m_r = p_r;
		m_g = p_g;
		m_b = p_b;
		m_a = p_a;
	}

	unsigned char m_r;
	unsigned char m_g;
	unsigned char m_b;
	unsigned char m_a;
};

// FUNCTION: LEGORACERS2 0x4122d0
cCircularThing::cCircularThing()
{
	int i;
	for (i = 0; i < 7; i++) {
		m_icons[i] = 0;
		m_pShadowOverlays[i] = 0;
	}
	for (i = 0; i < 6; i++) {
		m_pFadeOverlays[i] = 0;
		m_pFadeShadowOverlays[i] = 0;
	}
}

// FUNCTION: LEGORACERS2 0x412300
void cCircularThing::FUN_00412300()
{
	m_TexturesLoaded = 0;
	m_enabled = 0;
	m_mode = 0;
	m_PrevNumIconsActive = 0;
	m_angle = 0;
	m_target = 0;
	m_CurrMenuType = tMenuTypeInvalid;
	m_PulsingIcon = -1;
	m_PulseTimer = 0;
	m_fading = 0;
	for (int i = 0; i < 6; i++) {
		m_IconAngles[i] = -1.0f;
	}
}

// FUNCTION: LEGORACERS2 0x412360
void cCircularThing::ShutDown()
{
	ReturnOverlays(1, 1, 1);
	if (m_TexturesLoaded) {
		g_unk0x554488->FUN_inline_Gfx()->RemoveSecondaryCircularThingTextures();
		m_TexturesLoaded = 0;
	}
}

// FUNCTION: LEGORACERS2 0x412390
void cCircularThing::FUN_00412390()
{
	if (!m_TexturesLoaded) {
		m_TexturesLoaded = 1;
		g_unk0x554488->FUN_inline_Gfx()->LoadSecondaryCircularThingTextures();
	}
}

// FUNCTION: LEGORACERS2 0x4123b0
void cCircularThing::End()
{
	ReturnOverlays(1, 1, 1);
	if (m_TexturesLoaded) {
		m_TexturesLoaded = 0;
		g_unk0x554488->FUN_inline_Gfx()->RemoveSecondaryCircularThingTextures();
	}
}

/// Creates the sprites of the icons that have an angle. p_fade 0: the main set (and the centre icon
// and its shadow); 1: the fading copy.
// FUNCTION: LEGORACERS2 0x4123e0
void cCircularThing::GrabOverlays(int p_fade)
{
	sUnk0x554488* entries = g_unk0x554488;
	sSpriteDescV desc;
	desc.m_unk0x44 = 7;
	desc.m_mode = 1;

	int created = 0;
	for (int i = 0; i < 6; i++) {
		if (m_IconAngles[i] >= 0.0f) {
			if (p_fade) {
				m_pFadeOverlays[i] = g_overlayManager.GetOverlay((const sOverlaySpriteDesc*) &desc);
				m_pFadeOverlays[i]->SetLayer(4);
				m_pFadeOverlays[i]->SetSize(&g_unk0x55e648);
				m_pFadeShadowOverlays[i] = g_overlayManager.GetOverlay((const sOverlaySpriteDesc*) &desc);
				m_pFadeShadowOverlays[i]->SetLayer(3);
				m_pFadeShadowOverlays[i]->SetSize(&g_unk0x55e648);
				sGfColour shadow(0, 0, 0, 0x80);
				m_pFadeShadowOverlays[i]->SetColour((unsigned int*) &shadow);
			}
			else {
				m_icons[i] = g_overlayManager.GetOverlay((const sOverlaySpriteDesc*) &desc);
				m_icons[i]->SetLayer(4);
				m_icons[i]->SetSize(&g_unk0x55e648);
				m_pShadowOverlays[i] = g_overlayManager.GetOverlay((const sOverlaySpriteDesc*) &desc);
				m_pShadowOverlays[i]->SetLayer(3);
				m_pShadowOverlays[i]->SetSize(&g_unk0x55e648);
				sGfColour shadow(0, 0, 0, 0x80);
				m_pShadowOverlays[i]->SetColour((unsigned int*) &shadow);
			}
			created++;
		}
	}

	if (p_fade == 0 && created > 0) {
		desc.m_unk0x44 = 1;
		if (m_icons[6] == 0) {
			m_icons[6] = g_overlayManager.GetOverlay((const sOverlaySpriteDesc*) &desc);
			m_icons[6]->SetLayer(2);
			m_icons[6]->SetPosition(&CircularThingPos);
			m_icons[6]->SetSize(&CircularThingSize);
			FUN_inline_SetTemplate(m_icons[6], entries->FUN_inline_Entry(249));
		}
		if (m_pShadowOverlays[6] == 0) {
			m_pShadowOverlays[6] = g_overlayManager.GetOverlay((const sOverlaySpriteDesc*) &desc);
			m_pShadowOverlays[6]->SetLayer(1);
			sVec2 pos = CircularThingPos;
			sVec2 offset = CircularThingSize;
			offset.m_x = CircularThingShadowOffsetMult.m_x * CircularThingSize.m_x;
			offset.m_y *= CircularThingShadowOffsetMult.m_y;
			pos.m_x = CircularThingPos.m_x + offset.m_x;
			pos.m_y += offset.m_y;
			m_pShadowOverlays[6]->SetPosition(&pos);
			m_pShadowOverlays[6]->SetSize(&CircularThingSize);
			sGfColour shadow(0, 0, 0, 0x80);
			m_pShadowOverlays[6]->SetColour((unsigned int*) &shadow);
			FUN_inline_SetTemplate(m_pShadowOverlays[6], entries->FUN_inline_Entry(249));
		}
	}
}

// Frees the sprites: p_centre the centre icon and its shadow, p_main the main set, p_fade the
// fading set.
// FUNCTION: LEGORACERS2 0x4126e0
void cCircularThing::ReturnOverlays(int p_centre, int p_main, int p_fade)
{
	if (p_centre) {
		if (m_pShadowOverlays[6]) {
			m_pShadowOverlays[6]->Free();
			m_pShadowOverlays[6] = 0;
		}
		if (m_icons[6]) {
			m_icons[6]->Free();
			m_icons[6] = 0;
		}
	}
	for (int i = 5; i >= 0; i--) {
		if (p_fade) {
			if (m_pFadeShadowOverlays[i]) {
				m_pFadeShadowOverlays[i]->Free();
				m_pFadeShadowOverlays[i] = 0;
			}
			if (m_pFadeOverlays[i]) {
				m_pFadeOverlays[i]->Free();
				m_pFadeOverlays[i] = 0;
			}
		}
		if (p_main) {
			if (m_pShadowOverlays[i]) {
				m_pShadowOverlays[i]->Free();
				m_pShadowOverlays[i] = 0;
			}
			if (m_icons[i]) {
				m_icons[i]->Free();
				m_icons[i] = 0;
			}
		}
	}
}

// match-only: the x store goes through an inline so size.m_x has no plain reference before the shadow
// offset (its symbol id then lands above the globals: FX-N1/N3 operand order at line 448)
inline void FUN_inline_Vec2SetX(sVec2& p_v, float p_x)
{
	p_v.m_x = p_x;
}

/// FUNCTION: LEGORACERS2 0x412770
void cCircularThing::FUN_00412770(float p_time)
{
	if (m_enabled && m_TexturesLoaded) {
		cMenuManager* frontEnd = g_unk0x5544a8;
		eMenuType selection = frontEnd->m_target;
		int entry = frontEnd->m_depth;
		int idx;
		if (entry == 0) {
			idx = -1;
		}
		else {
			idx = frontEnd->Selected(entry);
		}

		if (selection != m_CurrMenuType) {
			m_fading = 1;
			m_FadeTimer = c_unk0x52fa2c;
			SetUpFadeIcons(m_CurrMenuType);
			m_PrevNumIconsActive = m_mode;
			m_mode = SetUpIconsForMenu(selection);
			m_angle = m_IconAngles[idx];
			m_PulseTimer = 0;
			m_CurrMenuType = selection;
		}

		unsigned char alpha = 0;
		if (m_fading) {
			m_FadeTimer = m_FadeTimer - p_time;
			if (m_FadeTimer <= 0.0f) {
				m_fading = 0;
				int show = 0;
				if (m_mode == 0) {
					show = 1;
				}
				ReturnOverlays(show, 0, 1);
			}
			int fade = FUN_inline_MenuFloatToInt(1.0f / c_unk0x52fa2c * m_FadeTimer * 255.0f);
			alpha = (unsigned char) fade;
			for (int i = 0; i < 6; i++) {
				if (m_pFadeOverlays[i]) {
					m_pFadeOverlays[i]->SetAlpha((unsigned char) fade);
				}
				if (m_pFadeShadowOverlays[i]) {
					m_pFadeShadowOverlays[i]->SetAlpha((unsigned char) (alpha >> 1));
				}
			}
			if (m_PrevNumIconsActive > 0 && m_mode == 0) {
				if (m_icons[6]) {
					m_icons[6]->SetAlpha((unsigned char) fade);
				}
				if (m_pShadowOverlays[6]) {
					m_pShadowOverlays[6]->SetAlpha((unsigned char) (alpha >> 1));
				}
			}
		}

		if (m_mode) {
			if (idx >= 0 && idx <= 5) {
				int k = idx;
				float v = m_IconAngles[idx];
				while (v < 0.0f) {
					k++;
					if (k > 5) {
						k = 0;
					}
					if (k == idx) {
						break;
					}
					v = m_IconAngles[k];
				}
				idx = k;
				if (m_IconAngles[k] >= 0.0f) {
					m_target = m_IconAngles[k];
				}
			}

			float diff = m_target - m_angle;
			float away = FUN_inline_AbsBits(diff);
			if (away > c_pi) {
				away = (c_pi + c_pi) - away;
			}

			int moving;
			float scale;
			if (away <= 0.01f) {
				moving = 0;
			}
			else {
				float step = g_unk0x55e650 * p_time;
				moving = 1;
				if (away < FUN_inline_AbsBits(step)) {
					m_angle = m_target;
				}
				else {
					float target = m_target;
					if (target < m_angle) {
						do {
							target = (c_pi + c_pi) + target;
						} while (target < m_angle);
					}
					float dir;
					if (target - m_angle < c_pi) {
						dir = 1.0f;
					}
					else {
						dir = -1.0f;
					}
					float angle = dir * step + m_angle;
					m_angle = angle;
					if (angle < 0.0f) {
						m_angle = (c_pi + c_pi) + angle;
					}
					if ((c_pi + c_pi) < m_angle) {
						m_angle = m_angle - (c_pi + c_pi);
					}
				}
			}

			m_PulseTimer = m_PulseTimer - p_time;
			if (m_PulseTimer <= 0.0f) {
				if (moving) {
					m_PulsingIcon = -1;
					m_PulseTimer = 0;
				}
				else {
					m_PulsingIcon = idx;
					m_PulseTimer = c_unk0x52fa48 + c_unk0x52fa48;
				}
			}

			for (int i = 0; i < 6; i++) {
				if (m_IconAngles[i] >= 0.0f) {
					sVec2 pos;
					CalcIconPos(m_angle - m_IconAngles[i], &pos, &scale);
					m_icons[i]->SetPosition(&pos);
					if (i == m_PulsingIcon) {
						float t;
						if (m_PulseTimer > c_unk0x52fa48) {
							t = (c_unk0x52fa48 + c_unk0x52fa48) - m_PulseTimer;
						}
						else {
							t = m_PulseTimer;
						}
						scale = (((c_unk0x52fa4c - 1.0f) / c_unk0x52fa48) * t + 1.0f) * scale;
					}
					sVec2 size = g_unk0x55e648;
					FUN_inline_Vec2SetX(size, g_unk0x55e648.m_x * scale);
					size.m_y = size.m_y * scale;
					m_icons[i]->SetSize(&size);
					unsigned char a;
					if (m_fading) {
						a = (unsigned char) (255 - alpha);
					}
					else {
						a = 255;
					}
					m_icons[i]->SetAlpha(a);
					sVec2 off = size;
					float ox = off.m_x;
					off.m_x = ox * CircularThingShadowOffsetMult.m_x;
					float my = CircularThingShadowOffsetMult.m_y;
					off.m_y = my * off.m_y;
					pos += off;
					m_pShadowOverlays[i]->SetPosition(&pos);
					m_pShadowOverlays[i]->SetSize(&size);
					m_pShadowOverlays[i]->SetAlpha((unsigned char) (a >> 1));
				}
			}

			if (m_fading && m_PrevNumIconsActive == 0) {
				unsigned char a = (unsigned char) (255 - alpha);
				m_icons[6]->SetAlpha(a);
				m_pShadowOverlays[6]->SetAlpha((unsigned char) (a >> 1));
				return;
			}
			m_icons[6]->SetAlpha(0xff);
			m_pShadowOverlays[6]->SetAlpha(0x80);
		}
	}
}

// Position and scale of the icon at p_angle on the ring.
// FUNCTION: LEGORACERS2 0x412ca0
void cCircularThing::CalcIconPos(float p_angle, sVec2* p_pos, float* p_scale)
{
	float twoPi = c_pi + c_pi;
	if (p_angle < 0.0f) {
		do {
			p_angle = p_angle + twoPi;
		} while (p_angle < 0.0f);
	}
	if (p_angle > twoPi) {
		do {
			p_angle = p_angle - twoPi;
		} while (p_angle > twoPi);
	}
	float s1 = (float) sin((p_angle + g_unk0x55e63c) - c_pi * 0.5f);
	float ns = -((float) sin(p_angle + g_unk0x55e63c) * c_unk0x52fa3c);
	p_pos->m_x = (g_unk0x55e628.m_x * s1 + g_unk0x55e640.m_x * ns) * c_unk0x52fa38;
	p_pos->m_y = (g_unk0x55e628.m_y * s1 + g_unk0x55e640.m_y * ns) * c_unk0x52fa38;
	p_pos->m_x = CircularThingPos.m_x + p_pos->m_x;
	p_pos->m_y = CircularThingPos.m_y + p_pos->m_y;
	p_pos->m_x = g_unk0x55e630.m_x + p_pos->m_x;
	p_pos->m_y = g_unk0x55e630.m_y + p_pos->m_y;
	float s3 = (float) sin(c_pi * 0.5f + p_angle);
	if (s3 > 0.0f) {
		*p_scale = c_unk0x52fa40 * s3 + 1.0f;
	}
	else {
		*p_scale = c_unk0x52fa44 * s3 + 1.0f;
	}
}

// Copies the sprites of the main set into the fading set (position, size and picture), so that
// the old icons can be faded out while the new ones appear.
// FUNCTION: LEGORACERS2 0x412dd0
void cCircularThing::SetUpFadeIcons(eMenuType p_old)
{
	if (p_old != tMenuTypeInvalid) {
		GrabOverlays(1);
		for (int i = 0; i < 6; i++) {
			if (m_IconAngles[i] >= 0.0f) {
				sVec2 size;
				m_icons[i]->GetSize(&size);
				m_pFadeOverlays[i]->SetSize(&size);
				sVec2 pos = m_icons[i]->m_desc.m_rect[0];
				sVec2 half = size;
				half *= 0.5f;
				pos += half;
				m_pFadeOverlays[i]->SetPosition(&pos);
				FUN_inline_SetTemplate(m_pFadeOverlays[i], (sSpriteTexEntry*) &m_icons[i]->m_desc.m_mat.m_texture);
				m_pFadeShadowOverlays[i]->SetSize(&size);
				sVec2 offset = size;
				offset.m_x *= CircularThingShadowOffsetMult.m_x;
				offset.m_y *= CircularThingShadowOffsetMult.m_y;
				pos += offset;
				m_pFadeShadowOverlays[i]->SetPosition(&pos);
				FUN_inline_SetTemplate(m_pFadeShadowOverlays[i], (sSpriteTexEntry*) &m_icons[i]->m_desc.m_mat.m_texture);
			}
		}
	}
}

// FUNCTION: LEGORACERS2 0x412f20
void cCircularThing::SwitchOnOff(int p_enable)
{
	m_enabled = p_enable;
	if (p_enable == 0) {
		ReturnOverlays(1, 1, 1);
		m_fading = 0;
		m_CurrMenuType = tMenuTypeInvalid;
		m_mode = 0;
		m_PrevNumIconsActive = 0;
	}
}

// Builds the main set for a mode (the frontend's selection) and returns the number of icons it
// shows. The icons are spread evenly over the ring, an icon id of -1 leaves a gap that is skipped.
// FUNCTION: LEGORACERS2 0x412f70
int cCircularThing::SetUpIconsForMenu(eMenuType p_mode)
{
	int count = 0;
	int ids[6];
	int i;
	for (i = 0; i < 6; i++) {
		ids[i] = -1;
	}

	switch (p_mode) {
	case 1:
		ids[0] = 0xfa;
		ids[1] = 0xfb;
		ids[2] = 0xfc;
		ids[3] = 0xfd;
		ids[4] = 0xfe;
		ids[5] = 0x10b;
		count = 6;
		break;
	case 2:
		count = 6;
		ids[0] = 0xff;
		ids[1] = 0x100;
		ids[2] = 0x101;
		ids[3] = 0x102;
		ids[4] = 0x103;
		ids[5] = 0x10b;
		break;
	default:
		break;
	case 0x13:
	case 0x15:
		count = 4;
		ids[0] = 0x100;
		ids[1] = 0x105;
		ids[2] = 0x104;
		ids[5] = 0x10b;
		break;
	case 0x1b:
		count = 6;
		ids[0] = 0x106;
		ids[3] = 0x107;
		ids[1] = 0x108;
		ids[2] = 0x109;
		ids[4] = 0x10a;
		ids[5] = 0x10b;
		break;
	}

	int gaps = 0;
	for (i = 0; i < 6; i++) {
		if (ids[i] == -1) {
			gaps++;
			m_IconAngles[i] = -1.0f;
		}
		else {
			m_IconAngles[i] = ((c_pi + c_pi) / (float) count) * (float) (i - gaps);
		}
	}

	ReturnOverlays(0, 1, 0);
	GrabOverlays(0);
	sUnk0x554488* entries = g_unk0x554488;
	for (i = 0; i < 6; i++) {
		if (m_IconAngles[i] != -1.0f) {
			if (m_icons[i]) {
				FUN_inline_SetTemplate(m_icons[i], entries->FUN_inline_Entry(ids[i]));
			}
			if (m_pShadowOverlays[i]) {
				FUN_inline_SetTemplate(m_pShadowOverlays[i], entries->FUN_inline_Entry(ids[i]));
			}
			if (m_icons[i]) {
				sVec2 centre(0.5f, 0.5f);
				m_icons[i]->SetPosition(&centre);
				sVec2 size(0.2f, 0.2f);
				m_icons[i]->SetSize(&size);
			}
		}
	}
	return count;
}
