// This unit's pi (0x5305d4, the first thing in its .rdata); match-only naming so reccmp pairs it (rule D3).
// GLOBAL: LEGORACERS2 0x5305d4
static const float c_pi = 3.1415927f;
#define LR2_UNIT_PI c_pi

#include "speedconv.h"
#include "inputstate.h"

#include "maths.h"
#include "stubs.h"
#include "gamemanager.h"
#include "gameview.h"
#include "inputstate.h"
#include "mousecursor.h"
#include "controller.h"

// ci-ui merge: views of other units forward inline to the real classes.
#include "aisupervisor.h"


// 0x42af50 (jmp thunk) / 0x42af60: dynamic initialiser of this unit's DOUBLE_PI (0x56b954), from
// maths.h. Not annotated.

// Key / button codes (probably DirectInput scan codes: 0xcb left, 0xcd right, 0xc8 up, 0xd0 down,
// 0x1c enter, 0x01 escape, 0x50 / 0x48 / 0x4b / 0x4d keypad) followed by a second table.
// GLOBAL: LEGORACERS2 0x5305e0
const int SecKeyboardMappings[11] = { 0xcb, 0xcd, 0xc8, 0xd0, 0x1c, 0x1, 0x50, 0x48, 0x4b, 0x4d, 0x1 };

// GLOBAL: LEGORACERS2 0x53060c
const int g_inputKeysB[9] = { 0x0, 0x4, 0x5, 0x2, 0x6, 0x7, 0x8, 0x1, 0x3 };

// Enable the devices that exist (the first two joysticks, the keyboard; the mouse is always) and
// give each its controller record and its default bindings: joystick = stick axes plus the buttons
// of g_inputKeysB, keyboard = the arrow keys, enter, escape and keypad keys of SecKeyboardMappings,
// mouse = two axes and 12 buttons.
// FUNCTION: LEGORACERS2 0x42af70
void cSecondaryControls::Initialise()
{
	cHudResources* game = g_unk0x554470;
	int device;

	if (gpInputSystem->VTable0x10(0, tJoystick)) {
		FUN_0042b1e0(0);
	}
	if (gpInputSystem->VTable0x10(1, tJoystick)) {
		FUN_0042b1e0(1);
	}
	if (gpInputSystem->VTable0x10(0, tKeyboard)) {
		FUN_0042b1e0(2);
	}

	for (device = 0; device < 4; device++) {
		if (IsControllerActive(device)) {
			if (device != 3) {
				gpControlInterface->AssignControls(game, device, 0, 0);
				gpControlInterface->GetController(game, device, 0, 1)->m_unk0x174 = 1;
			}
			else {
				gpControlInterface->AssignControls(game, 3, 1, 0);
			}

			switch (device) {
			case 0:
			case 1: {
				sControllerBinding binding;
				binding.m_deviceType = tJoystick;
				binding.m_deviceId = device;
				for (int j = 0; j < 11; j++) {
					if (j < 2) {
						binding.m_target = 0;
						binding.m_targetIndex = j & 1;
						binding.m_inputType = 0;
						binding.m_inputIndex = j & 1;
					}
					else {
						binding.m_target = 3;
						binding.m_targetIndex = j - 2;
						binding.m_inputType = 6;
						binding.m_inputIndex = g_inputKeysB[j - 2];
					}
					gpControlInterface->AddNewMapping(game, device, &binding);
				}
				break;
			}
			case 2: {
				sControllerBinding binding;
				binding.m_deviceType = tKeyboard;
				binding.m_deviceId = 0;
				binding.m_inputType = 6;
				for (int j = 0; j < 11; j++) {
					if (j < 4) {
						binding.m_target = (j & 1) ? 2 : 1;
						binding.m_targetIndex = ((unsigned int) j >> 1) & 1;
						binding.m_inputIndex = SecKeyboardMappings[j];
					}
					else {
						binding.m_target = 3;
						binding.m_targetIndex = j - 4;
						binding.m_inputIndex = SecKeyboardMappings[j];
					}
					gpControlInterface->AddNewMapping(game, 2, &binding);
				}
				binding.m_target = 3;
				binding.m_targetIndex = 9;
				binding.m_inputIndex = 1;
				gpControlInterface->AddNewMapping(game, 2, &binding);
				break;
			}
			case 3: {
				sControllerBinding binding;
				binding.m_deviceType = tMouse;
				binding.m_deviceId = 0;
				for (int j = 0; j < 14; j++) {
					if (j < 2) {
						binding.m_target = 0;
						binding.m_targetIndex = j;
						binding.m_inputType = 3;
						binding.m_inputIndex = j;
					}
					else {
						binding.m_target = 3;
						binding.m_targetIndex = j - 2;
						binding.m_inputType = 6;
						binding.m_inputIndex = j - 2;
					}
					gpControlInterface->AddNewMapping(game, 3, &binding);
				}
				break;
			}
			}
		}
	}
}

// FUNCTION: LEGORACERS2 0x42b1e0
cSecondaryControls& cSecondaryControls::FUN_0042b1e0(int p_device)
{
	m_enabled |= 1 << p_device;
	return *this;
}

// FUNCTION: LEGORACERS2 0x42b200
int cSecondaryControls::IsControllerActive(int p_device)
{
	return (m_enabled & (1 << p_device)) != 0;
}

// FUNCTION: LEGORACERS2 0x42b220
void cSecondaryControls::ReadSecondaryControllerData(int p_mask)
{
	cHudResources* game = g_unk0x554470;
	for (int i = 0; i < 4; i++) {
		if ((p_mask & (1 << i)) && IsControllerActive(i)) {
			sRawInput raw;
			raw.m_axes = 0;
			raw.m_buttons[0] = 0;
			raw.m_buttons[1] = 0;
			gpControlInterface->ReadController(game, (sControllerState*) &raw, i, i != 3);
			m_devices[i].CalculateEdgeValues(&raw);
			if (i == 3) {
				MouseControlData = raw;
			}
		}
	}
}

// FUNCTION: LEGORACERS2 0x42b2b0
sEdgeControlData* cSecondaryControls::GetEdgeControlData(int p_device)
{
	return &m_devices[p_device];
}

// FUNCTION: LEGORACERS2 0x42b2c0
int cSecondaryControls::AnyControllerActivity()
{
	for (int i = 0; i < 4; i++) {
		if (IsControllerActive(i) && (m_devices[i].EdgeAxesBits != 0 || m_devices[i].m_pressed != 0)) {
			return 1;
		}
	}
	return 0;
}

// FUNCTION: LEGORACERS2 0x42b300
int cSecondaryControls::KeyboardPauseButtonPressed()
{
	if (!IsControllerActive(2)) {
		return 0;
	}
	ReadSecondaryControllerData(4);
	signed char* pressed = (signed char*) &m_devices[2].m_pressed;
	unsigned int b = *pressed;
	return (b & 0x40) >> 6;
}

// FUNCTION: LEGORACERS2 0x42b330
unsigned int cSecondaryControls::ReadButtons()
{
	unsigned int buttons = 0;
	ReadSecondaryControllerData(-1);
	for (int i = 0; i < 4; i++) {
		if (IsControllerActive(i) && i != 3) {
			buttons |= m_devices[i].m_buttons;
		}
	}
	return buttons;
}

// FUNCTION: LEGORACERS2 0x42b370
int cSecondaryControls::FUN_0042b370(eDeviceType p_set)
{
	const int* table = g_inputKeysB;
	int n = 6;
	if (p_set == tKeyboard) {
		table = SecKeyboardMappings;
		n = 10;
	}
	return table[n];
}
