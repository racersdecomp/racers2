#include "maths.h"
#include "gfmenuc.h"

#include "engineconsts.h"
#include "textbox.h"
#include "unk5544a8.h"

#include <math.h>

// Compilation unit 0x4120c0 - 0x4131b0. 0x4120c0 / 0x4120d0 is the maths.h initialiser of this
// unit's g_twoPi (0x55e638); the other dynamic initialisers below each build one of the layout
// constants of the ring (a pair of floats as an sVec2, or one float).

extern const float g_unk0x52f3bc; // 0.01 (shared pool, defined in stubs_v7.cpp)

// Rounds with the FPU's current rounding mode (a hand-written fistp, as in collisiongrid.cpp).
inline int FUN_inline_MenuFloatToInt(float p_f)
{
	int i;
	__asm fld p_f
	__asm fistp i
	return i;
}

// 0x52fa20 is this unit's pi (maths.h), 0x52fa24 and 0x52fa28 are the usual 2.237 and 3.6.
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
// GLOBAL: LEGORACERS2 0x52fa54
const float c_unk0x52fa54 = 0.703f;
// GLOBAL: LEGORACERS2 0x52fa58
const float c_unk0x52fa58 = 0.684f;
// GLOBAL: LEGORACERS2 0x52fa5c
const float c_unk0x52fa5c = 0.167f;
// GLOBAL: LEGORACERS2 0x52fa60
const float c_unk0x52fa60 = 0.125f;
// GLOBAL: LEGORACERS2 0x52fa64
const float c_unk0x52fa64 = 0.766f;
// GLOBAL: LEGORACERS2 0x52fa68
const float c_unk0x52fa68 = 0.6428f;
// GLOBAL: LEGORACERS2 0x52fa6c
const float c_unk0x52fa6c = -0.6428f;
// GLOBAL: LEGORACERS2 0x52fa70
const float c_unk0x52fa70 = 1.5f;

// Layout of the ring on the screen (screen fractions). The names are guesses.
// 0x4120e0 / 0x4120f0: the centre of the ring.
// GLOBAL: LEGORACERS2 0x55e610
sVec2 g_unk0x55e610(0.425f, c_unk0x52fa34 + c_unk0x52fa50);

// 0x412110 / 0x412120: size of the centre icon.
// GLOBAL: LEGORACERS2 0x55e618
sVec2 g_unk0x55e618(c_unk0x52fa30 * c_unk0x52fa58, c_unk0x52fa30 * c_unk0x52fa54);

// 0x412150 / 0x412160: size of an icon.
// GLOBAL: LEGORACERS2 0x55e648
sVec2 g_unk0x55e648(c_unk0x52fa30 * c_unk0x52fa60, c_unk0x52fa30 * c_unk0x52fa5c);

// 0x412190 / 0x4121a0: offset of the ring.
// GLOBAL: LEGORACERS2 0x55e630
sVec2 g_unk0x55e630(0.0205f, -0.0169f);

// 0x4121c0 / 0x4121d0: x axis of the ring.
// GLOBAL: LEGORACERS2 0x55e628
sVec2 g_unk0x55e628(c_unk0x52fa30 * c_unk0x52fa68, c_unk0x52fa30 * c_unk0x52fa64);

// 0x4121c0 / 0x412210: y axis of the ring.
// GLOBAL: LEGORACERS2 0x55e640
sVec2 g_unk0x55e640(c_unk0x52fa30 * c_unk0x52fa64, c_unk0x52fa30 * c_unk0x52fa6c);

// 0x412240 / 0x412250: angle of the first icon.
// GLOBAL: LEGORACERS2 0x55e63c
float g_unk0x55e63c = g_pi * g_unk0x52f408;

// 0x412270 / 0x412280: how fast the ring turns.
// GLOBAL: LEGORACERS2 0x55e650
float g_unk0x55e650 = g_pi * c_unk0x52fa70;

// 0x4122a0 / 0x4122b0: offset of the shadows.
// GLOBAL: LEGORACERS2 0x55e620
sVec2 g_unk0x55e620(0.015f, 0.04f);

// The frontend object at 0x5544a8 (not decompiled): its selection and a table of entries.
inline int FUN_inline_FrontEndInt(int p_offset)
{
	return *(int*) ((char*) g_unk0x5544a8 + p_offset);
}

