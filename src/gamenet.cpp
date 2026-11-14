#include "gamenet.h"

#include "factoryrefs.h"
#include "maths.h"

#include <string.h>

// Unit 0x493450 - 0x494ea0. The 0x493450 jmp thunk and 0x493460 initialiser come from maths.h; the
// further dynamic initialisers are 0x493480 (g_unk0x578048), 0x4934b0 (g_unk0x578040), 0x4934e0
// (g_unk0x578058, a name), 0x493500 (g_unk0x578044) and 0x493530 (g_unk0x57804c).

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
static sName24 g_unk0x578058("noname");

// GLOBAL: LEGORACERS2 0x578044
static float g_unk0x578044 = 1.0f / 0.5f;

// GLOBAL: LEGORACERS2 0x57804c
static float g_unk0x57804c = 1.0f / k_unk0x5342b4;

// Hand-written fill macro (see display.cpp): immediate size, destination in a spilled local.
#define FILL_MEMORY(p_dst, p_value, p_size, p_label)                                              	{                                                                                              		void* fillDst = (p_dst);                                                                   		__asm mov edx, p_size __asm mov ecx, p_value __asm and ecx, 0xff __asm mov eax, ecx       		__asm shl ecx, 8 __asm or eax, ecx __asm shl ecx, 8 __asm or eax, ecx __asm shl ecx, 8     		__asm or eax, ecx __asm mov ecx, edx __asm mov edi, fillDst __asm shr ecx, 2              		__asm jecxz p_label##_bytes __asm rep stosd __asm p_label##_bytes: __asm mov ecx, edx      		__asm and ecx, 3 __asm je p_label##_done __asm rep stosb __asm p_label##_done:             	}

// FUNCTION: LEGORACERS2 0x493550
int cLR2App::VTable0x38(HWND p_hwnd, UINT p_msg, WPARAM p_wParam, LPARAM p_lParam)
{
	if (p_msg >= 7 && p_msg > 8 && p_msg == 0x102 && g_unk0x5544b0 != 0 &&
		(g_unk0x5544b0->m_serverState == 2 || g_unk0x5544b0->m_clientState == 4) &&
		g_unk0x5544b0->m_unk0x2a84 != 0) {
		g_unk0x5544b0->m_chat.m_keys.FUN_00494f40(p_wParam);
		return 0;
	}

	return 1;
}

// GLOBAL: LEGORACERS2 0x578070
static float g_unk0x578070;

// FUNCTION: LEGORACERS2 0x4935b0
cNetSession::cNetSession(sObjectDesc* p_desc)
	: cObject(9, p_desc, 0), m_state(0), m_mode(3), m_serverState(0xb), m_clientState(0xd),
	  m_gameName("TEST SERVER"), m_countdown(0), m_unk0x27f0(-1), m_unk0x27f4(-1), m_unk0x27f8(-1), m_unk0x2a84(0)
{
	m_state = 1;
}

// FUNCTION: LEGORACERS2 0x4936d0
void cNetSession::FUN_004936d0()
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
	if (g_unk0x5544b0 != 0) {
		g_unk0x5544b0->FUN_00493760(p_id, p_frames);
	}
}

// FUNCTION: LEGORACERS2 0x493760
void cNetSession::FUN_00493760(int p_id, int p_frames)
{
	int index = FUN_inline_FindPlayer(p_id);
	m_players[index].m_unk0x2c = g_unk0x54a330->m_frameOffset + p_frames;
	sNetMessage19 msg;
	msg.m_type = 0x19;
	msg.m_id = p_id;
	msg.m_frame = g_unk0x54a330->m_frameOffset + p_frames;
	g_unk0x549fbc->VTable0x48(&msg, 0xc, 0x4b, 0, m_pool.FUN_00495360());
}

// FUNCTION: LEGORACERS2 0x4937f0
int cNetSession::FUN_004937f0()
{
	g_unk0x549fbc->VTable0x3c(0);
	m_gameName = sName24("xxx's Game");
	m_gameName.m_name[0] = ((char*) g_netProfile->m_name.m_name)[0];
	m_gameName.m_name[1] = ((char*) g_netProfile->m_name.m_name)[2];
	m_gameName.m_name[2] = ((char*) g_netProfile->m_name.m_name)[4];
	int result = g_unk0x549fbc->VTable0x28(&m_gameName);
	if (result != 0) {
		m_serverState = 1;
		g_unk0x549fbc->VTable0x58("TESTNAME");
		m_chat.FUN_00495080();
		m_chat.FUN_00495060();
		g_unk0x549fbc->VTable0x04(FUN_00493740);
	}

	return result;
}

