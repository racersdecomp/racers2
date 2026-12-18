#include "speedconv.h"
#include "inputstate.h"

#include "maths.h"
#include "gamemanager.h"
#include "gameview.h"
#include "inputstate.h"
#include "mousecursor.h"
#include "controller.h"

// ci-ui merge: views of other units forward inline to the real classes.
#include "aisupervisor.h"
#include "gameflow.h"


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
	cSecondaryManager* game = gTheGameManager.m_pSecondaryManager;
	int device;

	if (gpInputSystem->GetNextDevice(0, tJoystick)) {
		SetControllerActive(tSecControllerJoystick1);
	}
	if (gpInputSystem->GetNextDevice(1, tJoystick)) {
		SetControllerActive(tSecControllerJoystick2);
	}
	if (gpInputSystem->GetNextDevice(0, tKeyboard)) {
		SetControllerActive(tSecControllerKeyboard);
	}

	for (device = 0; device < 4; device++) {
		if (IsControllerActive(device)) {
			if (device != tSecControllerMouse) {
				gpControlInterface->AssignControls(game, device, 0, 0);
				gpControlInterface->GetController(game, device, 0, 1)->m_doesNotReplay = 1;
			}
			else {
				gpControlInterface->AssignControls(game, tSecControllerMouse, 1, 0);
			}

			switch (device) {
			case tSecControllerJoystick1:
			case tSecControllerJoystick2: {
				cControllerMapper binding;
				binding.m_deviceType = tJoystick;
				binding.m_deviceId = device;
				for (int j = 0; j < 11; j++) {
					if (j < 2) {
						binding.m_destControlType = tDestControlAxis;
						binding.m_targetIndex = j & 1;
						binding.m_sourceControlType = tSourceControlDigitalAxis;
						binding.m_inputIndex = j & 1;
					}
					else {
						binding.m_destControlType = tDestControlDigitalButton;
						binding.m_targetIndex = j - 2;
						binding.m_sourceControlType = tSourceControlDigitalButton;
						binding.m_inputIndex = g_inputKeysB[j - 2];
					}
					gpControlInterface->AddNewMapping(game, device, binding);
				}
				break;
			}
			case tSecControllerKeyboard: {
				cControllerMapper binding;
				binding.m_deviceType = tKeyboard;
				binding.m_deviceId = 0;
				binding.m_sourceControlType = tSourceControlDigitalButton;
				for (int j = 0; j < 11; j++) {
					if (j < 4) {
						binding.m_destControlType = (j & 1) ? tDestControlAxisPositive : tDestControlAxisNegative;
						binding.m_targetIndex = ((unsigned int) j >> 1) & 1;
						binding.m_inputIndex = SecKeyboardMappings[j];
					}
					else {
						binding.m_destControlType = tDestControlDigitalButton;
						binding.m_targetIndex = j - 4;
						binding.m_inputIndex = SecKeyboardMappings[j];
					}
					gpControlInterface->AddNewMapping(game, tSecControllerKeyboard, binding);
				}
				binding.m_destControlType = tDestControlDigitalButton;
				binding.m_targetIndex = 9;
				binding.m_inputIndex = 1;
				gpControlInterface->AddNewMapping(game, tSecControllerKeyboard, binding);
				break;
			}
			case tSecControllerMouse: {
				cControllerMapper binding;
				binding.m_deviceType = tMouse;
				binding.m_deviceId = 0;
				for (int j = 0; j < 14; j++) {
					if (j < 2) {
						binding.m_destControlType = tDestControlAxis;
						binding.m_targetIndex = j;
						binding.m_sourceControlType = tSourceControlAnalogAxis;
						binding.m_inputIndex = j;
					}
					else {
						binding.m_destControlType = tDestControlDigitalButton;
						binding.m_targetIndex = j - 2;
						binding.m_sourceControlType = tSourceControlDigitalButton;
						binding.m_inputIndex = j - 2;
					}
					gpControlInterface->AddNewMapping(game, tSecControllerMouse, binding);
				}
				break;
			}
			}
		}
	}
}

// FUNCTION: LEGORACERS2 0x42b1e0
cSecondaryControls& cSecondaryControls::SetControllerActive(int p_device)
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
	cSecondaryManager* game = gTheGameManager.m_pSecondaryManager;
	for (int i = 0; i < 4; i++) {
		if ((p_mask & (1 << i)) && IsControllerActive(i)) {
			cControlData raw;
			gpControlInterface->ReadController(game, raw, i, i != tSecControllerMouse);
			m_devices[i].CalculateEdgeValues(raw);
			if (i == tSecControllerMouse) {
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
	if (!IsControllerActive(tSecControllerKeyboard)) {
		return 0;
	}
	ReadSecondaryControllerData(1 << tSecControllerKeyboard);
	char c = m_devices[tSecControllerKeyboard].m_pressed;
	if (c & 0x40) {
		return 1;
	}
	return 0;
}

// FUNCTION: LEGORACERS2 0x42b330
unsigned int cSecondaryControls::ReadButtons()
{
	unsigned int buttons = 0;
	ReadSecondaryControllerData(-1);
	for (int i = 0; i < 4; i++) {
		if (IsControllerActive(i) && i != tSecControllerMouse) {
			buttons |= m_devices[i].m_buttons;
		}
	}
	return buttons;
}

// FUNCTION: LEGORACERS2 0x42b370
int cSecondaryControls::GetPauseButton(eDeviceType p_set)
{
	const int* table = g_inputKeysB;
	int n = 6;
	if (p_set == tKeyboard) {
		table = SecKeyboardMappings;
		n = 10;
	}
	return table[n];
}
