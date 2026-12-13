#include "speedconv.h"
#include "backdrop.h"
#include "frontend.h"

#include "gamemanager.h"
#include "gameview.h"
#include "inputstate.h"
#include "mousecursor.h"
#include "hudgraphics.h"
#include "terrain.h"

// 0x4267a0 (jmp thunk) / 0x4267b0: dynamic initialiser of this unit's DOUBLE_PI (0x561a34), from
// maths.h. Not annotated.

// Duration of the fade, in seconds.
// GLOBAL: LEGORACERS2 0x5304bc
extern const float g_backdropFadeTime = 0.5f;

// FUNCTION: LEGORACERS2 0x4267c0
cSecondaryBackGroundManager::cSecondaryBackGroundManager()
{
	for (int i = 0; i < 8; i++) {
		m_sprites[i] = 0;
	}
}

// FUNCTION: LEGORACERS2 0x4267e0
void cSecondaryBackGroundManager::Initialise()
{
	m_mode = 0;
	m_fading = 0;
	m_current = -1;
	m_target = -1;
	m_previous = -1;
	m_TexturesLoaded = 0;
}

// FUNCTION: LEGORACERS2 0x426800
void cSecondaryBackGroundManager::ShutDown()
{
	if (m_TexturesLoaded) {
		gTheGameManager.m_pOverlayTextureManager->RemoveSecondaryBackGroundTextures();
		m_TexturesLoaded = 0;
	}
}

// FUNCTION: LEGORACERS2 0x426820
void cSecondaryBackGroundManager::Update(float p_dt)
{
	if (m_mode != 0 && m_TexturesLoaded != 0) {
		if (m_mode == 2) {
			m_target = GetNextMenuBackGround();
		}
		cOverlayTextureManager* table = gTheGameManager.m_pOverlayTextureManager;
		if (m_target != m_current) {
			m_previous = m_current;
			m_current = m_target;
			m_fading = 1;
			m_timer = g_backdropFadeTime;
		}
		m_timer = m_timer - p_dt;
		if (m_fading == 1) {
			if (m_timer <= 0.0f) {
				m_timer = 0.0f;
				m_fading = 0;
			}
			if (m_previous != -1) {
				float fade = g_backdropFadeTime;
				if (!(fade >= m_timer)) {
					p_dt = 1.0f;
				}
				else {
					p_dt = (1.0f / fade) * m_timer;
				}
				p_dt = p_dt * 255.0f;
				int alpha = FloatToInt(p_dt);
				int base = m_previous * 4 + 0xe9;
				for (int i = 0; i < 4; i++) {
					m_sprites[i + 4]->SetTextureRect(*table->FUN_inline_Entry(base + i));
					m_sprites[i + 4]->SetAlpha(alpha);
					m_sprites[i + 4]->SetVisibility(1);
				}
			}
			else {
				for (int i = 4; i < 8; i++) {
					m_sprites[i]->SetVisibility(0);
				}
			}
			if (m_current != -1) {
				if (m_timer < 0.0f) {
					p_dt = 1.0f;
				}
				else {
					float fade = g_backdropFadeTime;
					// `x *= e` evaluates x before e on the FPU stack; `x = a * e` loads 1 / fade first (res1, FP-A2).
					p_dt = g_backdropFadeTime - m_timer;
					p_dt *= 1.0f / fade;
				}
				p_dt = p_dt * 255.0f;
				int alpha = FloatToInt(p_dt);
				int base = m_current * 4 + 0xe9;
				for (int i = 0; i < 4; i++) {
					m_sprites[i + 0]->SetTextureRect(*table->FUN_inline_Entry(base + i));
					m_sprites[i + 0]->SetAlpha(alpha);
					m_sprites[i + 0]->SetVisibility(1);
				}
			}
			else {
				for (int i = 0; i < 4; i++) {
					m_sprites[i]->SetVisibility(0);
				}
			}
		}
	}
}

