#include "gamenet.h"
#include "battlemanager.h"
#include "gamemanager.h"

inline sNetName::sNetName()
{
	((sPlayerName*) this)->FUN_0040aef0();
}

#include "factoryrefs.h"
#include "maths.h"

#include <string.h>

#include "aisupervisor.h"

// ci-ui merge: views of other units forward inline to the real classes.
#include "textpair.h"
inline void cNetSound::End() { ((cMessageBox*) this)->End(); }
inline void cNetSound::FUN_00423a30(int p_id, sVec2* p_pos, float p_volume) { ((cMessageBox*) this)->FUN_00423a30(p_id, p_pos, p_volume); }

inline void cNetRacer::SetRacerControl(int p_a) { ((cLegoRacer*) this)->SetRacerControl(p_a); }

// Unit 0x493450 - 0x494ea0. The 0x493450 jmp thunk and 0x493460 initialiser come from maths.h; the
// further dynamic initialisers are 0x493480 (g_unk0x578048), 0x4934b0 (g_unk0x578040), 0x4934e0
// (g_unk0x578058, a name), 0x493500 (g_unk0x578044) and 0x493530 (g_unk0x57804c).

// GLOBAL: LEGORACERS2 0x5491a8
static const float k_unk0x5491a8 = 0.5f;
// GLOBAL: LEGORACERS2 0x5342a4
static const float k_unk0x5342a4 = 2.2374146f;

// GLOBAL: LEGORACERS2 0x5342a8
static const float k_unk0x5342a8 = 3.6f;

// GLOBAL: LEGORACERS2 0x5342ac
static const float k_unk0x5342ac = 0.8f;

// GLOBAL: LEGORACERS2 0x5342b0
static const float k_unk0x5342b0 = 0.25f;

// GLOBAL: LEGORACERS2 0x5342b4
static const float k_unk0x5342b4 = 0.25f;

// GLOBAL: LEGORACERS2 0x5342b8
static const float k_unk0x5342b8 = 2.0f;

// GLOBAL: LEGORACERS2 0x578048
static float g_unk0x578048 = k_unk0x5342ac * 3.0f - k_unk0x5342ac;

// GLOBAL: LEGORACERS2 0x578040
static float g_unk0x578040 = 1.0f / k_unk0x5342b0;

// GLOBAL: LEGORACERS2 0x578058
static String24 g_unk0x578058 = String24("noname");

// GLOBAL: LEGORACERS2 0x578044
static float g_unk0x578044 = 1.0f / k_unk0x5491a8;

// GLOBAL: LEGORACERS2 0x57804c
static float g_unk0x57804c = 1.0f / k_unk0x5342b4;

// Hand-written fill macro (see display.cpp): immediate size, destination in a spilled local.
#define FILL_MEMORY(p_dst, p_value, p_size, p_label) \
	{ \
		void* fillDst = (p_dst); \
		__asm mov edx, p_size __asm mov ecx, p_value __asm and ecx, 0xff __asm mov eax, ecx \
		__asm shl ecx, 8 __asm or eax, ecx __asm shl ecx, 8 __asm or eax, ecx __asm shl ecx, 8 \
		__asm or eax, ecx __asm mov ecx, edx __asm mov edi, fillDst __asm shr ecx, 2 \
		__asm jecxz p_label##_bytes __asm rep stosd __asm p_label##_bytes: __asm mov ecx, edx \
		__asm and ecx, 3 __asm je p_label##_done __asm rep stosb __asm p_label##_done: \
	}

// FUN_inline_FloatToInt (hand-written fistp): maths.h.

// The next value of a cRandomFloat generator, in [1, 2).
inline float FUN_inline_NextFloat(cRandomFloat* p_rf)
{
	p_rf->m_seed = p_rf->m_seed * p_rf->m_mul + p_rf->m_add;
	unsigned int bits = (p_rf->m_seed & p_rf->m_mask) | *(unsigned int*) &p_rf->m_scale;
	return *(float*) &bits;
}

// The same with the multiplication written the other way round.
inline float FUN_inline_NextFloat2(cRandomFloat* p_rf)
{
	p_rf->m_seed = p_rf->m_add + p_rf->m_mul * p_rf->m_seed;
	unsigned int bits = (p_rf->m_seed & p_rf->m_mask) | *(unsigned int*) &p_rf->m_scale;
	return *(float*) &bits;
}

