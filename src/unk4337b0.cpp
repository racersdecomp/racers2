// This unit's pi (maths.h's g_pi is made an alias of it: one copy in .rdata, rule D3).
// GLOBAL: LEGORACERS2 0x5309ac
static const float c_pi = 3.1415927f;
#define LR2_UNIT_PI c_pi

#include "unk4337b0.h"
#include "pausemode.h"
#include "spritedescv.h"

// Static initialisers: 0x4337b0/0x4337c0 (2 pi, from maths.h), 0x4337d0/0x4337e0, 0x433800/0x433810,
// 0x433830/0x433840, 0x433860/0x433870 and 0x433890/0x4338a0 (the layout constants below).

// Per-unit constants (loaded from this unit's .rdata, not folded).
// GLOBAL: LEGORACERS2 0x5309b8
const float g_unk0x5309b8 = 0.0f;
// GLOBAL: LEGORACERS2 0x5309bc
const float g_unk0x5309bc = 0.68f;
// GLOBAL: LEGORACERS2 0x5309c0
const float g_unk0x5309c0 = 0.015625f;
// GLOBAL: LEGORACERS2 0x5309c4
const float g_unk0x5309c4 = 0.01171875f;
// GLOBAL: LEGORACERS2 0x5309c8
const float g_unk0x5309c8 = 0.8489583f;
// GLOBAL: LEGORACERS2 0x5309cc
const float g_unk0x5309cc = 0.6770833f;
// GLOBAL: LEGORACERS2 0x5309d8
const float g_unk0x5309d8 = 0.15f;

// GLOBAL: LEGORACERS2 0x56be80
sVec2 g_unk0x56be80(0.029296875f, g_unk0x5309c8 + g_unk0x5309b8);

// GLOBAL: LEGORACERS2 0x56be60
sVec2 g_unk0x56be60(0.044921875f, 0.125f);

// GLOBAL: LEGORACERS2 0x56be78
sVec2 g_unk0x56be78(0.60546875f, g_unk0x5309cc + g_unk0x5309b8);

// GLOBAL: LEGORACERS2 0x56be68
sVec2 g_unk0x56be68(0.0625f, 0.0651041716f);

// GLOBAL: LEGORACERS2 0x56be58
sVec2 g_unk0x56be58(0.25f, 0.0416666679f);

// FUNCTION: LEGORACERS2 0x4338c0
cLoadingScreensManager::cLoadingScreensManager()
{
	int i;
	m_active = 0;
	m_unk0x04 = -1;
	m_unk0x08 = 0;
	m_time = 0;
	for (i = 0; i < 18; i++) {
		m_sprites[i] = 0;
	}
}

// FUNCTION: LEGORACERS2 0x4338f0
void cLoadingScreensManager::FUN_004338f0(int p_a)
{
	m_active = 1;
	if (p_a) {
		m_unk0x04 = -1;
	}
	else {
		m_unk0x04 = gpRaceData->m_unk0x0c;
	}
	((cUnk0x478bc0*) g_unk0x5544a0->m_unk0x58)->FUN_00478dd0(0, 0);
	m_unk0x08 = 0;
	m_time = 0;
	int i = 5;
	float* p = &m_level[0];
	do {
		cRandomFloat* r = &FUN_004b99b0()->m_float1;
		r->m_seed = r->m_mul * r->m_seed + r->m_add;
		union {
			unsigned int u;
			float f;
		} v;
		v.u = (r->m_mask & r->m_seed) | *(unsigned int*) &r->m_scale;
		float f = v.f - 1.0f;
		p[-5] = f;
		p[0] = f;
		p++;
		p[4] = 0;
		i--;
	} while (i != 0);
	g_unk0x554488->FUN_00437430(m_unk0x04);
	FUN_00433c50();
}

// FUNCTION: LEGORACERS2 0x4339a0
void cLoadingScreensManager::FUN_004339a0()
{
	m_active = 0;
	cOverlay** p = &m_sprites[17];
	int i = 18;
	do {
		if (*p) {
			(*p)->FUN_004b2e00();
			*p = 0;
		}
		p--;
		i--;
	} while (i != 0);
	g_unk0x554488->FUN_00437770(m_unk0x04);
}

