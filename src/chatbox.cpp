#include "speedconv.h"
#include "chatbox.h"

#include "maths.h"

// Unit 0x494ea0-0x4953e0. The 0x494ea0 jmp thunk and 0x494eb0 initialiser come from maths.h;
// 0x494ec0/0x494ed0 and 0x494ef0/0x494f00 are two further dynamic initialisers of float
// globals (not annotated).

// GLOBAL: LEGORACERS2 0x53431c
static const float k_unk0x53431c = 0.8f;
// GLOBAL: LEGORACERS2 0x534320
static const float k_unk0x534320 = 0.25f;

// GLOBAL: LEGORACERS2 0x578078
static float g_unk0x578078 = k_unk0x53431c * 3.0f - k_unk0x53431c;

// GLOBAL: LEGORACERS2 0x578074
static float g_unk0x578074 = 1.0f / k_unk0x534320;

// FUNCTION: LEGORACERS2 0x494f20
cKeyQueue::cKeyQueue()
{
	m_head = 0;
	m_tail = 0;
	m_busy = 0;
	FUN_00495010();
}

// FUNCTION: LEGORACERS2 0x494f40
void cKeyQueue::FUN_00494f40(unsigned short p_key)
{
	if (!m_busy) {
		int next = m_head + 1;
		if (next == 0x40) {
			next = 0;
		}

		if (next != m_tail) {
			m_busy = 1;
			m_keys[m_head] = p_key;
			m_head++;
			if (m_head == 0x40) {
				m_head = 0;
			}
			m_busy = 0;
		}
	}
}

// FUNCTION: LEGORACERS2 0x494fb0
unsigned short cKeyQueue::FUN_00494fb0()
{
	int tail = m_tail;

	if (m_head == tail) {
		return 0;
	}

	if (m_busy) {
		return 0;
	}

	m_busy = 1;
	unsigned short key = m_keys[tail];
	m_tail = tail + 1;
	if (tail + 1 == 0x40) {
		m_tail = 0;
	}
	m_busy = 0;
	return key;
}

// FUNCTION: LEGORACERS2 0x495010
void cKeyQueue::FUN_00495010()
{
	for (int i = 0; i < 0x40; i++) {
		m_keys[i] = 0;
	}
}

// FUNCTION: LEGORACERS2 0x495020
cChatHandler::cChatHandler()
	: m_current(0), m_dirty(1)
{
	ClearEditLine();
	ClearLines();
}

// FUNCTION: LEGORACERS2 0x495060
void cChatHandler::ClearEditLine()
{
	for (int i = 0; i < 0x18; i++) {
		m_lines[0].m_text[i] = 0;
	}
	m_lines[0].m_length = 0;
	m_dirty = 1;
}

// FUNCTION: LEGORACERS2 0x495080
void cChatHandler::ClearLines()
{
	for (int i = 1; i <= 10; i++) {
		for (int j = 0; j < 0x18; j++) {
			m_lines[i].m_text[j] = 0;
		}
	}
	m_current = 9;
	m_dirty = 1;
}

// FUNCTION: LEGORACERS2 0x4950c0
void cChatHandler::FUN_004950c0()
{
	m_current++;
	if (m_current == 10) {
		m_current = 0;
	}

	for (int i = 0; i < 0x18; i++) {
		m_lines[m_current + 1].m_text[i] = 0;
	}
}

// FUNCTION: LEGORACERS2 0x495100
sChatLine* cChatHandler::FUN_00495100(int p_offset)
{
	int index = m_current + 1 + p_offset;
	if (index >= 10) {
		index -= 10;
	}
	return &m_lines[index + 1];
}

// FUNCTION: LEGORACERS2 0x495130
cChatHandler* cChatHandler::FUN_00495130(unsigned int* p_canAdd)
{
	*p_canAdd = (unsigned int) (m_lines[0].m_length < 0x12);
	return this;
}

// FUNCTION: LEGORACERS2 0x495150
void cChatHandler::FUN_00495150()
{
	struct {
		int m_flag;
		unsigned short m_text[0x18];
	} msg;
	char reply[4];

	g_unk0x5544b0->m_unk0x2a84 = 0;

	if (m_lines[0].m_text[0] != 0) {
		msg.m_flag = 1;

		sUnk0x5544b0* state = g_unk0x5544b0;
		int found = state->FUN_inline_FindPlayer(m_playerId);
		unsigned short* name = state->FUN_inline_GetPlayerName(found);
		int i;

		FUN_004950c0();
		m_lines[m_current + 1].m_text[0] = msg.m_text[0] = name[0];
		m_lines[m_current + 1].m_text[1] = msg.m_text[1] = name[1];
		m_lines[m_current + 1].m_text[2] = msg.m_text[2] = name[2];
		m_lines[m_current + 1].m_text[3] = msg.m_text[3] = 0x3a;
		m_lines[m_current + 1].m_text[4] = msg.m_text[4] = 0x20;

		for (i = 0; i < 0x13; i++) {
			m_lines[m_current + 1].m_text[i + 5] = m_lines[0].m_text[i];
			msg.m_text[i + 5] = m_lines[0].m_text[i];
		}

		gpNetworkManager->VTable0x48(&msg, 0x34, 0x4a, m_playerId, reply);
		ClearEditLine();
		m_dirty = 1;
	}
}

// FUNCTION: LEGORACERS2 0x4952b0
void cChatHandler::Update()
{
	cKeyQueue* keys = &m_keys;

	while (keys->m_head != keys->m_tail) {
		unsigned short key = keys->FUN_00494fb0();

		switch (key) {
		case 0:
			break;
		case 10:
		case 13:
			FUN_00495150();
			break;
		case 8:
			if (m_lines[0].m_length > 0) {
				m_lines[0].m_length--;
				m_lines[0].m_text[m_lines[0].m_length] = 0;
				m_dirty = 1;
			}
			break;
		default:
			if (m_lines[0].m_length < 0x12) {
				m_lines[0].m_text[m_lines[0].m_length] = key;
				m_lines[0].m_length++;
				m_dirty = 1;
			}
			break;
		}
	}
}

// FUNCTION: LEGORACERS2 0x495360
int* cPacketTracker::GetTracker()
{
	for (int i = 0; i < 0x80; i++) {
		if (!m_used[i]) {
			m_used[i] = 1;
			return &m_slots[i];
		}
	}

	return 0;
}

// FUNCTION: LEGORACERS2 0x495390
void cPacketTracker::FUN_00495390()
{
	for (int i = 0; i < 0x80; i++) {
		if (m_used[i]) {
			if (gpNetworkManager->VTable0x4c(m_slots[i]) > 1) {
				gpNetworkManager->VTable0x50(m_slots[i]);
				m_used[i] = 0;
			}
		}
	}
}