// FUNCTION: LEGORACERS2 0x493550
int cLegoRacer2Application::VTable0x38(HWND p_hwnd, UINT p_msg, WPARAM p_wParam, LPARAM p_lParam)
{
	if (p_msg >= 7 && p_msg > 8 && p_msg == 0x102 && FUN_inline_Session() != 0 &&
		(FUN_inline_Session()->m_serverState == 2 || FUN_inline_Session()->m_clientState == 4) &&
		FUN_inline_Session()->m_unk0x2a84 != 0) {
		FUN_inline_Session()->m_chat.m_keys.FUN_00494f40(p_wParam);
		return 0;
	}

	return 1;
}

// GLOBAL: LEGORACERS2 0x578070
static float g_unk0x578070;

// FUNCTION: LEGORACERS2 0x4935b0
cNetworkControl::cNetworkControl(sObjectDesc* p_desc)
	: cObject(9, p_desc, 0), m_state(0), m_mode(3), m_serverState(0xb), m_clientState(0xd),
	  m_gameName("TEST SERVER"), m_countdown(0), m_unk0x27f0(-1), m_unk0x27f4(-1), m_unk0x27f8(-1), m_unk0x2a84(0)
{
	m_state = 1;
}

// FUNCTION: LEGORACERS2 0x493680
int cNetworkControl::VTable0x50()
{
	return sizeof(*this);
}

// FUNCTION: LEGORACERS2 0x4936d0
void cNetworkControl::FUN_004936d0()
{
	for (int i = 0; i < 8; i++) {
		sNetPlayer* player = &m_players[i];
		FILL_MEMORY(player, 0, 0x334, fill);
		player->m_id = -1;
		player->m_unk0x1c = 0;
		player->m_unk0x2c = -1;
	}
}

// FUNCTION: LEGORACERS2 0x493740
void FUN_00493740(int p_id, int p_frames)
{
	if (FUN_inline_Session() != 0) {
		FUN_inline_Session()->DeadPlayerCallback(p_id, p_frames);
	}
}

// FUNCTION: LEGORACERS2 0x493760
void cNetworkControl::DeadPlayerCallback(int p_id, int p_frames)
{
	int index = FUN_inline_FindPlayer(p_id);
	m_players[index].m_unk0x2c = gpControlInterface->m_frameOffset + p_frames;
	sNetMessage19 msg;
	msg.m_type = 0x19;
	msg.m_frame = gpControlInterface->m_frameOffset + p_frames;
	msg.m_id = p_id;
	gpNetworkManager->VTable0x48(&msg, 0xc, 0x4b, 0, m_pool.GetTracker());
}

// FUNCTION: LEGORACERS2 0x4937f0
int cNetworkControl::StartServer()
{
	gpNetworkManager->VTable0x3c(0);
	m_gameName = String24("xxx's Game");
	m_gameName.m_name[0] = ((char*) FUN_inline_NetProfile()->m_name.m_name)[0];
	m_gameName.m_name[1] = ((char*) FUN_inline_NetProfile()->m_name.m_name)[2];
	m_gameName.m_name[2] = ((char*) FUN_inline_NetProfile()->m_name.m_name)[4];
	int result = gpNetworkManager->VTable0x28(&m_gameName);
	if (result != 0) {
		m_serverState = 1;
		gpNetworkManager->VTable0x58("TESTNAME");
		m_chat.ClearLines();
		m_chat.ClearEditLine();
		gpNetworkManager->VTable0x04(FUN_00493740);
	}

	return result;
}

// FUNCTION: LEGORACERS2 0x4938b0
void cNetworkControl::FUN_004938b0()
{
	gpNetworkManager->VTable0x38();
	gpNetworkManager->VTable0x04(0);
	FUN_004936d0();
	m_serverState = 0;
	gpNetworkManager->VTable0x3c(0);
}

// FUNCTION: LEGORACERS2 0x4938f0
int cNetworkControl::StartClient()
{
	gpNetworkManager->VTable0x1c();
	m_clientState = 1;
	m_countdown = 5.0f;
	FUN_00493990();
	gpNetworkManager->VTable0x04(0);
	return 1;
}

// FUNCTION: LEGORACERS2 0x493930
void cNetworkControl::FUN_00493930()
{
	if (m_clientState == 1) {
		gpNetworkManager->VTable0x20();
	}

	gpNetworkManager->VTable0x04(0);
	gpNetworkManager->VTable0x34();
	FUN_004936d0();
	m_clientState = 0;
}