// FUNCTION: LEGORACERS2 0x4339e0
void cLoadingScreensManager::FUN_004339e0(int p_paused)
{
	if (m_active) {
		float now = FUN_00434150();
		float dt;
		if (p_paused) {
			dt = 0;
		}
		else {
			dt = now - m_lastTime;
			if (dt <= 0.033333335f) {
				return;
			}
		}
		m_lastTime = now;
		m_time = dt + m_time;
		FUN_00433aa0(dt);
		FUN_00433fc0();
		if (((cUnk0x549dfcBarsView*) gpRenderer)->VTable0x0c() == 1) {
			g_unk0x554470->m_unk0x110->FUN_004ba280();
			g_overlayManager.FUN_004b3540(0);
			((cUnk0x549dfcBarsView*) gpRenderer)->VTable0x10();
			((cUnk0x549dfcBarsView*) gpRenderer)->VTable0x24();
			((cUnk0x549dfcBarsView*) gpRenderer)->VTable0x20(7);
		}
	}
}

inline float FUN_inline_RandomBits(cRandomFloat* p_r)
{
	union {
		unsigned int u;
		float f;
	} v;
	v.u = (p_r->m_mask & p_r->m_seed) | *(unsigned int*) &p_r->m_scale;
	return v.f;
}

inline float FUN_inline_RandomRange()
{
	return (FUN_inline_RandomOneToTwo(&FUN_004b99b0()->m_float1) - 1.0f) * g_unk0x5309d8 + 0.05f;
}

// FUNCTION: LEGORACERS2 0x433aa0
void cLoadingScreensManager::FUN_00433aa0(float p_dt)
{
	float* p = &m_target[0];
	int i = 5;
	float step;
	do {
		if (p[5] == p[0]) {
			step = FUN_inline_RandomRange();
			float sign;
			if (p[0] > 0.99f) {
				sign = -1.0f;
			}
			else {
				if (p[0] >= 0.01f) {
					cRandomInt* r = &FUN_004b99b0()->m_int1;
					r->m_seed = r->m_mul * r->m_seed + r->m_add;
					if (r->m_seed & 0x1000000) {
						sign = -1.0f;
						goto have_sign;
					}
				}
				sign = 1.0f;
			}
have_sign:
			step = sign * step;
			p[0] = step + p[0];
			if (p[0] > 1.0f) {
				float over = 1.0f - p[0];
				step = over + step;
				p[0] = 1.0f;
			}
			else if (p[0] < 0.0f) {
				step = step - p[0];
				p[0] = 0;
			}
			cRandomFloat* r = &FUN_004b99b0()->m_float1;
			r->m_seed = r->m_seed * r->m_mul + r->m_add;
			p[10] = step / ((FUN_inline_RandomBits(r) - 1.0f) * g_unk0x5309d8 + 0.05f);
		}
		float prod = p_dt * p[10];
		float diff = p[0] - p[5];
		if (FUN_inline_AbsBits(diff) < FUN_inline_AbsBits(prod)) {
			p[5] = p[0];
		}
		else {
			p[5] = prod + p[5];
		}
		p++;
		i--;
	} while (i != 0);
}

// FUNCTION: LEGORACERS2 0x433fc0
void cLoadingScreensManager::FUN_00433fc0()
{
	sVec2 a(g_unk0x56be80);
	m_sprites[4]->FUN_004b2e40(&a);
	a.m_x = g_unk0x56be60.m_x + a.m_x;
	sVec2 b(g_unk0x5309bc * m_unk0x08, g_unk0x56be60.m_y);
	m_sprites[5]->FUN_004b2e40(&a);
	m_sprites[5]->FUN_004b2f30(&b);
	a.m_x = b.m_x + a.m_x;
	m_sprites[6]->FUN_004b2e40(&a);
	for (int i = 0; i < 5; i++) {
		FUN_00434060(i, m_level[i]);
	}
}

