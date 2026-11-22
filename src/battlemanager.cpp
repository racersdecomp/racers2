#include "battlemanager.h"
#include "maths.h"

// Derived constants of this unit (loaded from this unit's .rdata, not folded). They come before the
// "noname" / 1 / 0.5 / 1 / 0.25 initialisers of gamestatics.h, which a header below pulls in.
// GLOBAL: LEGORACERS2 0x52f428
static const float g_bmEight = 0.8f;
// GLOBAL: LEGORACERS2 0x554258
static float g_bmBlend = g_bmEight * 3.0f - g_bmEight;
// GLOBAL: LEGORACERS2 0x52f42c
static const float g_bmQuarter = 0.25f;
// GLOBAL: LEGORACERS2 0x554250
static float g_bmInvQuarter = 1.0f / g_bmQuarter;

#include "aiinput.h"
#include "aisupervisor.h"
#include "controller.h"
#include "hudwidget.h" // cGameFlow, cHudView
#include "gamemanager.h"
#include "gamenet.h"
#include "hud.h"
#include "legocar.h"
#include "pickupmanager.h"
#include "soundmanager.h"
#include "terrain.h"
#include "textpair.h"
#include "stubs.h"

// Unit 0x405f50 - 0x4069c0: the Battle Manager (cBattleManager). The unit starts with maths.h's
// g_twoPi initialiser (0x405f50) and compiler-generated initialisers of derived constants
// (0x405f70, 0x405fa0, 0x405ff0, 0x406020: 0x554258 = 0.8 * 3 - 0.8, 0x554250 = 1 / 0.25,
// 0x554254 = 1 / 0.5, 0x55425c = 1 / (the constant at 0x52f434)), none of which this unit reads
// (not reproduced), and the "noname" name initialiser 0x405fc0 / 0x405fd0. Float constants in the
// 0x52f4xx block are written as literals.

// The players of the round (g_unk0x53e3c0 + 0x28) are the AI / driver objects (aisupervisor.h).
static inline cAIObject* FUN_inline_Player(int p_index)
{
	return (cAIObject*) g_unk0x53e3c0->m_players[p_index];
}

// The player's id in the network session (0x5c) and its mode (0x6c; 1 = local winner marker).
static inline int FUN_inline_PlayerId(cAIObject* p_player)
{
	return *(int*) ((char*) p_player + 0x5c);
}

static inline int FUN_inline_PlayerKind(cAIObject* p_player)
{
	return *(int*) ((char*) p_player + 0x6c);
}

// FUNCTION: LEGORACERS2 0x406040
cBattleManager::cBattleManager(sObjectDescHeader* p_desc) : cObject(9, (sObjectDesc*) p_desc, 0), m_state(8)
{
}

// SYNTHETIC: LEGORACERS2 0x406080
// cBattleManager::`scalar deleting destructor'

// FUNCTION: LEGORACERS2 0x4060a0
cBattleManager::~cBattleManager()
{
}