// FUNCTION: LEGORACERS2 0x493970
void cNetworkControl::FUN_00493970()
{
	m_mode = 3;
	FUN_inline_Unk554470()->m_unk0x8c->End();
}

// FUNCTION: LEGORACERS2 0x493990
void cNetworkControl::FUN_00493990()
{
	m_maxSessions = 5;
	gpNetworkManager->VTable0x24(m_sessions, &m_maxSessions);
}

// FUNCTION: LEGORACERS2 0x4939c0
int cNetworkControl::ConnectToServer(int p_index)
{
	if (p_index >= m_maxSessions) {
		return 0;
	}

	gpNetworkManager->VTable0x20();
	gpNetworkManager->VTable0x2c(p_index);
	m_clientState = 2;
	sVec2 pos(0.5f, 0.5f);
	FUN_inline_Unk554470()->m_unk0x8c->FUN_00423a30(0x10e, &pos, 0.8f);
	m_timer = 10000.0f;
	return 1;
}

// FUNCTION: LEGORACERS2 0x493a40
int cNetworkControl::VTable0x18(float p_time)
{
	g_unk0x578070 += p_time;
	if (m_state == 7 && (m_mode == 1 || m_mode == 2)) {
		gpNetworkManager->VTable0x54();
		m_pool.FUN_00495390();
	}

	if (m_timer >= 0.0f) {
		m_timer -= p_time;
		if (m_timer <= 0.0f) {
			FUN_inline_Unk554470()->m_unk0x8c->End();
		}
	}

	if ((m_serverState >= 7 && m_serverState < 10) || (m_clientState >= 9 && m_clientState < 12)) {
		for (int i = 0; i < FUN_inline_NetSettings()->m_numRacers; i++) {
			int id = FUN_inline_NetSettings()->m_racers[i]->m_playerId;
			int index = FUN_inline_FindPlayer(id);
			if (m_players[index].m_unk0x2c != -1) {
				unsigned int offset = gpControlInterface->m_frameOffset;
				if (m_players[index].m_unk0x2c <= gpControlInterface->FUN_004b8570() - offset) {
					FUN_inline_NetSettings()->m_racers[i]->SetRacerControl(2);
					FILL_MEMORY(&m_players[index], 0, 0x334, fill);
					m_players[index].m_unk0x2c = -1;
					m_players[index].m_id = -1;
					m_players[index].m_unk0x28 = 0;
					m_players[index].m_unk0x2c = -1;
				}
			}
		}
	}

	if (m_mode == 1) {
		ProcessServer(p_time);
		return 1;
	}

	if (m_mode == 2) {
		ProcessClient(p_time);
	}

	return 1;
}

// FUNCTION: LEGORACERS2 0x493c40
void cNetworkControl::ProcessServer(float p_time)
{
	if (m_serverState >= 0) {
		MaintainPlayerData(p_time);
	}

	for (int i = 0; i < 8; i++) {
		if (m_players[i].m_unk0x28 != 0) {
			m_players[i].m_unk0x24 = p_time + m_players[i].m_unk0x24;
		}
	}

	switch (m_serverState) {
	case 1: {
		int id = gpNetworkManager->VTable0x60();
		int index = FUN_inline_FindPlayer(id);
		if (index != -1) {
			GetMyDataFromGameManager();
			gpNetworkManager->VTable0x3c(1);
			m_serverState = 2;
			m_chat.m_playerId = gpNetworkManager->VTable0x60();
			return;
		}

		break;
	}
	case 2:
		m_chat.Update();
		return;
	case 3:
		if (CheckDataIsPresent(p_time) != 0) {
			LoadingComplete();
			m_serverState = 4;
			m_countdown = 0;
			return;
		}

		break;
	case 4:
	case 6: {
		int count = 0;
		for (int i = 0; i < 8; i++) {
			if (m_players[i].m_unk0x1c != 0) {
				count++;
			}
		}

		if (count == m_numPlayers) {
			m_countdown = m_countdown - p_time;
		}

		if (m_countdown < 0.0f) {
			if (m_serverState == 6) {
				BroadcastSyncPulse();
			}
			else {
				ServerStartingRace();
			}

			for (int i = 0; i < 8; i++) {
				m_players[i].m_unk0x1c = 0;
			}
		}
	}
	}
}