// FUNCTION: LEGORACERS2 0x426a30
void cSecondaryBackGroundManager::Begin()
{
	if (m_TexturesLoaded == 0) {
		m_TexturesLoaded = 1;
		gTheGameManager.m_pOverlayTextureManager->LoadSecondaryBackGroundTextures();
		sOverlayProps desc;
		*(sVec2*) &desc.m_rect[0] = sVec2(0.0f, 0.0f);
		*(sVec2*) &desc.m_rect[1] = sVec2(0.5f, 0.5f);
		desc.m_transparency = tAdditiveAlphaOptimised;
		desc.m_layer = 0;
		for (int i = 0; i < 8; i++) {
			m_sprites[i] = g_overlayManager.GetOverlay(desc);
			m_sprites[i]->SetVisibility(0);
			sPoint2 pos;
			pos.m_x = 0.5f;
			if ((i & 1) == 0) {
				pos.m_x = 0.0f;
			}
			pos.m_y = 0.5f;
			if ((i & 2) == 0) {
				pos.m_y = 0.0f;
			}
			m_sprites[i]->SetPosition(*((sVec2*) &pos));
		}
	}
}

// FUNCTION: LEGORACERS2 0x426b60
void cSecondaryBackGroundManager::End()
{
	if (m_TexturesLoaded) {
		for (int i = 7; i >= 0; i--) {
			if (m_sprites[i]) {
				m_sprites[i]->Free();
				m_sprites[i] = 0;
			}
		}
		m_TexturesLoaded = 0;
		gTheGameManager.m_pOverlayTextureManager->RemoveSecondaryBackGroundTextures();
	}
}

// FUNCTION: LEGORACERS2 0x426bb0
void cSecondaryBackGroundManager::SetMode(int p_mode)
{
	m_mode = p_mode;
	if (!p_mode) {
		ClearBackGround();
		m_fading = 0;
	}
}

// FUNCTION: LEGORACERS2 0x426bd0
void cSecondaryBackGroundManager::ClearBackGround()
{
	for (int i = 0; i < 8; i++) {
		if (m_sprites[i]) {
			m_sprites[i]->SetVisibility(0);
		}
	}
	m_current = -1;
}

// FUNCTION: LEGORACERS2 0x426c00
int cSecondaryBackGroundManager::GetNextMenuBackGround()
{
	int state = gTheGameManager.m_pMenuManager->m_target;
	if (gpRaceData->m_gameType != tGameTypeSplitScreen || state == 1) {
		if (gpRaceData->m_adventureMode != 0) {
			return 1;
		}
	} else {
		return 1;
	}
	switch (state) {
	case 1:
		return 0;
	case 2:
		return 0;
	case 3:
		return 1;
	case 4:
		return 2;
	case 24:
		return 2;
	case 5:
		return 3;
	case 6:
		return 3;
	case 43:
		return 3;
	case 44:
		return 3;
	case 42:
		return 3;
	case 7:
		return 3;
	case 8:
		return 3;
	case 13:
		return 3;
	case 14:
		return 3;
	case 15:
		return 3;
	case 10:
		return 3;
	case 11:
		return 3;
	case 12:
		return 3;
	case 9:
		return 3;
	case 16:
		return 3;
	case 17:
		return 3;
	case 18:
		return 3;
	case 19:
		return 1;
	case 20:
		return 1;
	case 21:
		return 1;
	case 22:
		return 1;
	case 23:
		return 1;
	case 25:
		return 0;
	case 26:
		return 0;
	case 27:
	case 28:
	case 29:
	case 30:
	case 31:
	case 32:
	case 33:
	case 34:
		switch (gpRaceData->m_raceType) {
		case tRaceTypeArcade:
		case tRaceTypeLeague:
			return 0;
		case tRaceTypeTimeAttack:
		case tRaceTypeInvalid:
			return 2;
		case tRaceTypeBonusGame:
		case tRaceTypeBattle:
			return 3;
		}
		return -1;
	}
	return -1;
}