// FUNCTION: LEGORACERS2 0x4938b0
void cNetSession::FUN_004938b0()
{
	g_unk0x549fbc->VTable0x38();
	g_unk0x549fbc->VTable0x04(0);
	FUN_004936d0();
	m_serverState = 0;
	g_unk0x549fbc->VTable0x3c(0);
}

// FUNCTION: LEGORACERS2 0x4938f0
int cNetSession::FUN_004938f0()
{
	g_unk0x549fbc->VTable0x1c();
	m_clientState = 1;
	m_countdown = 5.0f;
	FUN_00493990();
	g_unk0x549fbc->VTable0x04(0);
	return 1;
}

// FUNCTION: LEGORACERS2 0x493930
void cNetSession::FUN_00493930()
{
	if (m_clientState == 1) {
		g_unk0x549fbc->VTable0x20();
	}

	g_unk0x549fbc->VTable0x04(0);
	g_unk0x549fbc->VTable0x34();
	FUN_004936d0();
	m_clientState = 0;
}

// FUNCTION: LEGORACERS2 0x493970
void cNetSession::FUN_00493970()
{
	m_mode = 3;
	g_unk0x554470->m_unk0x8c->FUN_00423a00();
}

// FUNCTION: LEGORACERS2 0x493990
void cNetSession::FUN_00493990()
{
	m_maxSessions = 5;
	g_unk0x549fbc->VTable0x24(m_sessions, &m_maxSessions);
}

// FUNCTION: LEGORACERS2 0x4939c0
int cNetSession::FUN_004939c0(int p_index)
{
	if (p_index < m_maxSessions) {
		g_unk0x549fbc->VTable0x20();
		g_unk0x549fbc->VTable0x2c(p_index);
		m_clientState = 2;
		sVec2 pos(0.5f, 0.5f);
		g_unk0x554470->m_unk0x8c->FUN_00423a30(0x10e, &pos, 0.8f);
		m_timer = 10000.0f;
		return 1;
	}

	return 0;
}

// FUNCTION: LEGORACERS2 0x493a40
int cNetSession::VTable0x18(float p_time)
{
	g_unk0x578070 += p_time;
	if (m_state == 7 && (m_mode == 1 || m_mode == 2)) {
		g_unk0x549fbc->VTable0x54();
		m_pool.FUN_00495390();
	}

	if (m_timer >= 0.0f) {
		m_timer -= p_time;
		if (m_timer <= 0.0f) {
			g_unk0x554470->m_unk0x8c->FUN_00423a00();
		}
	}

	if ((m_serverState >= 7 && m_serverState < 10) || (m_clientState > 8 && m_clientState < 12)) {
		for (int i = 0; i < g_netSettings->m_numRacers; i++) {
			cNetRacer* racer = g_netSettings->m_racers[i];
			int index = FUN_inline_FindPlayer(racer->m_playerId);
			sNetPlayer* player = &m_players[index];
			if (player->m_unk0x2c != -1) {
				unsigned int offset = g_unk0x54a330->m_frameOffset;
				if (player->m_unk0x2c <= g_unk0x54a330->FUN_004b8570() - offset) {
					racer->FUN_00449640(2);
					player->m_unk0x2c = -1;
					FILL_MEMORY(player, 0, 0x334, fill);
					player->m_id = -1;
					player->m_unk0x28 = 0;
					player->m_unk0x2c = -1;
				}
			}
		}
	}

	if (m_mode == 1) {
		FUN_00493c40(p_time);
		return 1;
	}

	if (m_mode == 2) {
		FUN_00493dd0(p_time);
	}

	return 1;
}

// FUNCTION: LEGORACERS2 0x493c40
void cNetSession::FUN_00493c40(float p_time)
{
	if (m_serverState >= 0) {
		FUN_00494670(p_time);
	}

	for (int i = 0; i < 8; i++) {
		if (m_players[i].m_unk0x28 != 0) {
			m_players[i].m_unk0x24 = p_time + m_players[i].m_unk0x24;
		}
	}

	switch (m_serverState) {
	case 1: {
		int id = g_unk0x549fbc->VTable0x60();
		int index = 0;
		while (m_players[index].m_id != id) {
			index++;
			if (index > 7) {
				return;
			}
		}

		if (index != -1) {
			FUN_00494b20();
			g_unk0x549fbc->VTable0x3c(1);
			m_serverState = 2;
			m_chat.m_playerId = g_unk0x549fbc->VTable0x60();
			return;
		}

		break;
	}
	case 2:
		m_chat.FUN_004952b0();
		return;
	case 3:
		if (FUN_004949a0(p_time) != 0) {
			FUN_00494a50();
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
				FUN_00494ae0();
			}
			else {
				FUN_00494420();
			}

			for (int i = 0; i < 8; i++) {
				m_players[i].m_unk0x1c = 0;
			}
		}
	}
	}
}