// FUNCTION: LEGORACERS2 0x4060b0
int cBattleManager::VTable0x18(float p_dt)
{
	int i;
	int count;

	p_dt = p_dt + m_time;
	m_time = p_dt;

	switch (m_state) {
	case 0:
		FUN_inline_GetFrameTimer()->FUN_004a3810(0);
		g_unk0x5543f8.FUN_004086e0();
		if (g_unk0x53e3c0->m_unk0x00 == 2) {
			g_unk0x549fbc->VTable0x84(1);
		}

		for (i = 0; i < g_unk0x53e3c0->m_numPlayers; i++) {
			g_unk0x5543f8.FUN_0040a150((cGmPlayerObj*) g_unk0x53e3c0->m_players[i], 1);
			FUN_inline_Player(i)->FUN_004496a0(1);
			m_slots[i].m_score = 100.0f;
			m_slots[i].m_out = 0;
			m_slots[i].m_rank = 1;
		}

		m_nextScore = -1000.0f;
		for (i = 0; i < g_unk0x53e3c0->m_numPlayers; i++) {
			if (FUN_inline_Player(i)->m_unk0x68 == 1) {
				g_unk0x554480->FUN_00433050((cHudCar*) g_unk0x53e3c0->m_players[i]);
			}
		}

		FUN_004af2f0(1)->VTable0x2c(0);
		g_unk0x5543f8.FUN_004095b0();
		m_state = 1;
		m_time = 0.0f;
		g_unk0x554470->m_unk0x8c->FUN_00423a30(0x153, &sVec2(0.5f, 0.5f), 0.8f);
		g_unk0x5543f8.FUN_0040a290(1, 1);
		FUN_inline_GetFrameTimer()->FUN_004a3810(0);
		break;
	case 1:
		FUN_00406710();
		if (m_time >= 5.0f) {
			m_time = 0.0f;
			m_state = 2;
			for (i = 0; i < g_unk0x53e3c0->m_numPlayers; i++) {
				FUN_inline_Player(i)->FUN_004496a0(0);
				g_unk0x554470->m_unk0x8c->FUN_00423a30(0x154, &sVec2(0.5f, 0.5f), 0.8f);
			}

			g_unk0x5543f8.FUN_0040a290(1, 2);
			g_unk0x549e80->VTable0x00(1);
		}

		break;
	case 2:
		if (p_dt >= 1.0f) {
			m_time = 0.0f;
			m_state = 3;
			g_unk0x554470->m_unk0x8c->FUN_00423a00();
		}

		// fall through
	case 3:
		count = 0;
		for (i = 0; i < g_unk0x53e3c0->m_numPlayers; i++) {
			if (FUN_inline_Player(i)->m_unk0xdc != 1) {
				if (m_slots[i].m_out == 0) {
					m_slots[i].m_out = 1;
					m_slots[i].m_score = m_nextScore;
					m_nextScore = m_nextScore + 100.0f;
					FUN_inline_Player(i)->FUN_00449640(2);
					g_unk0x5543f8.FUN_0040a150((cGmPlayerObj*) g_unk0x53e3c0->m_players[i], 0);
					if ((FUN_inline_Session()->m_serverState >= 7 && FUN_inline_Session()->m_serverState < 10) ||
						(FUN_inline_Session()->m_clientState >= 9 && FUN_inline_Session()->m_clientState < 12)) {
						FUN_inline_Session()->FUN_00494d10(FUN_inline_PlayerId(FUN_inline_Player(i)));
					}
				}

				count++;
			}
		}

		FUN_00406710();
		if (count >= g_unk0x53e3c0->m_numPlayers - 1) {
			m_state = 4;
			m_time = 0.0f;
			g_unk0x549e80->VTable0x00(0);
			for (i = 0; i < g_unk0x53e3c0->m_numPlayers; i++) {
				if (m_slots[i].m_out == 0) {
					FUN_inline_Player(i)->FUN_00449640(2);
					g_unk0x5543f8.FUN_0040a150((cGmPlayerObj*) g_unk0x53e3c0->m_players[i], 0);
				}
			}

			if (g_unk0x53e3c0->m_unk0x00 != 2) {
				float y = 0.25f;
				if (m_slots[0].m_out != 0) {
					y = 0.75f;
				}
				g_unk0x554470->m_unk0x8c->FUN_00423a30(0x210, &sVec2(0.5f, y), 0.8f);
				return 1;
			}

			for (i = 0; i < g_unk0x53e3c0->m_numPlayers; i++) {
				if (FUN_inline_PlayerKind(FUN_inline_Player(i)) == 1) {
					count = i;
				}
			}

			FUN_inline_Session()->FUN_00494d10(FUN_inline_PlayerId(FUN_inline_Player(count)));
			if (m_slots[count].m_out != 0) {
				g_unk0x554470->m_unk0x8c->FUN_00423a30(0x211, &sVec2(0.5f, 0.5f), 0.8f);
			}
			else {
				g_unk0x554470->m_unk0x8c->FUN_00423a30(0x210, &sVec2(0.5f, 0.5f), 0.8f);
			}

			if (FUN_inline_Session()->m_mode == 1) {
				m_state = 5;
			}
		}

		break;
	case 5:
		if (FUN_inline_Session()->FUN_00494d80() != 0) {
			m_time = 0.0f;
			m_state = 4;
			g_unk0x549e80->VTable0x00(0);
		}

		break;
	case 4:
		if (p_dt >= 5.0f) {
			if (g_unk0x53e3c0->m_unk0x00 == 2) {
				if (FUN_inline_Session()->m_mode == 2) {
					m_state = 7;
					m_time = 0.0f;
					break;
				}

				m_state = 6;
				m_time = 0.0f;
				break;
			}

			m_state = 6;
			m_time = 0.0f;
		}

		break;
	case 6:
		if (FUN_00406810(-1) != 0) {
			g_unk0x554470->m_unk0x8c->FUN_00423a00();
			g_unk0x554480->FUN_00433090();
			g_unk0x554470->FUN_00427d90(0x29);
			m_state = 7;
			for (i = 0; i < g_unk0x53e3c0->m_numPlayers; i++) {
				FUN_inline_Player(i)->FUN_004496a0(1);
			}
		}

		break;
	}

	return 1;
}