// Sets the five dwords of a sprite's texture and uv rectangle from a template.
inline void FUN_inline_SetTemplate(sOverlaySprite* p_sprite, const sTextBoxSpriteTemplate* p_template)
{
	*(sTextBoxSpriteTemplate*) &p_sprite->m_desc.m_texture = *p_template;
}

inline sTextBoxSpriteTemplate* FUN_inline_Template(int p_index)
{
	return (sTextBoxSpriteTemplate*) ((char*) g_unk0x554488 + 4) + p_index;
}

// FUNCTION: LEGORACERS2 0x4122d0
cGfMenuC::cGfMenuC()
{
	int i;
	for (i = 0; i < 7; i++) {
		m_icons[i] = 0;
		m_shadows[i] = 0;
	}
	for (i = 0; i < 6; i++) {
		m_fadeIcons[i] = 0;
		m_fadeShadows[i] = 0;
	}
}

// FUNCTION: LEGORACERS2 0x412300
void cGfMenuC::FUN_00412300()
{
	m_loaded = 0;
	m_enabled = 0;
	m_mode = 0;
	m_prevMode = 0;
	m_angle = 0;
	m_target = 0;
	m_selection = -1;
	m_blink = -1;
	m_blinkTimer = 0;
	m_fading = 0;
	for (int i = 0; i < 6; i++) {
		m_angles[i] = -1.0f;
	}
}

// FUNCTION: LEGORACERS2 0x412360
void cGfMenuC::FUN_00412360()
{
	FUN_004126e0(1, 1, 1);
	if (m_loaded) {
		((cGmObj0x90*) g_unk0x554488)->FUN_00437350();
		m_loaded = 0;
	}
}

// FUNCTION: LEGORACERS2 0x412390
void cGfMenuC::FUN_00412390()
{
	if (!m_loaded) {
		m_loaded = 1;
		((cGmObj0x90*) g_unk0x554488)->FUN_00436f50();
	}
}

// FUNCTION: LEGORACERS2 0x4123b0
void cGfMenuC::FUN_004123b0()
{
	FUN_004126e0(1, 1, 1);
	if (m_loaded) {
		m_loaded = 0;
		((cGmObj0x90*) g_unk0x554488)->FUN_00437350();
	}
}

// Creates the sprites of the icons that have an angle. p_fade 0: the main set (and the centre icon
// and its shadow); 1: the fading copy.
// FUNCTION: LEGORACERS2 0x4123e0
void cGfMenuC::FUN_004123e0(int p_fade)
{
	cTextBoxResources* resources = g_unk0x554488;
	sOverlaySpriteDesc desc;
	desc.m_color = 0xffffffff;
	desc.m_rect[0] = sVec2(0.0f, 0.0f);
	desc.m_rect[1] = sVec2(0.0f, 0.0f);
	desc.m_clip[0] = sVec2(0.0f, 0.0f);
	desc.m_clip[1] = sVec2(1.0f, 1.0f);
	desc.m_unk0x40 = 0;
	desc.m_unk0x44 = 7;
	desc.m_mode = 1;
	desc.m_viewport = 0;
	desc.m_layer = 0;

	int created = 0;
	for (int i = 0; i < 6; i++) {
		if (m_angles[i] >= g_unk0x52f2f0) {
			if (p_fade == 0) {
				m_icons[i] = g_overlayManager.FUN_004b33b0(&desc);
				m_icons[i]->FUN_004b3070(4);
				m_icons[i]->FUN_004b2f30(&g_unk0x55e648);
				m_shadows[i] = g_overlayManager.FUN_004b33b0(&desc);
				m_shadows[i]->FUN_004b3070(3);
				m_shadows[i]->FUN_004b2f30(&g_unk0x55e648);
				unsigned int shadow = 0x80000000;
				m_shadows[i]->FUN_004b3040(&shadow);
			}
			else {
				m_fadeIcons[i] = g_overlayManager.FUN_004b33b0(&desc);
				m_fadeIcons[i]->FUN_004b3070(4);
				m_fadeIcons[i]->FUN_004b2f30(&g_unk0x55e648);
				m_fadeShadows[i] = g_overlayManager.FUN_004b33b0(&desc);
				m_fadeShadows[i]->FUN_004b3070(3);
				m_fadeShadows[i]->FUN_004b2f30(&g_unk0x55e648);
				unsigned int shadow = 0x80000000;
				m_fadeShadows[i]->FUN_004b3040(&shadow);
			}
			created++;
		}
	}

	if (p_fade == 0 && created > 0) {
		desc.m_unk0x44 = 1;
		if (m_icons[6] == 0) {
			m_icons[6] = g_overlayManager.FUN_004b33b0(&desc);
			m_icons[6]->FUN_004b3070(2);
			m_icons[6]->FUN_004b2e40(&g_unk0x55e610);
			m_icons[6]->FUN_004b2f30(&g_unk0x55e618);
			FUN_inline_SetTemplate(m_icons[6], (sTextBoxSpriteTemplate*) ((char*) resources + 0x1378));
		}
		if (m_shadows[6] == 0) {
			m_shadows[6] = g_overlayManager.FUN_004b33b0(&desc);
			m_shadows[6]->FUN_004b3070(1);
			sVec2 size = g_unk0x55e618;
			sVec2 pos;
			pos.m_x = g_unk0x55e610.m_x + g_unk0x55e618.m_x * g_unk0x55e620.m_x;
			pos.m_y = g_unk0x55e610.m_y + g_unk0x55e620.m_y * g_unk0x55e618.m_y;
			m_shadows[6]->FUN_004b2e40(&pos);
			m_shadows[6]->FUN_004b2f30(&size);
			unsigned int shadow = 0x80000000;
			m_shadows[6]->FUN_004b3040(&shadow);
			FUN_inline_SetTemplate(m_shadows[6], (sTextBoxSpriteTemplate*) ((char*) resources + 0x1378));
		}
	}
}

