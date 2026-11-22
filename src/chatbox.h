#ifndef CHATBOX_H
#define CHATBOX_H

#include "gmglobals.h"

#include "controller.h" // gpNetworkManager (cControllerSync): VTable0x48 sends a message
#include "stubs.h"

// One player slot (0x334 bytes) of the structure behind g_unk0x5544b0.
struct sPlayerSlot {
	int m_id;                 // 0x00
	unsigned short m_name[3]; // 0x04
	char m_unk0x0a[0x334 - 0x0a];
};

// Game state structure; only the parts used so far.
struct sUnk0x5544b0 {
	int FUN_inline_FindPlayer(int p_id)
	{
		for (int i = 0; i < 8; i++) {
			if (m_players[i].m_id == p_id) {
				return i;
			}
		}

		return -1;
	}

	unsigned short* FUN_inline_GetPlayerName(int p_index)
	{
		if (p_index == -1) {
			return 0;
		}

		return m_players[p_index].m_name;
	}

	char m_unk0x0000[0xe50];
	sPlayerSlot m_players[8]; // 0xe50
	char m_unk0x27f0[0x2a84 - 0x27f0];
	int m_unk0x2a84;          // 0x2a84
};


// Ring buffer of 0x40 UTF-16 key codes, 0x8c bytes.
class cKeyQueue {
public:
	cKeyQueue();                         // 0x494f20
	void FUN_00494f40(unsigned short p_key); // push
	unsigned short FUN_00494fb0();           // pop, 0 when empty
	void FUN_00495010();                 // clear the buffer

	unsigned short m_keys[0x40]; // 0x00
	int m_head;                  // 0x80
	int m_tail;                  // 0x84
	int m_busy;                  // 0x88
};

// One line of text: 0x18 UTF-16 characters and a length, 0x34 bytes.
struct sChatLine {
	unsigned short m_text[0x18]; // 0x00
	int m_length;                // 0x30
};

// Chat entry box: line 0 is the line being typed, lines 1..10 are a ring of history lines.
// The name is a guess from the behaviour (0x4a-type network message built in FUN_00495150).
class cChatHandler {
public:
	cChatHandler();                          // 0x495020
	void FUN_00495060();                 // clear the input line
	void FUN_00495080();                 // clear the history
	void FUN_004950c0();                 // advance the history ring and clear its new line
	sChatLine* FUN_00495100(int p_offset);
	cChatHandler* FUN_00495130(unsigned int* p_canAdd);
	void FUN_00495150();                 // enter pressed: add to history, send
	void FUN_004952b0();                 // process queued keys

	sChatLine m_lines[11]; // 0x000
	int m_current;         // 0x23c
	int m_playerId;        // 0x240
	int m_dirty;           // 0x244
	int m_unk0x248;        // 0x248
	cKeyQueue m_keys;      // 0x24c
};

// Pool of 0x80 slots with in-use flags, 0x280 bytes.
class cSlotPool {
public:
	int* FUN_00495360();
	void FUN_00495390();

	int m_slots[0x80];       // 0x000
	char m_used[0x80];       // 0x200
};

#endif // CHATBOX_H
