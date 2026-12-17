#include "speedconv.h"
#include "unk4337b0.h"
#include "pausemode.h"
#include "spritedescv.h"
#include "hudgraphics.h"
#include "timer.h"
#include "secondaryfxmanager.h"
#include "terrain.h"
#include "mathmacros.h"
#include "random.h"
#include "gameflow.h"
#include "camera.h"

// Static initialisers: 0x4337b0/0x4337c0 (2 pi, from maths.h), 0x4337d0/0x4337e0, 0x433800/0x433810,
// 0x433830/0x433840, 0x433860/0x433870 and 0x433890/0x4338a0 (the layout constants below).

// Per-unit constants (loaded from this unit's .rdata, not folded).
// GLOBAL: LEGORACERS2 0x5309b8
const float g_loadingScreenOffsetY = 0.0f; // y offset of the loading screen rows. UNSURE-NAME
// GLOBAL: LEGORACERS2 0x5309bc
const float g_loadingBarLength = 0.68f; // full loading bar length. UNSURE-NAME
// GLOBAL: LEGORACERS2 0x5309c0
const float g_equaliserBrickTopHeight = 0.015625f; // height of an equaliser bar's top brick. UNSURE-NAME
// GLOBAL: LEGORACERS2 0x5309c4
const float g_unk0x5309c4 = 0.01171875f;
// GLOBAL: LEGORACERS2 0x5309c8
const float g_unk0x5309c8 = 0.8489583f;
// GLOBAL: LEGORACERS2 0x5309cc
const float g_unk0x5309cc = 0.6770833f;
// GLOBAL: LEGORACERS2 0x5309d8
const float g_equaliserRateRange = 0.15f; // random range of an equaliser bar's target step. UNSURE-NAME

// GLOBAL: LEGORACERS2 0x56be80
const sPoint LoadingBarPosLeft(0.029296875f, g_unk0x5309c8 + g_loadingScreenOffsetY);

// GLOBAL: LEGORACERS2 0x56be60
const sPoint LoadingBarSizeSides(0.044921875f, 0.125f);

// GLOBAL: LEGORACERS2 0x56be78
const sPoint FirstEqualiserBrickPosition(0.60546875f, g_unk0x5309cc + g_loadingScreenOffsetY);

// GLOBAL: LEGORACERS2 0x56be68
const sPoint EqualiserBrickSize(0.0625f, 0.0651041716f);

// GLOBAL: LEGORACERS2 0x56be58
const sPoint LoadingWordSize(0.25f, 0.0416666679f);

// FUNCTION: LEGORACERS2 0x4338c0
cLoadingScreensManager::cLoadingScreensManager() : m_active(0), m_worldLoading(-1), m_loadProgress(0), m_time(0)
{
	for (int i = 0; i < 18; i++) {
		m_sprites[i] = 0;
	}
}

// Empty on PC (PS2 name; the Game Manager calls it, 0x407250 / 0x407f40); shared with the other empty functions.
// FUNCTION: LEGORACERS2 0x479030 FOLDED
cLoadingScreensManager::~cLoadingScreensManager()
{
}

// Empty on PC (PS2 name; the Game Manager calls it, 0x407250 / 0x407f40); shared with the other empty functions.
// FUNCTION: LEGORACERS2 0x479030 FOLDED
void cLoadingScreensManager::Initialise()
{
}

// Empty on PC (PS2 name; the Game Manager calls it, 0x407250 / 0x407f40); shared with the other empty functions.
// FUNCTION: LEGORACERS2 0x479030 FOLDED
void cLoadingScreensManager::ShutDown()
{
}