// FUNCTION: LEGORACERS2 0x4940c0
void cNetSession::FUN_004940c0(int p_to)
{
	sNetMessage4 msg;
	msg.m_type = 4;
	int id = g_unk0x549fbc->VTable0x60();
	int index = FUN_inline_FindPlayer(id);
	msg.m_name = m_players[index].m_name;
	msg.m_flag = p_to != -1;
	g_unk0x549fbc->VTable0x48(&msg, 0x1c, (p_to != -1) ? 3 : 0x4b, p_to, m_pool.FUN_00495360());
}

// FUNCTION: LEGORACERS2 0x494170
void cNetSession::FUN_00494170(int p_to)
{
	sNetMessage2 msg;
	msg.m_type = 2;
	int id = g_unk0x549fbc->VTable0x60();
	int index = FUN_inline_FindPlayer(id);
	msg.m_flag = p_to != -1;
	msg.m_blob = *(sNetBlob*) &m_players[index].m_unk0x40;
	g_unk0x549fbc->VTable0x48(&msg, 0x2fc, (p_to != -1) ? 3 : 0x4b, p_to, m_pool.FUN_00495360());
}

// FUNCTION: LEGORACERS2 0x494220
void cNetSession::FUN_00494220(int p_to)
{
	sNetMessage3 msg;
	msg.m_type = 3;
	int id = g_unk0x549fbc->VTable0x60();
	int index = FUN_inline_FindPlayer(id);
	msg.m_flag = p_to != -1;
	msg.m_vec = m_players[index].m_unk0x30;
	g_unk0x549fbc->VTable0x48(&msg, 0x18, (p_to != -1) ? 3 : 0x4b, p_to, m_pool.FUN_00495360());
}

// FUNCTION: LEGORACERS2 0x4942f0
void cNetSession::FUN_004942f0(int p_to)
{
	sNetMessage29 msg;
	msg.m_type = 0x29;
	msg.m_value = 1;
	g_unk0x549fbc->VTable0x48(&msg, 8, 2, p_to, &p_to);
}

// FUNCTION: LEGORACERS2 0x494330
void cNetSession::FUN_00494330(int p_to)
{
	sNetMessage29 msg;
	msg.m_type = 0x29;
	msg.m_value = 2;
	g_unk0x549fbc->VTable0x48(&msg, 8, 2, p_to, &p_to);
}

// FUNCTION: LEGORACERS2 0x494370
void cNetSession::FUN_00494370(int p_to)
{
	sNetMessage29 msg;
	msg.m_type = 0x29;
	msg.m_value = 4;
	g_unk0x549fbc->VTable0x48(&msg, 8, 2, p_to, &p_to);
}

// FUNCTION: LEGORACERS2 0x4943b0
void cNetSession::FUN_004943b0()
{
	if (m_serverState == 2) {
		sNetMessage29 msg;
		msg.m_type = 0x15;
		msg.m_value = 0;
		g_unk0x549fbc->VTable0x48(&msg, 8, 0xb, 0, m_pool.FUN_00495360());
		for (int i = 0; i < 8; i++) {
			m_players[i].m_unk0x28 = 1;
			m_players[i].m_unk0x24 = 0;
		}
	}
}