// FUNCTION: LEGORACERS2 0x434060
void cLoadingScreensManager::FUN_00434060(int p_bar, float p_level)
{
	sVec2 b(g_unk0x56be68);
	sVec2 a(g_unk0x56be78);
	b.m_y = (g_unk0x56be68.m_y - g_unk0x5309c0) * p_level;
	a.m_x = (g_unk0x5309c4 + g_unk0x56be68.m_x) * p_bar + g_unk0x56be78.m_x;
	int idx = p_bar * 2 + 9;
	cOverlay* s = m_sprites[idx];
	a.m_y = a.m_y - b.m_y;
	s->FUN_004b2e40(&a);
	s->FUN_004b2f30(&b);
	sVec2 c(g_unk0x56be68.m_x, g_unk0x5309c0);
	sVec2 d(a);
	d.m_y = d.m_y - c.m_y;
	s = m_sprites[idx - 1];
	s->FUN_004b2e40(&d);
	s->FUN_004b2f30(&c);
}

// The current time; the pause object's member (cLoadingScreensManager and cLegoCheatDetector forward to it inline).
// FUNCTION: LEGORACERS2 0x434150
float cPauseMode::FUN_00434150()
{
	unsigned int sec;
	unsigned int usec;
	FUN_004b2960()->VTable0x0c(&sec, &usec);
	return (float) (int) (sec * 1000000 + usec) * 1e-6f;
}

// FUNCTION: LEGORACERS2 0x433c50
void cLoadingScreensManager::FUN_00433c50()
{
	sUnk0x554488* table = g_unk0x554488;
	sSpriteDescN desc;
	cOverlay* sprite;
	sVec2 pos;
	int i;

	// The four corner tiles of the background.
	desc.m_layer = 6;
	sVec2 half(0.5f, 0.5f);
	for (i = 0; i < 4; i++) {
		sprite = g_overlayManager.FUN_004b33b0((const sOverlaySpriteDesc*) &desc);
		m_sprites[i] = sprite;
		*(sSpriteTexEntry*) &sprite->m_desc.m_mat.m_texture = *table->FUN_inline_Entry(0x10e + i);
		int row = (i >> 1) & 1;
		pos.m_x = (float) (i & 1) * half.m_x;
		pos.m_y = (float) row * half.m_y;
		sprite->FUN_004b2e40(&pos);
		sprite->FUN_004b2f30(&half);
		sprite->FUN_004b2e20(1);
	}

	// The frame, its fill and its end.
	desc.m_layer = 7;
	for (i = 0; i < 3; i++) {
		sprite = g_overlayManager.FUN_004b33b0((const sOverlaySpriteDesc*) &desc);
		*(sSpriteTexEntry*) &sprite->m_desc.m_mat.m_texture = *table->FUN_inline_Entry(0x10e + 4 + i);
		m_sprites[4 + i] = sprite;
		sprite->FUN_004b2e40(&sVec2(0.0f, 0.0f));
		sprite->FUN_004b2f30(&g_unk0x56be60);
		sprite->FUN_004b2e20(1);
	}

	desc.m_layer = 8;
	sprite = g_overlayManager.FUN_004b33b0((const sOverlaySpriteDesc*) &desc);
	m_sprites[7] = sprite;
	*(sSpriteTexEntry*) &sprite->m_desc.m_mat.m_texture = *table->FUN_inline_Entry(0x10e + 7);
	pos = g_unk0x56be80;
	pos.m_x += g_unk0x5309bc * 0.5f + g_unk0x56be60.m_x;
	pos.m_y += g_unk0x56be60.m_y * 0.5f;
	pos.m_x -= g_unk0x56be58.m_x * 0.5f;
	pos.m_y -= g_unk0x56be58.m_y * 0.5f;
	sprite->FUN_004b2e40(&pos);
	sprite->FUN_004b2f30(&g_unk0x56be58);
	sprite->FUN_004b2e20(1);

	// The five bars, each a body and a cap.
	desc.m_layer = 7;
	int j = 8;
	for (i = 0; i < 5; i++) {
		sprite = g_overlayManager.FUN_004b33b0((const sOverlaySpriteDesc*) &desc);
		m_sprites[j++] = sprite;
		*(sSpriteTexEntry*) &sprite->m_desc.m_mat.m_texture = *table->FUN_inline_Entry(0x10e + 8);
		sprite->FUN_004b2e20(1);

		sprite = g_overlayManager.FUN_004b33b0((const sOverlaySpriteDesc*) &desc);
		m_sprites[j++] = sprite;
		*(sSpriteTexEntry*) &sprite->m_desc.m_mat.m_texture = *table->FUN_inline_Entry(0x10e + 9);
		sprite->FUN_004b2e20(1);

		FUN_00434060(i, m_level[i]);
	}
}