// FUNCTION: LEGORACERS2 0x4338f0
void cLoadingScreensManager::Begin(int LoadingSecondaries)
{
	m_active = 1;
	if (LoadingSecondaries) {
		m_worldLoading = -1;
	}
	else {
		m_worldLoading = gpRaceData->m_worldID;
	}
	gTheGameManager.m_pSecondaryEffectsManager->m_pScreenFades->ScreenFade(0, 0);
	m_loadProgress = 0;
	m_time = 0;
	int i = 5;
	float* p = &m_level[0];
	do {
		cRandqfloat* r = &cRandom::GetRandomWrapper()->m_float1;
		float f = r->FUN_inline_Next01();
		p[-5] = f;
		p[0] = f;
		p++;
		p[4] = 0;
		i--;
	} while (i != 0);
	gTheGameManager.m_pOverlayTextureManager->LoadLoadingScreenTextures(m_worldLoading);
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
	gTheGameManager.m_pOverlayTextureManager->RemoveLoadingScreenTextures(m_worldLoading);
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
		if (gpRenderer->BeginRendering() == 1) {
			gTheGameManager.m_pSecondaryManager->m_pCamera->Use();
			g_overlayManager.RenderOverlay(0);
			gpRenderer->FinishRendering();
			gpRenderer->DisplayBackSurface();
			gpRenderer->EraseBackSurface(7);
		}
	}
}