// FUNCTION: LEGORACERS2 0x493dd0
void cNetworkControl::ProcessClient(float p_time)
{
	sNetMessage29 msg;
	int state;
	if (m_clientState > 2) {
		MaintainPlayerData(p_time);
	}

	switch (m_clientState) {
	case 1:
		m_countdown = m_countdown - p_time;
		if (m_countdown < 0.0f) {
			gpNetworkManager->VTable0x1c();
			m_countdown = 5.0f;
		}

		FUN_00493990();
		return;
	case 2: {
		state = gpNetworkManager->VTable0x44();
		if (state == 2) {
			m_clientState = 3;
			m_countdown = 0.0f;
			m_chat.ClearLines();
			m_chat.ClearEditLine();
			return;
		}

		if (state == 0) {
			{
				sVec2 pos(0.5f, 0.5f);
				FUN_inline_Unk554470()->m_unk0x8c->FUN_00423a30(0x10d, &pos, 0.8f);
				m_timer = 5.0f;
			}

		done:
			FUN_00493930();
			g_unk0x5544a8->PopMenu(1, 1);
			return;
		}

		break;
	}
	case 3:
		m_countdown = p_time + m_countdown;
		if (m_countdown > 3.0f) {
			int id = gpNetworkManager->VTable0x60();
			int index = FUN_inline_FindPlayer(id);
			if (index != -1) {
				m_countdown = 0.0f;
				GetMyDataFromGameManager();
				BroadcastMyName(-1);
				BroadcastMyCar(-1);
				BroadcastMyMinifig(-1);
				m_clientState = 4;
				m_timer = 0.0f;
				m_chat.m_playerId = gpNetworkManager->VTable0x60();
				return;
			}
		}

		break;
	case 4:
		m_chat.Update();
		return;
	case 5:
		if (CheckDataIsPresent(p_time) != 0) {
			LoadingComplete();
			m_clientState = 6;
			return;
		}

		break;
	case 10:
		if (m_unk0x2a88 != 0) {
			if (FUN_inline_NetSettings()->m_unk0x08 == 3) {
				g_unk0x554478->QuitBattle();
			}
			else {
				g_unk0x554474->QuitRace(1);
			}

			goto done;
		}

		int count = 0;
		for (int i = 0; i < 8; i++) {
			if (m_players[i].m_unk0x1c != 0) {
				count++;
			}
		}

		if ((FUN_inline_NetSettings()->m_unk0x08 == 3 && count == m_numPlayers - 1) || count == m_numPlayers) {
			msg.m_type = 0xe;
			msg.m_value = 0;
			gpNetworkManager->VTable0x48(&msg, 8, 0x13, 0, m_pool.GetTracker());
			m_clientState = 0xb;
			for (int i = 0; i < 8; i++) {
				m_players[i].m_unk0x1c = 0;
			}
		}
	}
}

// FUNCTION: LEGORACERS2 0x4940c0
void cNetworkControl::BroadcastMyName(int p_to)
{
	sNetMessage4 msg;
	int id = gpNetworkManager->VTable0x60();
	int index = FUN_inline_FindPlayer(id);
	msg.m_name = m_players[index].m_name;
	msg.m_flag = p_to != -1;
	gpNetworkManager->VTable0x48(&msg, 0x1c, (p_to != -1) ? 3 : 0x4b, p_to, m_pool.GetTracker());
}

// FUNCTION: LEGORACERS2 0x494170
void cNetworkControl::BroadcastMyCar(int p_to)
{
	sNetMessage2 msg;
	msg.m_type = 2;
	int id = gpNetworkManager->VTable0x60();
	int index = FUN_inline_FindPlayer(id);
	msg.m_flag = p_to != -1;
	msg.m_blob = *(sNetBlob*) &m_players[index].m_unk0x40;
	gpNetworkManager->VTable0x48(&msg, 0x2fc, (p_to != -1) ? 3 : 0x4b, p_to, m_pool.GetTracker());
}

// FUNCTION: LEGORACERS2 0x494220
void cNetworkControl::BroadcastMyMinifig(int p_to)
{
	sNetMessage3 msg;
	int id = gpNetworkManager->VTable0x60();
	int index = FUN_inline_FindPlayer(id);
	msg.m_flag = p_to != -1;
	msg.m_vec = m_players[index].m_unk0x30;
	gpNetworkManager->VTable0x48(&msg, 0x18, (p_to != -1) ? 3 : 0x4b, p_to, m_pool.GetTracker());
}