// Scores the players (life ratio of the cars still in) and ranks them best first.
// FUNCTION: LEGORACERS2 0x406710
void cBattleManager::FUN_00406710()
{
	int i;
	int j;
	int rank;
	int best;
	int found;
	float top;

	for (i = 0; i < g_unk0x53e3c0->m_numPlayers; i++) {
		m_slots[i].m_rank = -1;
		if (m_slots[i].m_out == 0) {
			cLegoCar* car = (cLegoCar*) FUN_inline_Player(i)->m_unk0x1e8;
			m_slots[i].m_score = car->m_unk0x2bc / car->m_unk0x2b0;
		}
	}

	rank = 1;
	while (1) {
		best = 0;
		found = 0;
		top = -1100.0f;
		for (j = 0; j < g_unk0x53e3c0->m_numPlayers; j++) {
			if (m_slots[j].m_rank < 0 && top < m_slots[j].m_score) {
				top = m_slots[j].m_score;
				best = j;
				found = 1;
			}
		}

		if (!found) {
			break;
		}

		m_slots[best].m_rank = rank;
		rank++;
	}
}

// FUNCTION: LEGORACERS2 0x4067e0
cHudCar* cBattleManager::FUN_004067e0(cObject* p_car)
{
	cHudCar* other = 0;

	for (int i = 0; i < g_unk0x53e3c0->m_numPlayers; i++) {
		if ((cObject*) g_unk0x53e3c0->m_players[i] != p_car) {
			other = (cHudCar*) g_unk0x53e3c0->m_players[i];
		}
	}

	return other;
}

// FUNCTION: LEGORACERS2 0x406810
int cBattleManager::FUN_00406810(int p_mask)
{
	for (int i = 0; i < g_unk0x53e3c0->m_numPlayers; i++) {
		if (g_unk0x53e3c0->m_slots[i].m_unk0x0c == 1) {
			sAIInput* input = ((cAIObject*) g_unk0x53e3c0->m_players[i])->FUN_0044a4f0(1);
			if (p_mask & ((input->m_unk0x00 << 8) | input->m_flags)) {
				return 1;
			}
		}
	}

	return g_unk0x554470->FUN_00429060(1);
}

// FUNCTION: LEGORACERS2 0x406880
void cBattleManager::FUN_00406880(int p_flag)
{
	int i;

	g_unk0x554470->m_unk0x8c->FUN_00423a00();
	g_unk0x554480->FUN_00433090();
	if (g_unk0x53e3c0->m_unk0x00 == 2) {
		g_unk0x549fbc->VTable0x84(0);
	}

	for (i = 0; i < g_unk0x53e3c0->m_numPlayers; i++) {
		FUN_inline_Player(i)->VTable0x70();
		FUN_inline_Player(i)->FUN_004496a0(1);
	}

	m_state = 8;
	g_unk0x5544a4->FUN_004907f0();
	if (p_flag != 0) {
		g_unk0x5543f8.FUN_00409e50();
	}

	g_unk0x5543f8.FUN_0040a3b0();
}

// FUNCTION: LEGORACERS2 0x406930
void cBattleManager::FUN_00406930()
{
	FUN_00406880(0);
	m_state = 0;
	FUN_004af2f0(1)->VTable0x50(2);
}

// FUNCTION: LEGORACERS2 0x406960
void cBattleManager::FUN_00406960()
{
	FUN_00406880(1);
	g_unk0x554450 = 2;
	g_unk0x554454 = 0;
}

// FUNCTION: LEGORACERS2 0x406980
int cBattleManager::FUN_00406980(cObject* p_car)
{
	for (int i = 0; i < g_unk0x53e3c0->m_numPlayers; i++) {
		if ((cObject*) g_unk0x53e3c0->m_players[i] == p_car) {
			return m_slots[i].m_rank;
		}
	}

	return 0;
}
