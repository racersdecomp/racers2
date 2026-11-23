#include "speedconv.h"
#include "maths.h"

// Derived constants of this unit (loaded from its .rdata, not folded), before the statics of gamestatics.h.
// GLOBAL: LEGORACERS2 0x52f70c
static const float g_pauseEight = 0.8f;
// GLOBAL: LEGORACERS2 0x55e160
static float g_pauseBlend = g_pauseEight * 3.0f - g_pauseEight;
// GLOBAL: LEGORACERS2 0x52f710
static const float g_pauseQuarter = 0.25f;
// GLOBAL: LEGORACERS2 0x55e158
static float g_pauseInvQuarter = 1.0f / g_pauseQuarter;

#include "cheatinput.h"
#include "gamestatics.h"
#include "pausescreen.h"
#include "battlemanager.h"

#include "inputstate.h"

#include "stubs.h"
#include "aisupervisor.h"

inline sPlayerInfo* sGamePlayer::GetEdgeControlData(int p_a)
{
	return (sPlayerInfo*) ((cLegoRacer*) this)->GetEdgeControlData(p_a);
}

// The unit starts with maths.h's g_twoPi initialiser (0x40b3e0 jmp -> 0x40b3f0, not annotated),
// followed by compiler-generated initialisers of derived constants (0x40b400 - 0x40b4c0, not
// reproduced).

// FUNCTION: LEGORACERS2 0x40b4e0
int cPauseDetector::VTable0x18(float p_dt)
{
	if (gpRaceData->m_unk0x00 == 2) {
		return 0;
	}

	int i = 0;
	if (g_unk0x679fe0 != 0) {
		return 0;
	}

	if (gPauseMode.FUN_004bb910() != 0) {
		return 0;
	}

	int pause = 0;
	int result = 0;
	switch (g_unk0x554450) {
	case 4:
		if (g_unk0x554474->m_unk0x60 == 0 && g_unk0x554474->m_state >= 1 && g_unk0x554474->m_state <= 2 &&
			gpRaceData->m_unk0x08 != 8) {
			pause = 1;
		}
		break;
	case 5:
		if (g_unk0x554478->m_state == 3) {
			pause = 1;
		}
		break;
	case 6:
		if (g_unk0x5544b4->m_unk0xf8 == 2) {
			pause = 1;
		}
		break;
	case 3:
		if (g_unk0x55447c->m_state == 1 && g_unk0x554470->m_state != 2) {
			pause = 1;
		}
		break;
	}
	if (g_unk0x572f94 != 0) {
		pause = 0;
	}

	if (*((sUnk0x5544a0View*) g_unk0x5544a0)->m_unk0x58 != 0) {
		pause = 0;
	}

	if (g_unk0x554470->m_state == 9 && pause) {
		int found = 0;
		sGamePlayer* player = 0;
		pause = 0;
		if (gpRaceData->m_numPlayers > 0) {
			do {
				sGamePlayer* candidate = gpRaceData->m_players[i];
				if (candidate != 0 && candidate->m_unk0x6c == 1) {
					if ((candidate->GetEdgeControlData(0)->m_flags & 0x200) != 0) {
						found = 1;
						player = candidate;
						break;
					}
				}
				i++;
			} while (i < gpRaceData->m_numPlayers);
		}

		sGamePlayer* local = (sGamePlayer*) g_unk0x554470;
		if (g_unk0x554470->m_input->FUN_0042b300() != 0) {
			player = local;
		}
		else if (!found) {
			goto done;
		}

		gPauseMode.FUN_004bb760((int) player);
		result = 1;
	}
done:
	return result;
}

// FUNCTION: LEGORACERS2 0x40b670
void cLegoPauseController::VTable0x00()
{
	FUN_004bb980();
}

// FUNCTION: LEGORACERS2 0x40b680
void cLegoPauseController::VTable0x04()
{
	if (m_sprite != 0) {
		m_sprite->Free();
		m_sprite = 0;
	}
	FUN_004bb990();
}