// FUNCTION: LEGORACERS2 0x4942f0
void cNetworkControl::FUN_004942f0(int p_to)
{
	sNetMessage29 msg;
	msg.m_type = 0x29;
	msg.m_value = 1;
	gpNetworkManager->VTable0x48(&msg, 8, 2, p_to, &p_to);
}

// FUNCTION: LEGORACERS2 0x494330
void cNetworkControl::FUN_00494330(int p_to)
{
	sNetMessage29 msg;
	msg.m_type = 0x29;
	msg.m_value = 2;
	gpNetworkManager->VTable0x48(&msg, 8, 2, p_to, &p_to);
}

// FUNCTION: LEGORACERS2 0x494370
void cNetworkControl::FUN_00494370(int p_to)
{
	sNetMessage29 msg;
	msg.m_type = 0x29;
	msg.m_value = 4;
	gpNetworkManager->VTable0x48(&msg, 8, 2, p_to, &p_to);
}

// FUNCTION: LEGORACERS2 0x4943b0
void cNetworkControl::ServerStartingPreRace()
{
	if (m_serverState == 2) {
		sNetMessage29 msg;
		msg.m_type = 0x15;
		msg.m_value = 0;
		gpNetworkManager->VTable0x48(&msg, 8, 0xb, 0, m_pool.GetTracker());
		for (int i = 0; i < 8; i++) {
			m_players[i].m_unk0x28 = 1;
			m_players[i].m_unk0x24 = 0;
		}
	}
}

// FUNCTION: LEGORACERS2 0x4949a0
int cNetworkControl::CheckDataIsPresent(float p_time)
{
	int result = 0;
	m_countdown = m_countdown - p_time;
	if (m_countdown < 0.0f) {
		result = 1;
		m_countdown = k_unk0x5342b8;
		for (int i = 0; i < 8; i++) {
			sNetPlayer* player = &m_players[i];
			int id = player->m_id;
			if (id != -1) {
				if (id != gpNetworkManager->VTable0x60()) {
					if ((player->m_flags & 1) == 0) {
						FUN_004942f0(id);
						result = 0;
					}

					if ((player->m_flags & 2) == 0) {
						FUN_00494330(id);
						result = 0;
					}

					if ((player->m_flags & 4) == 0) {
						FUN_00494370(id);
						result = 0;
					}
				}
			}
		}

	}

	return result;
}

// FUNCTION: LEGORACERS2 0x494a50
void cNetworkControl::LoadingComplete()
{
	sNetMessage29 msg;
	msg.m_type = 0xc;
	msg.m_value = 0;
	cRandom* random = GetRandomWrapper();
	int seed = m_unk0x2b08;
	random->m_unk0x40 = seed;
	random->m_unk0x44 = seed;
	gpNetworkManager->VTable0x48(&msg, 8, 0x13, 0, m_pool.GetTracker());
	if (m_mode == 1) {
		m_serverState = 6;
		m_countdown = 5.0f;
		return;
	}

	m_clientState = 8;
	m_countdown = 5.0f;
}

// FUNCTION: LEGORACERS2 0x494ae0
void cNetworkControl::BroadcastSyncPulse()
{
	sNetMessage29 msg;
	msg.m_type = 0x17;
	msg.m_value = 0;
	gpNetworkManager->VTable0x48(&msg, 8, 0x4b, 0, m_pool.GetTracker());
}

