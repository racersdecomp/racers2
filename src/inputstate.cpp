#include "inputstate.h"

#include "maths.h"
#include "stubs.h"
#include "gamemanager.h"
#include "gameview.h"
#include "inputstate.h"
#include "mousecursor.h"

// ci-ui merge: views of other units forward inline to the real classes.
#include "aisupervisor.h"
inline void sInputDeviceRecord::FUN_004b92b0(const sRawInput* p_raw) { ((sAIAnalog*) this)->FUN_004b92b0((const sAIInput*) p_raw); }

// 0x42af50 (jmp thunk) / 0x42af60: dynamic initialiser of this unit's g_twoPi (0x56b954), from
// maths.h. Not annotated.

// Key / button codes (probably DirectInput scan codes: 0xcb left, 0xcd right, 0xc8 up, 0xd0 down,
// 0x1c enter, 0x01 escape, 0x50 / 0x48 / 0x4b / 0x4d keypad) followed by a second table.
// GLOBAL: LEGORACERS2 0x5305e0
const int g_inputKeysA[11] = { 0xcb, 0xcd, 0xc8, 0xd0, 0x1c, 0x1, 0x50, 0x48, 0x4b, 0x4d, 0x1 };

// GLOBAL: LEGORACERS2 0x53060c
const int g_inputKeysB[9] = { 0x0, 0x4, 0x5, 0x2, 0x6, 0x7, 0x8, 0x1, 0x3 };

// STUB: LEGORACERS2 0x42af70
void cInputState::FUN_0042af70()
{
}

// FUNCTION: LEGORACERS2 0x42b1e0
cInputState& cInputState::FUN_0042b1e0(int p_device)
{
	m_enabled |= 1 << p_device;
	return *this;
}

// FUNCTION: LEGORACERS2 0x42b200
int cInputState::FUN_0042b200(int p_device)
{
	return (m_enabled & (1 << p_device)) != 0;
}

// FUNCTION: LEGORACERS2 0x42b220
void cInputState::FUN_0042b220(int p_mask)
{
	cHudResources* game = g_unk0x554470;
	for (int i = 0; i < 4; i++) {
		if ((p_mask & (1 << i)) && FUN_0042b200(i)) {
			sRawInput raw;
			raw.m_axes = 0;
			raw.m_buttons[0] = 0;
			raw.m_buttons[1] = 0;
			g_unk0x54a330->FUN_004b8250(game, (sControllerState*) &raw, i, i != 3);
			m_devices[i].FUN_004b92b0(&raw);
			if (i == 3) {
				m_raw3 = raw;
			}
		}
	}
}

// FUNCTION: LEGORACERS2 0x42b2b0
sInputDeviceRecord* cInputState::FUN_0042b2b0(int p_device)
{
	return &m_devices[p_device];
}

// FUNCTION: LEGORACERS2 0x42b2c0
int cInputState::FUN_0042b2c0()
{
	for (int i = 0; i < 4; i++) {
		if (FUN_0042b200(i) && (m_devices[i].m_stickPressed != 0 || m_devices[i].m_pressed != 0)) {
			return 1;
		}
	}
	return 0;
}

// FUNCTION: LEGORACERS2 0x42b300
int cInputState::FUN_0042b300()
{
	if (!FUN_0042b200(2)) {
		return 0;
	}
	FUN_0042b220(4);
	signed char* pressed = (signed char*) &m_devices[2].m_pressed;
	return (unsigned int) (*pressed & 0x40) >> 6;
}

// FUNCTION: LEGORACERS2 0x42b330
unsigned int cInputState::FUN_0042b330()
{
	unsigned int buttons = 0;
	FUN_0042b220(-1);
	for (int i = 0; i < 4; i++) {
		if (FUN_0042b200(i) && i != 3) {
			buttons |= m_devices[i].m_buttons;
		}
	}
	return buttons;
}

// FUNCTION: LEGORACERS2 0x42b370
int cInputState::FUN_0042b370(int p_set)
{
	const int* table = g_inputKeysB;
	int n = 6;
	if (p_set == 1) {
		table = g_inputKeysA;
		n = 10;
	}
	return table[n];
}