// FUNCTION: LEGORACERS2 0x433aa0
void cLoadingScreensManager::UpdateBricks(float DeltaTime)
{
	for (int i = 0; i < 5; i++) {
		if (m_level[i] == m_target[i]) {
			float TargetDelta = cRandom::GetRandomWrapper()->m_float1.FUN_inline_Next01() * g_equaliserRateRange + 0.05f;
			float Dir;
			if (m_target[i] > 0.99f) {
				Dir = -1.0f;
			}
			else if (m_target[i] < 0.01f) {
				Dir = 1.0f;
			}
			else {
				cRandomInt* r = &cRandom::GetRandomWrapper()->m_int1;
				if (r->FUN_inline_Next() & 0x1000000) {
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
			cRandqfloat* r = &cRandom::GetRandomWrapper()->m_float1;
			m_rate[i] = TargetDelta / (r->FUN_inline_Next01() * g_equaliserRateRange + 0.05f);
		}
		float DeltaSize = DeltaTime * m_rate[i];
		float diff = m_target[i] - m_level[i];
		if (AbsBits(diff) < AbsBits(DeltaSize)) {
			m_level[i] = m_target[i];
		}
		else {
			m_level[i] += DeltaSize;
		}
	}
}

// The loading progress (0..1) the bars move towards. Its body is the same as cVizBatch::SetBuffer's (one store at
// +8), so the original link folded the two into 0x502a10 (ICF).
// FUNCTION: LEGORACERS2 0x502a10 FOLDED
void cLoadingScreensManager::SetLoadingProgress(float p_a)
{
	m_loadProgress = p_a;
}

// FUNCTION: LEGORACERS2 0x433c50
void cLoadingScreensManager::InitialiseOverlays()
{
	cOverlayTextureManager* table = gTheGameManager.m_pOverlayTextureManager;
	cOverlay** ppOverlay;
	sPoint Pos;
	sOverlayProps OverlayProps;
	int i;

	// The four corner tiles of the background.
	OverlayProps.m_layer = 6;
	sPoint Size(0.5f, 0.5f);
	ppOverlay = m_sprites;
	for (i = 0; i < 4; i++, ppOverlay++) {
		*ppOverlay = g_overlayManager.GetOverlay(OverlayProps);
		cOverlay* pOverlay = *ppOverlay;
		pOverlay->SetTextureRect(*table->FUN_inline_Entry(0x10e + i));
		Pos.m_x = (float) (i & 1) * Size.m_x;
		Pos.m_y = (float) ((i >> 1) & 1) * Size.m_y;
		pOverlay->SetPosition(Pos);
		pOverlay->SetSize(Size);
		pOverlay->SetVisibility(1);
	}

	// The frame, its fill and its end.
	OverlayProps.m_layer = 7;
	ppOverlay = &m_sprites[4];
	for (i = 0; i < 3; i++, ppOverlay++) {
		*ppOverlay = g_overlayManager.GetOverlay(OverlayProps);
		cOverlay* pOverlay = *ppOverlay;
		pOverlay->SetTextureRect(*table->FUN_inline_Entry(0x10e + 4 + i));
		pOverlay->SetPosition(sPoint(0.0f, 0.0f));
		pOverlay->SetSize(LoadingBarSizeSides);
		pOverlay->SetVisibility(1);
	}

	OverlayProps.m_layer = 8;
	m_sprites[7] = g_overlayManager.GetOverlay(OverlayProps);
	cOverlay* pOverlay = m_sprites[7];
	pOverlay->SetTextureRect(*table->FUN_inline_Entry(0x10e + 7));
	Pos = LoadingBarPosLeft;
	// A named half bar length (one more x87 value entry on the product) lets the Pos copy stores issue first.
	float HalfBarLen = g_loadingBarLength * 0.5f;
	Pos.m_x = LoadingBarPosLeft.m_x + (HalfBarLen + LoadingBarSizeSides.m_x);
	Pos.m_y += LoadingBarSizeSides.m_y * 0.5f;
	Pos.m_x -= LoadingWordSize.m_x * 0.5f;
	Pos.m_y -= LoadingWordSize.m_y * 0.5f;
	pOverlay->SetPosition(Pos);
	pOverlay->SetSize(LoadingWordSize);
	pOverlay->SetVisibility(1);

	// The five bars, each a body and a cap.
	OverlayProps.m_layer = 7;
	ppOverlay = &m_sprites[8];
	for (i = 0; i < 5; i++) {
		*ppOverlay = g_overlayManager.GetOverlay(OverlayProps);
		cOverlay* pOverlay = *ppOverlay;
		pOverlay->SetTextureRect(*table->FUN_inline_Entry(0x10e + 8));
		pOverlay->SetVisibility(1);
		ppOverlay++;

		*ppOverlay = g_overlayManager.GetOverlay(OverlayProps);
		pOverlay = *ppOverlay;
		pOverlay->SetTextureRect(*table->FUN_inline_Entry(0x10e + 9));
		pOverlay->SetVisibility(1);
		ppOverlay++;

		SetBrickPositionAndSize(i, m_level[i]);
	}
}

// FUNCTION: LEGORACERS2 0x433fc0
void cLoadingScreensManager::SetOverlayPositions()
{
	sPoint Pos(LoadingBarPosLeft);
	m_sprites[4]->SetPosition(Pos);
	Pos.m_x = LoadingBarSizeSides.m_x + Pos.m_x;
	sPoint Size(g_loadingBarLength * m_loadProgress, LoadingBarSizeSides.m_y);
	m_sprites[5]->SetPosition(Pos);
	m_sprites[5]->SetSize(Size);
	Pos.m_x = Size.m_x + Pos.m_x;
	m_sprites[6]->SetPosition(Pos);
	for (int i = 0; i < 5; i++) {
		SetBrickPositionAndSize(i, m_level[i]);
	}
}

// FUNCTION: LEGORACERS2 0x434060
void cLoadingScreensManager::SetBrickPositionAndSize(int BrickIndex, float Val)
{
	sPoint Size(EqualiserBrickSize);
	Size.m_y = (EqualiserBrickSize.m_y - g_equaliserBrickTopHeight) * Val;
	sPoint Pos(FirstEqualiserBrickPosition);
	Pos.m_x = (g_unk0x5309c4 + EqualiserBrickSize.m_x) * BrickIndex + FirstEqualiserBrickPosition.m_x;
	Pos.m_y = Pos.m_y - Size.m_y;
	int Index = BrickIndex * 2 + 9;
	cOverlay* pOverlay = m_sprites[Index];
	pOverlay->SetPosition(Pos);
	pOverlay->SetSize(Size);
	sPoint TopSize(EqualiserBrickSize.m_x, g_equaliserBrickTopHeight);
	sPoint TopPos(Pos);
	TopPos.m_y = TopPos.m_y - TopSize.m_y;
	pOverlay = m_sprites[Index - 1];
	pOverlay->SetPosition(TopPos);
	pOverlay->SetSize(TopSize);
}

// The current time; the pause object's member (cLoadingScreensManager and cLegoCheatDetector forward to it inline).
// FUNCTION: LEGORACERS2 0x434150
float cPauseMode::GetCurrentTimeInSeconds()
{
	unsigned int sec;
	unsigned int usec;
	gpTimer()->GetTimeInMicroSeconds(&sec, &usec);
	return (float) (int) (sec * 1000000 + usec) * 1e-6f;
}