// Frees the sprites: p_centre the centre icon and its shadow, p_main the main set, p_fade the
// fading set.
// FUNCTION: LEGORACERS2 0x4126e0
void cGfMenuC::FUN_004126e0(int p_centre, int p_main, int p_fade)
{
	if (p_centre) {
		if (m_shadows[6]) {
			m_shadows[6]->FUN_004b2e00();
			m_shadows[6] = 0;
		}
		if (m_icons[6]) {
			m_icons[6]->FUN_004b2e00();
			m_icons[6] = 0;
		}
	}
	for (int i = 5; i >= 0; i--) {
		if (p_fade) {
			if (m_fadeShadows[i]) {
				m_fadeShadows[i]->FUN_004b2e00();
				m_fadeShadows[i] = 0;
			}
			if (m_fadeIcons[i]) {
				m_fadeIcons[i]->FUN_004b2e00();
				m_fadeIcons[i] = 0;
			}
		}
		if (p_main) {
			if (m_shadows[i]) {
				m_shadows[i]->FUN_004b2e00();
				m_shadows[i] = 0;
			}
			if (m_icons[i]) {
				m_icons[i]->FUN_004b2e00();
				m_icons[i] = 0;
			}
		}
	}
}

// FUNCTION: LEGORACERS2 0x412770
void cGfMenuC::FUN_00412770(float p_time)
{
	if (m_enabled && m_loaded) {
		int selection = FUN_inline_FrontEndInt(0x1a0);
		int entry = FUN_inline_FrontEndInt(0x198);
		int idx;
		if (entry == 0) {
			idx = -1;
		}
		else {
			idx = FUN_inline_FrontEndInt((entry * 5 + 0x14) * 4);
		}

		if (selection != m_selection) {
			m_fading = 1;
			m_fadeTimer = c_unk0x52fa2c;
			FUN_00412dd0(m_selection);
			m_prevMode = m_mode;
			m_mode = FUN_00412f70(selection);
			m_angle = m_angles[idx];
			m_blinkTimer = 0;
			m_selection = selection;
		}

		unsigned char alpha = 0;
		if (m_fading) {
			m_fadeTimer = m_fadeTimer - p_time;
			if (m_fadeTimer <= g_unk0x52f2f0) {
				m_fading = 0;
				FUN_004126e0(m_mode == 0, 0, 1);
			}
			int fade = FUN_inline_MenuFloatToInt(g_unk0x52f2d0 / c_unk0x52fa2c * m_fadeTimer * g_unk0x52f89c);
			alpha = (unsigned char) fade;
			for (int i = 0; i < 6; i++) {
				if (m_fadeIcons[i]) {
					m_fadeIcons[i]->FUN_004b3050((unsigned char) fade);
				}
				if (m_fadeShadows[i]) {
					m_fadeShadows[i]->FUN_004b3050((unsigned char) (alpha >> 1));
				}
			}
			if (m_prevMode > 0 && m_mode == 0) {
				if (m_icons[6]) {
					m_icons[6]->FUN_004b3050((unsigned char) fade);
				}
				if (m_shadows[6]) {
					m_shadows[6]->FUN_004b3050((unsigned char) (alpha >> 1));
				}
			}
		}

		if (m_mode) {
			if (idx >= 0 && idx <= 5) {
				int k = idx;
				float v = m_angles[idx];
				while (v < g_unk0x52f2f0) {
					k++;
					if (k > 5) {
						k = 0;
					}
					if (k == idx) {
						break;
					}
					v = m_angles[k];
				}
				idx = k;
				if (m_angles[k] >= g_unk0x52f2f0) {
					m_target = m_angles[k];
				}
			}

			float diff = m_target - m_angle;
			float away = (float) fabs(diff);
			if (g_pi < away) {
				away = (g_pi + g_pi) - away;
			}

			int moving;
			float scale;
			if (away <= g_unk0x52f3bc) {
				moving = 0;
			}
			else {
				float step = g_unk0x55e650 * p_time;
				moving = 1;
				if ((float) fabs(step) >= away) {
					m_angle = m_target;
				}
				else {
					float target = m_target;
					if (target < m_angle) {
						do {
							target = (g_pi + g_pi) + target;
						} while (target < m_angle);
					}
					float dir;
					if (g_pi <= target - m_angle) {
						dir = g_unk0x52f2d4;
					}
					else {
						dir = g_unk0x52f2d0;
					}
					float angle = dir * step + m_angle;
					m_angle = angle;
					if (angle < g_unk0x52f2f0) {
						m_angle = (g_pi + g_pi) + angle;
					}
					if ((g_pi + g_pi) < m_angle) {
						m_angle = m_angle - (g_pi + g_pi);
					}
				}
			}

			m_blinkTimer = m_blinkTimer - p_time;
			if (m_blinkTimer <= g_unk0x52f2f0) {
				if (moving) {
					m_blink = -1;
					m_blinkTimer = 0;
				}
				else {
					m_blink = idx;
					m_blinkTimer = c_unk0x52fa48 + c_unk0x52fa48;
				}
			}

			for (int i = 0; i < 6; i++) {
				if (m_angles[i] >= g_unk0x52f2f0) {
					sVec2 pos;
					FUN_00412ca0(m_angle - m_angles[i], &pos, &scale);
					m_icons[i]->FUN_004b2e40(&pos);
					if (i == m_blink) {
						float t;
						if (m_blinkTimer <= c_unk0x52fa48) {
							t = m_blinkTimer;
						}
						else {
							t = (c_unk0x52fa48 + c_unk0x52fa48) - m_blinkTimer;
						}
						scale = (((c_unk0x52fa4c - g_unk0x52f2d0) / c_unk0x52fa48) * t + g_unk0x52f2d0) * scale;
					}
					sVec2 size(g_unk0x55e648.m_x * scale, g_unk0x55e648.m_y * scale);
					m_icons[i]->FUN_004b2f30(&size);
					unsigned char a;
					if (m_fading) {
						a = (unsigned char) (255 - alpha);
					}
					else {
						a = 255;
					}
					m_icons[i]->FUN_004b3050(a);
					pos.m_x = pos.m_x + size.m_x * g_unk0x55e620.m_x;
					pos.m_y = pos.m_y + g_unk0x55e620.m_y * size.m_y;
					m_shadows[i]->FUN_004b2e40(&pos);
					m_shadows[i]->FUN_004b2f30(&size);
					m_shadows[i]->FUN_004b3050((unsigned char) (a >> 1));
				}
			}

			if (m_fading && m_prevMode == 0) {
				unsigned char a = (unsigned char) (255 - alpha);
				m_icons[6]->FUN_004b3050(a);
				m_shadows[6]->FUN_004b3050((unsigned char) (a >> 1));
				return;
			}
			m_icons[6]->FUN_004b3050(0xff);
			m_shadows[6]->FUN_004b3050(0x80);
		}
	}
}

