// This unit's pi (maths.h's g_pi is made an alias of it: one copy in .rdata, rule D3).
// GLOBAL: LEGORACERS2 0x5309ac
static const float c_pi = 3.1415927f;
#define LR2_UNIT_PI c_pi

#include "speedconv.h"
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
sVec2 LoadingWordSize(0.25f, 0.0416666679f);

// FUNCTION: LEGORACERS2 0x4338c0
cLoadingScreensManager::cLoadingScreensManager() : m_active(0), m_unk0x04(-1), m_unk0x08(0), m_time(0)
{
	for (int i = 0; i < 18; i++) {
		m_sprites[i] = 0;
	}
}

// FUNCTION: LEGORACERS2 0x4338f0
void cLoadingScreensManager::Begin(int LoadingSecondaries)
{
	m_active = 1;
	if (LoadingSecondaries) {
		m_unk0x04 = -1;
	}
	else {
		m_unk0x04 = gpRaceData->m_unk0x0c;
	}
	((cUnk0x478bc0*) g_unk0x5544a0->m_unk0x58)->ScreenFade(0, 0);
	m_unk0x08 = 0;
	m_time = 0;
	int i = 5;
	float* p = &m_level[0];
	do {
		cRandomFloat* r = &GetRandomWrapper()->m_float1;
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
	g_unk0x554488->LoadLoadingScreenTextures(m_unk0x04);
	InitialiseOverlays();
}

// FUNCTION: LEGORACERS2 0x4339a0
void cLoadingScreensManager::End()
{
	m_active = 0;
	cOverlay** p = &m_sprites[17];
	int i = 18;
	do {
		if (*p) {
			(*p)->Free();
			*p = 0;
		}
		p--;
		i--;
	} while (i != 0);
	g_unk0x554488->RemoveLoadingScreenTextures(m_unk0x04);
}

// FUNCTION: LEGORACERS2 0x4339e0
void cLoadingScreensManager::Update(int Begin)
{
	if (m_active) {
		float CurrentTime = GetCurrentTimeInSeconds();
		float DeltaTime;
		if (Begin) {
			DeltaTime = 0;
		}
		else {
			DeltaTime = CurrentTime - m_TimeOfLastRender;
			if (DeltaTime <= 0.033333335f) {
				return;
			}
		}
		m_TimeOfLastRender = CurrentTime;
		m_time = DeltaTime + m_time;
		UpdateBricks(DeltaTime);
		SetOverlayPositions();
		if (((cUnk0x549dfcBarsView*) gpRenderer)->VTable0x0c() == 1) {
			g_unk0x554470->m_unk0x110->Use();
			g_overlayManager.RenderOverlay(0);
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
	return (FUN_inline_RandomOneToTwo(&GetRandomWrapper()->m_float1) - 1.0f) * g_unk0x5309d8 + 0.05f;
}

// FUNCTION: LEGORACERS2 0x433aa0
void cLoadingScreensManager::UpdateBricks(float DeltaTime)
{
	for (int i = 0; i < 5; i++) {
		if (m_level[i] == m_target[i]) {
			float TargetDelta = FUN_inline_RandomRange();
			float Dir;
			if (m_target[i] > 0.99f) {
				Dir = -1.0f;
			}
			else if (m_target[i] < 0.01f) {
				Dir = 1.0f;
			}
			else {
				cRandomInt* r = &GetRandomWrapper()->m_int1;
				r->m_seed = r->m_mul * r->m_seed + r->m_add;
				if (r->m_seed & 0x1000000) {
					Dir = -1.0f;
				}
				else {
					Dir = 1.0f;
				}
			}
			TargetDelta *= Dir;
			m_target[i] += TargetDelta;
			if (m_target[i] > 1.0f) {
				float over = 1.0f - m_target[i];
				m_target[i] = 1.0f;
				TargetDelta += over;
			}
			else if (m_target[i] < 0.0f) {
				TargetDelta -= m_target[i];
				m_target[i] = 0;
			}
			cRandomFloat* r = &GetRandomWrapper()->m_float1;
			r->m_seed = r->m_seed * r->m_mul + r->m_add;
			m_rate[i] = TargetDelta / ((FUN_inline_RandomBits(r) - 1.0f) * g_unk0x5309d8 + 0.05f);
		}
		float DeltaSize = DeltaTime * m_rate[i];
		float diff = m_target[i] - m_level[i];
		if (FUN_inline_AbsBits(diff) < FUN_inline_AbsBits(DeltaSize)) {
			m_level[i] = m_target[i];
		}
		else {
			m_level[i] += DeltaSize;
		}
	}
}

// FUNCTION: LEGORACERS2 0x433c50
void cLoadingScreensManager::InitialiseOverlays()
{
	sUnk0x554488* table = g_unk0x554488;
	cOverlay** ppOverlay;
	sVec2 Pos;
	sSpriteDescN OverlayProps;
	int i;

	// The four corner tiles of the background.
	OverlayProps.m_layer = 6;
	sVec2 Size(0.5f, 0.5f);
	ppOverlay = m_sprites;
	for (i = 0; i < 4; i++, ppOverlay++) {
		*ppOverlay = g_overlayManager.GetOverlay((const sOverlaySpriteDesc*) &OverlayProps);
		cOverlay* pOverlay = *ppOverlay;
		*(sSpriteTexEntry*) &pOverlay->m_desc.m_mat.m_texture = *table->FUN_inline_Entry(0x10e + i);
		Pos.m_x = (float) (i & 1) * Size.m_x;
		Pos.m_y = (float) ((i >> 1) & 1) * Size.m_y;
		pOverlay->SetPosition(&Pos);
		pOverlay->SetSize(&Size);
		pOverlay->SetVisibility(1);
	}

	// The frame, its fill and its end.
	OverlayProps.m_layer = 7;
	ppOverlay = &m_sprites[4];
	for (i = 0; i < 3; i++, ppOverlay++) {
		*ppOverlay = g_overlayManager.GetOverlay((const sOverlaySpriteDesc*) &OverlayProps);
		cOverlay* pOverlay = *ppOverlay;
		*(sSpriteTexEntry*) &pOverlay->m_desc.m_mat.m_texture = *table->FUN_inline_Entry(0x10e + 4 + i);
		pOverlay->SetPosition(&sVec2(0.0f, 0.0f));
		pOverlay->SetSize(&g_unk0x56be60);
		pOverlay->SetVisibility(1);
	}

	OverlayProps.m_layer = 8;
	m_sprites[7] = g_overlayManager.GetOverlay((const sOverlaySpriteDesc*) &OverlayProps);
	cOverlay* pOverlay = m_sprites[7];
	*(sSpriteTexEntry*) &pOverlay->m_desc.m_mat.m_texture = *table->FUN_inline_Entry(0x10e + 7);
	Pos = g_unk0x56be80;
	// A named half bar length (one more x87 value entry on the product) lets the Pos copy stores issue first.
	float HalfBarLen = g_unk0x5309bc * 0.5f;
	Pos.m_x = g_unk0x56be80.m_x + (HalfBarLen + g_unk0x56be60.m_x);
	Pos.m_y += g_unk0x56be60.m_y * 0.5f;
	Pos.m_x -= LoadingWordSize.m_x * 0.5f;
	Pos.m_y -= LoadingWordSize.m_y * 0.5f;
	pOverlay->SetPosition(&Pos);
	pOverlay->SetSize(&LoadingWordSize);
	pOverlay->SetVisibility(1);

	// The five bars, each a body and a cap.
	OverlayProps.m_layer = 7;
	ppOverlay = &m_sprites[8];
	for (i = 0; i < 5; i++) {
		*ppOverlay = g_overlayManager.GetOverlay((const sOverlaySpriteDesc*) &OverlayProps);
		cOverlay* pOverlay = *ppOverlay;
		*(sSpriteTexEntry*) &pOverlay->m_desc.m_mat.m_texture = *table->FUN_inline_Entry(0x10e + 8);
		pOverlay->SetVisibility(1);
		ppOverlay++;

		*ppOverlay = g_overlayManager.GetOverlay((const sOverlaySpriteDesc*) &OverlayProps);
		pOverlay = *ppOverlay;
		*(sSpriteTexEntry*) &pOverlay->m_desc.m_mat.m_texture = *table->FUN_inline_Entry(0x10e + 9);
		pOverlay->SetVisibility(1);
		ppOverlay++;

		SetBrickPositionAndSize(i, m_level[i]);
	}
}

// FUNCTION: LEGORACERS2 0x433fc0
void cLoadingScreensManager::SetOverlayPositions()
{
	sVec2 Pos(g_unk0x56be80);
	m_sprites[4]->SetPosition(&Pos);
	Pos.m_x = g_unk0x56be60.m_x + Pos.m_x;
	sVec2 Size(g_unk0x5309bc * m_unk0x08, g_unk0x56be60.m_y);
	m_sprites[5]->SetPosition(&Pos);
	m_sprites[5]->SetSize(&Size);
	Pos.m_x = Size.m_x + Pos.m_x;
	m_sprites[6]->SetPosition(&Pos);
	for (int i = 0; i < 5; i++) {
		SetBrickPositionAndSize(i, m_level[i]);
	}
}

// FUNCTION: LEGORACERS2 0x434060
void cLoadingScreensManager::SetBrickPositionAndSize(int BrickIndex, float Val)
{
	sVec2 Size(g_unk0x56be68);
	Size.m_y = (g_unk0x56be68.m_y - g_unk0x5309c0) * Val;
	sVec2 Pos(g_unk0x56be78);
	Pos.m_x = (g_unk0x5309c4 + g_unk0x56be68.m_x) * BrickIndex + g_unk0x56be78.m_x;
	Pos.m_y = Pos.m_y - Size.m_y;
	int Index = BrickIndex * 2 + 9;
	cOverlay* pOverlay = m_sprites[Index];
	pOverlay->SetPosition(&Pos);
	pOverlay->SetSize(&Size);
	sVec2 TopSize(g_unk0x56be68.m_x, g_unk0x5309c0);
	sVec2 TopPos(Pos);
	TopPos.m_y = TopPos.m_y - TopSize.m_y;
	pOverlay = m_sprites[Index - 1];
	pOverlay->SetPosition(&TopPos);
	pOverlay->SetSize(&TopSize);
}

// The current time; the pause object's member (cLoadingScreensManager and cLegoCheatDetector forward to it inline).
// FUNCTION: LEGORACERS2 0x434150
float cPauseMode::GetCurrentTimeInSeconds()
{
	unsigned int sec;
	unsigned int usec;
	gpTimer()->VTable0x0c(&sec, &usec);
	return (float) (int) (sec * 1000000 + usec) * 1e-6f;
}