// FUNCTION: LEGORACERS2 0x40b6a0
void cLegoPauseController::VTable0x10(float p_dt)
{
	UpdatePauseMode(p_dt);
	if (((cUnk0x5544b0View*) g_unk0x5544b0)->m_unk0x5c != 3) {
		((cUnk0x5544b0View*) g_unk0x5544b0)->VTable0x18(p_dt);
		return;
	}

	switch (g_unk0x554470->m_state) {
	case 3:
	case 4:
		g_unk0x554470->UpdateLoadSave(p_dt);
		break;
	default:
		g_unk0x554470->UpdateMenu(0, p_dt);
		break;
	}
}

// The sprite description as 0x40b6f0 builds it (layout of sOverlaySpriteDesc / sHudSpriteDesc): the
// constructor sets only the clip rectangle and the trailing ints; the texture coordinates are plain floats.
// SIZE 0x54
struct sPauseSpriteDesc {
	sPauseSpriteDesc() : m_color(0xffffffff)
	{
		m_clip0 = sHudVec2(0.0f, 0.0f);
		m_clip1 = sHudVec2(1.0f, 1.0f);
		m_unk0x40 = 0;
		m_unk0x44 = 0;
		m_mode = 0;
		m_viewport = 0;
		m_layer = 0;
	}

	sHudVec2 m_pos;        // 0x00
	sHudVec2 m_size;       // 0x08
	sHudVec2 m_clip0;      // 0x10
	sHudVec2 m_clip1;      // 0x18
	float m_tile[2];       // 0x20
	unsigned int m_color;  // 0x28
	cHudTexture m_texture; // 0x2c
	float m_u0;            // 0x30
	float m_v0;            // 0x34
	float m_u1;            // 0x38
	float m_v1;            // 0x3c
	float m_unk0x40;       // 0x40 rotation (sOverlaySpriteDesc)
	int m_unk0x44;         // 0x44
	int m_mode;            // 0x48
	int m_viewport;        // 0x4c
	int m_layer;           // 0x50
};

// FUNCTION: LEGORACERS2 0x40b6f0
void cLegoPauseController::VTable0x08(int p_a)
{
	FUN_004bb9a0(p_a);
	m_unk0x14 = 0;
	m_unk0x10 = 0;
	m_unk0x0c = 0;
	m_unk0x08 = 0;
	g_unk0x554470->StartMenu(g_unk0x554450 == 3 ? tMenuFoyerPause : tMenuRacePause); // 3: the foyer (tGSFoyer)
	if (m_sprite == 0) {
		sPauseSpriteDesc desc;
		desc.m_pos = sHudVec2(0.0f, 0.0f);
		desc.m_size = sHudVec2(1.0f, 1.0f);
		desc.m_texture.m_unk0x00 = -1;
		desc.m_u0 = 0.0f;
		desc.m_v0 = 1.0f;
		desc.m_u1 = 1.0f;
		desc.m_v1 = 0.0f;
		desc.m_color = *(unsigned int*) &sHudColor(0xff, 0xff, 0xff, 0x80);
		desc.m_unk0x44 = 5;
		m_sprite = g_overlayManager.GetOverlay((const sOverlaySpriteDesc*) &desc);
		m_sprite->SetLayer(0);
	}
	g_unk0x5544bc->EnterPauseMode();
	gpControlInterface->m_unk0x68 = 0;
}

// FUNCTION: LEGORACERS2 0x40b840
cUnk0x40b840::cUnk0x40b840()
{
	m_unk0x00 = 0;
}

// FUNCTION: LEGORACERS2 0x40b850
void cLegoPauseController::VTable0x0c()
{
	g_unk0x5544bc->FUN_0043dbc0();
	if (m_sprite != 0) {
		m_sprite->Free();
		m_sprite = 0;
	}
	gPauseMode.FUN_004bb8f0(0.3f);
	unsigned int bit = (g_unk0x554470->m_unk0x17c->m_active >> 0xb) & 1;
	FUN_inline_HudRenderer()->VTable0x17c(bit);
	gpControlInterface->m_unk0x68 = bit;
	((scListPtr*) this)->Init(); // 0x5075d0 (m_unk0x04 = 0), folded with scListPtr::Init
}