// Position and scale of the icon at p_angle on the ring.
// FUNCTION: LEGORACERS2 0x412ca0
void cGfMenuC::FUN_00412ca0(float p_angle, sVec2* p_pos, float* p_scale)
{
	float twoPi = g_pi + g_pi;
	float a = p_angle;
	if (a < g_unk0x52f2f0) {
		do {
			a = a + twoPi;
		} while (a < g_unk0x52f2f0);
	}
	if (twoPi < a) {
		do {
			a = a - twoPi;
		} while (twoPi < a);
	}
	float s1 = (float) sin((a + g_unk0x55e63c) - g_pi * g_unk0x52f408);
	float s2 = (float) sin(a + g_unk0x55e63c) * c_unk0x52fa3c;
	p_pos->m_x = (g_unk0x55e628.m_x * s1 + g_unk0x55e640.m_x * -s2) * c_unk0x52fa38;
	p_pos->m_y = (g_unk0x55e628.m_y * s1 + g_unk0x55e640.m_y * -s2) * c_unk0x52fa38;
	p_pos->m_x = g_unk0x55e610.m_x + p_pos->m_x;
	p_pos->m_y = g_unk0x55e610.m_y + p_pos->m_y;
	p_pos->m_x = g_unk0x55e630.m_x + p_pos->m_x;
	p_pos->m_y = g_unk0x55e630.m_y + p_pos->m_y;
	float s3 = (float) sin(g_pi * g_unk0x52f408 + a);
	if (g_unk0x52f2f0 < s3) {
		*p_scale = c_unk0x52fa40 * s3 + g_unk0x52f2d0;
	}
	else {
		*p_scale = c_unk0x52fa44 * s3 + g_unk0x52f2d0;
	}
}