// FUNCTION: LEGORACERS2 0x494b20
void cNetworkControl::GetMyDataFromGameManager()
{
	int index = FUN_inline_FindPlayer(gpNetworkManager->VTable0x60());
	m_players[index].m_unk0x30 = FUN_inline_NetSettings()->m_unk0x370;
	*(sNetBlob*) &m_players[index].m_unk0x40 = FUN_inline_NetSettings()->m_blob;
	m_players[index].m_name = FUN_inline_NetProfile()->m_name;
	if (m_mode == 1) {
		m_unk0x27f0 = FUN_inline_NetSettings()->m_unk0x08;
		m_unk0x27f8 = FUN_inline_NetSettings()->m_unk0x10;
		m_unk0x27f4 = FUN_inline_NetSettings()->m_unk0x0c;
		m_laps = ((int*) FUN_inline_NetProfile())[(FUN_inline_NetSettings()->m_unk0x0c + 2) * 5 + FUN_inline_NetSettings()->m_unk0x10];
		MyPrintf("Server thinks there are %d laps", m_laps);
		if (m_unk0x27f0 == 2) {
			m_numRecs = FUN_inline_NetSettings()->m_unk0x1a6c;
			for (int i = 0; i < m_numRecs; i++) {
				m_unk0x2ae0[i] = FUN_inline_NetSettings()->m_unk0x1ac8[i];
				m_unk0x2a90[i] = FUN_inline_NetSettings()->m_unk0x1a78[i];
				m_unk0x2ab8[i] = FUN_inline_NetSettings()->m_unk0x1aa0[i];
			}

			m_laps = FUN_inline_NetSettings()->m_unk0x1ac8[0];
		}
	}

	m_players[index].m_flags = 7;
}

// FUNCTION: LEGORACERS2 0x494cd0
sNetName* cNetworkControl::FUN_00494cd0(int p_index)
{
	if ((m_players[p_index].m_flags & 1) == 0 || p_index >= m_numPlayers) {
		return 0;
	}

	return &m_players[p_index].m_name;
}

// FUNCTION: LEGORACERS2 0x494d10
void cNetworkControl::NetworkRacerFinished(int p_id)
{
	int index = FUN_inline_FindPlayer(p_id);
	if (m_mode == 2) {
		m_players[index].m_unk0x1c = 1;
	}

	if (p_id == gpNetworkManager->VTable0x60()) {
		if (m_mode == 1) {
			m_serverState = 8;
			return;
		}

		m_clientState = 10;
	}
}

// FUNCTION: LEGORACERS2 0x494d80
int cNetworkControl::CanEndRace()
{
	int count = 0;
	int i;
	for (i = 0; i < 8; i++) {
		if (m_players[i].m_unk0x1c != 0) {
			count++;
		}
	}

	if (count != m_numPlayers - 1 && m_unk0x2a88 == 0) {
		return 0;
	}

	for (i = 0; i < 8; i++) {
		m_players[i].m_unk0x1c = 0;
	}

	return 1;
}

// FUNCTION: LEGORACERS2 0x494de0
void cNetworkControl::ThatsItManGameOverManGameOver()
{
	sNetMessage29 msg;
	msg.m_type = 0x1b;
	msg.m_value = 0;
	gpNetworkManager->VTable0x48(&msg, 8, 0xb, 0, m_pool.GetTracker());
}

// FUNCTION: LEGORACERS2 0x494e20
void cNetworkControl::LetsGoNextRaceDriverTypePeople()
{
	sNetMessage29 msg;
	msg.m_type = 0x1c;
	msg.m_value = 1;
	gpNetworkManager->VTable0x48(&msg, 8, 0xb, 0, m_pool.GetTracker());
}

// FUNCTION: LEGORACERS2 0x494e60
void cNetworkControl::IQuiteEnjoyedThatSoLetsDoItAgain()
{
	sNetMessage29 msg;
	msg.m_type = 0x1e;
	msg.m_value = 1;
	gpNetworkManager->VTable0x48(&msg, 8, 0xb, 0, m_pool.GetTracker());
}