// FUNCTION: LEGORACERS2 0x4949a0
int cNetSession::FUN_004949a0(float p_time)
{
	m_countdown = m_countdown - p_time;
	if (m_countdown < 0.0f) {
		int result = 1;
		m_countdown = k_unk0x5342b8;
		for (int i = 0; i < 8; i++) {
			sNetPlayer* player = &m_players[i];
			int id = player->m_id;
			if (id != -1) {
				if (id != g_unk0x549fbc->VTable0x60()) {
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

		return result;
	}

	return 0;
}

// FUNCTION: LEGORACERS2 0x494a50
void cNetSession::FUN_00494a50()
{
	sNetMessage29 msg;
	msg.m_type = 0xc;
	msg.m_value = 0;
	cRandom* random = FUN_004b99b0();
	random->m_unk0x40 = m_unk0x2b08;
	random->m_unk0x44 = m_unk0x2b08;
	g_unk0x549fbc->VTable0x48(&msg, 8, 0x13, 0, m_pool.FUN_00495360());
	if (m_mode == 1) {
		m_serverState = 6;
		m_countdown = 5.0f;
		return;
	}

	m_clientState = 8;
	m_countdown = 5.0f;
}

// FUNCTION: LEGORACERS2 0x494ae0
void cNetSession::FUN_00494ae0()
{
	sNetMessage29 msg;
	msg.m_type = 0x17;
	msg.m_value = 0;
	g_unk0x549fbc->VTable0x48(&msg, 8, 0x4b, 0, m_pool.FUN_00495360());
}

// FUNCTION: LEGORACERS2 0x494b20
void cNetSession::FUN_00494b20()
{
	int index = FUN_inline_FindPlayer(g_unk0x549fbc->VTable0x60());
	sNetPlayer* player = &m_players[index];
	player->m_unk0x30 = g_netSettings->m_unk0x370;
	*(sNetBlob*) &player->m_unk0x40 = g_netSettings->m_blob;
	player->m_name = g_netProfile->m_name;
	if (m_mode == 1) {
		m_unk0x27f0 = g_netSettings->m_unk0x08;
		m_unk0x27f8 = g_netSettings->m_unk0x10;
		m_unk0x27f4 = g_netSettings->m_unk0x0c;
		m_laps = ((int*) g_netProfile)[(g_netSettings->m_unk0x0c + 2) * 5 + g_netSettings->m_unk0x10];
		FUN_004ab3b0("Server thinks there are %d laps", m_laps);
		if (m_unk0x27f0 == 2) {
			m_numRecs = g_netSettings->m_unk0x1a6c;
			for (int i = 0; i < m_numRecs; i++) {
				m_unk0x2ae0[i] = g_netSettings->m_unk0x1ac8[i];
				m_unk0x2a90[i] = g_netSettings->m_unk0x1a78[i];
				m_unk0x2ab8[i] = g_netSettings->m_unk0x1aa0[i];
			}

			m_laps = g_netSettings->m_unk0x1ac8[0];
		}
	}

	player->m_flags = 7;
}

// FUNCTION: LEGORACERS2 0x494cd0
sNetName* cNetSession::FUN_00494cd0(int p_index)
{
	if ((m_players[p_index].m_flags & 1) == 0 || p_index >= m_numPlayers) {
		return 0;
	}

	return &m_players[p_index].m_name;
}

// FUNCTION: LEGORACERS2 0x494d10
void cNetSession::FUN_00494d10(int p_id)
{
	int index = FUN_inline_FindPlayer(p_id);
	if (m_mode == 2) {
		m_players[index].m_unk0x1c = 1;
	}

	if (p_id == g_unk0x549fbc->VTable0x60()) {
		if (m_mode == 1) {
			m_serverState = 8;
			return;
		}

		m_clientState = 10;
	}
}

// FUNCTION: LEGORACERS2 0x494d80
int cNetSession::FUN_00494d80()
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
void cNetSession::FUN_00494de0()
{
	sNetMessage29 msg;
	msg.m_type = 0x1b;
	msg.m_value = 0;
	g_unk0x549fbc->VTable0x48(&msg, 8, 0xb, 0, m_pool.FUN_00495360());
}

// FUNCTION: LEGORACERS2 0x494e20
void cNetSession::FUN_00494e20()
{
	sNetMessage29 msg;
	msg.m_type = 0x1c;
	msg.m_value = 1;
	g_unk0x549fbc->VTable0x48(&msg, 8, 0xb, 0, m_pool.FUN_00495360());
}

// FUNCTION: LEGORACERS2 0x494e60
void cNetSession::FUN_00494e60()
{
	sNetMessage29 msg;
	msg.m_type = 0x1e;
	msg.m_value = 1;
	g_unk0x549fbc->VTable0x48(&msg, 8, 0xb, 0, m_pool.FUN_00495360());
}

// STUB: LEGORACERS2 0x493dd0
void cNetSession::FUN_00493dd0(float p_time)
{
}

// STUB: LEGORACERS2 0x494420
void cNetSession::FUN_00494420()
{
}

// STUB: LEGORACERS2 0x494670
void cNetSession::FUN_00494670(float p_time)
{
}