// Copies the sprites of the main set into the fading set (position, size and picture), so that
// the old icons can be faded out while the new ones appear.
// FUNCTION: LEGORACERS2 0x412dd0
void cGfMenuC::FUN_00412dd0(int p_old)
{
	if (p_old != -1) {
		FUN_004123e0(1);
		for (int i = 0; i < 6; i++) {
			if (m_angles[i] >= g_unk0x52f2f0) {
				sOverlaySprite* icon = m_icons[i];
				sVec2 size;
				icon->FUN_004b2fb0(&size);
				m_fadeIcons[i]->FUN_004b2f30(&size);
				sVec2 half(size.m_x * g_unk0x52f408, size.m_y * g_unk0x52f408);
				sVec2 pos(icon->m_desc.m_rect[0].m_x, icon->m_desc.m_rect[0].m_y);
				pos.m_y = pos.m_y + half.m_y;
				pos.m_x = pos.m_x + half.m_x;
				m_fadeIcons[i]->FUN_004b2e40(&pos);
				FUN_inline_SetTemplate(m_fadeIcons[i], (sTextBoxSpriteTemplate*) &icon->m_desc.m_texture);
				m_fadeShadows[i]->FUN_004b2f30(&size);
				sVec2 offset(g_unk0x55e620.m_x * size.m_x, g_unk0x55e620.m_y * size.m_y);
				pos.m_y = pos.m_y + offset.m_y;
				pos.m_x = pos.m_x + offset.m_x;
				m_fadeShadows[i]->FUN_004b2e40(&pos);
				FUN_inline_SetTemplate(m_fadeShadows[i], (sTextBoxSpriteTemplate*) &icon->m_desc.m_texture);
			}
		}
	}
}

// FUNCTION: LEGORACERS2 0x412f20
void cGfMenuC::FUN_00412f20(int p_enable)
{
	m_enabled = p_enable;
	if (p_enable == 0) {
		FUN_004126e0(1, 1, 1);
		m_fading = 0;
		m_selection = -1;
		m_mode = 0;
		m_prevMode = 0;
	}
}

// Builds the main set for a mode (the frontend's selection) and returns the number of icons it
// shows. The icons are spread evenly over the ring, an icon id of -1 leaves a gap that is skipped.
// FUNCTION: LEGORACERS2 0x412f70
int cGfMenuC::FUN_00412f70(int p_mode)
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
			m_angles[i] = -1.0f;
		}
		else {
			m_angles[i] = ((g_pi + g_pi) / (float) count) * (float) (i - gaps);
		}
	}

	FUN_004126e0(0, 1, 0);
	FUN_004123e0(0);
	for (i = 0; i < 6; i++) {
		if (m_angles[i] != -1.0f) {
			if (m_icons[i]) {
				FUN_inline_SetTemplate(m_icons[i], FUN_inline_Template(ids[i]));
			}
			if (m_shadows[i]) {
				FUN_inline_SetTemplate(m_shadows[i], FUN_inline_Template(ids[i]));
			}
			if (m_icons[i]) {
				sVec2 centre(0.5f, 0.5f);
				m_icons[i]->FUN_004b2e40(&centre);
				sVec2 size(0.2f, 0.2f);
				m_icons[i]->FUN_004b2f30(&size);
			}
		}
	}
	return count;
}