// FUNCTION: LEGORACERS2 0x494420
void cNetworkControl::ServerStartingRace()
{
	int count;
	int ids[8];
	sNetMessage16 msg;
	gpNetworkManager->VTable0x68(ids, &count);
	cRandomFloat* rf = &GetRandomWrapper()->m_float1;
	int n = FUN_inline_FloatToInt((FUN_inline_NextFloat(rf) - 1.0f) * 10.0f);
	int i;
	if (n > 0) {
		do {
			int* p = ids;
			for (int j = 0; j < count - 1; j++, p++) {
				rf = &GetRandomWrapper()->m_float1;
				if (FUN_inline_NextFloat2(rf) - 1.0f > 0.5f) {
					int a = p[0];
					int b = p[1];
					p[1] = a;
					p[0] = b;
				}
			}

			n--;
		} while (n != 0);
	}

	int timer = gpTimer()->VTable0x08();
	float maxTime = 0.0f;
	for (i = 0; i < count; i++) {
		int index = FUN_inline_FindPlayer(ids[i]);
		if (maxTime < m_players[index].m_unk0x24) {
			maxTime = m_players[index].m_unk0x24;
		}
	}

	msg.m_type = 0x16;
	maxTime = maxTime / (float) (int) (gpControlInterface->m_ticksPerFrame * 1000 / gpControlInterface->m_rate - 5);
	int frames = FUN_inline_FloatToInt(maxTime);
	msg.m_frames = frames + 5;
	msg.m_unk0x0c = m_unk0x27f8;
	msg.m_unk0x04 = m_unk0x27f0;
	msg.m_unk0x08 = m_unk0x27f4;
	msg.m_laps = m_laps;
	msg.m_count = count;
	if (msg.m_unk0x04 == 2) {
		msg.m_numRecs = m_numRecs;
		for (i = 0; i < m_numRecs; i++) {
			msg.m_recsA[i] = m_unk0x2a90[i];
			msg.m_recsB[i] = m_unk0x2ab8[i];
			msg.m_recsC[i] = m_unk0x2ae0[i];
		}

		msg.m_laps = m_unk0x2ae0[0];
	}

	for (i = 0; i < count; i++) {
		msg.m_ids[i] = ids[i];
	}

	msg.m_timer = timer;
	gpNetworkManager->VTable0x48(&msg, 0xbc, 0xb, ids[0], m_pool.GetTracker());
}

// Drops the players that have been missing from the controller sync's list for more than two seconds
// and adds the ones that have appeared.
// FUNCTION: LEGORACERS2 0x494670
void cNetworkControl::MaintainPlayerData(float p_time)
{
	if (m_clientState == 7 || m_serverState == 5 || m_clientState == 8 || m_serverState == 6) {
		return;
	}

	int ids[8];
	int i;
	gpNetworkManager->VTable0x68(ids, &m_numPlayers);

	if (m_clientState >= 4 || m_serverState >= 2) {
		for (int slot = 0; slot < 8; slot++) {
			sNetPlayer* player = &m_players[slot];
			int id = player->m_id;
			int found = 0;
			if (id < 0) {
				continue;
			}

			for (i = 0; i < m_numPlayers; i++) {
				if (ids[i] == id) {
					found = 1;
				}
			}

			if (!found) {
				if ((*(float*) &player->m_unk0x18 = p_time + *(float*) &player->m_unk0x18) > k_unk0x5342b8) {
					if (id == gpNetworkManager->VTable0x64() && m_mode == 2) {
						if (m_clientState == 4) {
							FUN_00493930();
							g_unk0x5544a8->PopMenu(1, 1);
							sVec2 pos(0.5f, 0.5f);
							FUN_inline_Unk554470()->m_unk0x8c->FUN_00423a30(0x10c, &pos, 0.8f);
							m_timer = 5.0f;
						}
						else {
							for (i = 0; i < FUN_inline_NetSettings()->m_numRacers; i++) {
								if (FUN_inline_NetSettings()->m_racers[i]->m_unk0x68 == 3) {
									FUN_inline_NetSettings()->m_racers[i]->SetRacerControl(2);
								}
							}

							m_unk0x2a88 = 1;
							sVec2 pos(0.5f, 0.5f);
							FUN_inline_Unk554470()->m_unk0x8c->FUN_00423a30(0x10c, &pos, 0.8f);
							m_timer = 5.0f;
						}
					}
					else if ((m_serverState < 7 || m_serverState >= 10) && (m_clientState < 9 || m_clientState >= 12)) {
						FILL_MEMORY(player, 0, 0x334, fillA);
						player->m_id = -1;
						player->m_unk0x28 = 0;
						player->m_unk0x2c = -1;
					}
				}
			}
			else {
				*(float*) &player->m_unk0x18 = 0.0f;
			}
		}
	}

	for (int n = 0; n < m_numPlayers; n++) {
		if (FUN_inline_FindPlayer(ids[n]) == -1) {
			for (i = 0; i < 8; i++) {
				if (m_players[i].m_id == -1) {
					FILL_MEMORY(&m_players[i], 0, 0x334, fillB);
					m_players[i].m_id = ids[n];
					m_players[i].m_unk0x28 = 0;
					// The original stores -1 into the +0x2c field of slot n, not of the new slot.
					m_players[n].m_unk0x2c = -1;
					i = 8;
				}
			}
		}
	}
}

// SYNTHETIC: LEGORACERS2 0x493690
// cNetworkControl::`scalar deleting destructor'
