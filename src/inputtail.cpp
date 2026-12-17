// This unit's pi (maths.h's g_pi is made an alias of it: one copy in .rdata, rule D3).
// UNSURE-NAME (NAME-FIT)
// GLOBAL: LEGORACERS2 0x535910
static const float c_pi = 3.1415927f;
#define LR2_UNIT_PI c_pi
// NECESSARY name (original unknown): its .bss bucket (rule D10) puts the 2 pi copy after g_inputManager and g_directInputResult, as in
// the original (0x653118); maths.h's DOUBLE_PI would come first.
// UNSURE-NAME (NAME-FIT)
// GLOBAL: LEGORACERS2 0x653118
static const float c_inputTwoPi = c_pi * 2.0f;
#define LR2_UNIT_TWOPI c_inputTwoPi

#include "maths.h"

#include "inputtail.h"
#include "keyboard.h"
#include "mouse.h"
#include "joystick.h"
#include "controller.h"
#include "window.h"

#include <string.h>

#pragma comment(lib, "dinput8.lib")
#pragma comment(lib, "dxguid.lib")

// LIBRARY data of dinput8/dxguid, named so reccmp pairs the original's copies.
// GLOBAL: LEGORACERS2 0x538478
// IID_IDirectInput8A

// GLOBAL: LEGORACERS2 0x5383c8
// GUID_SysKeyboard

// GLOBAL: LEGORACERS2 0x53abfc
// c_dfDIKeyboard

// GLOBAL: LEGORACERS2 0x5383d8
// GUID_SysMouse

// GLOBAL: LEGORACERS2 0x53a9f4
// c_dfDIMouse

// Its initialiser is 0x4aecd0 / 0x4aece0 (the inline constructor), after this unit's 2 pi pair and before 0x4aed00.
// UNSURE-NAME
// GLOBAL: LEGORACERS2 0x653080
cInputManager g_inputManager;

// UNSURE-NAME
// GLOBAL: LEGORACERS2 0x653114
HRESULT g_directInputResult;

// DirectInput result check: 1 on success; on failure reads the device's force feedback state.
// p_what is unused.
// FUNCTION: LEGORACERS2 0x4aed00
int CheckDirectInputResult(LPDIRECTINPUTDEVICE8 p_device, HRESULT p_result, const char* p_what)
{
	if (p_result == 0) {
		return 1;
	}

	if (p_device) {
		p_device->GetForceFeedbackState((LPDWORD) &p_result);
	}
	return 0;
}

// Initialise DirectInput: create the DirectInput 8 object, the keyboard and the mouse (both added
// to the device list and set up in exclusive-free "foreground / non-exclusive" mode), enumerate the
// joysticks (cJoystick objects are added by the enumeration callback) and acquire everything.
// FUNCTION: LEGORACERS2 0x4aed30
int cInputManager::Initialise()
{
	SetActiveWindow(g_appState.m_hwnd);
	g_directInputResult = DirectInput8Create(g_appState.m_hInstance, DIRECTINPUT_VERSION, IID_IDirectInput8A, (void**) &m_directInput, NULL);
	if (g_directInputResult != 0) {
		return 0;
	}

	m_keyboard = new cKeyboardDevice;
	LPDIRECTINPUTDEVICE8 device;
	g_directInputResult = m_directInput->CreateDevice(GUID_SysKeyboard, &device, NULL);
	m_keyboard->m_device = device;
	CheckDirectInputResult(device, g_directInputResult, "CreateDevice");
	g_directInputResult = m_keyboard->m_device->SetCooperativeLevel(g_appState.m_hwnd, DISCL_FOREGROUND | DISCL_NONEXCLUSIVE);
	CheckDirectInputResult(device, g_directInputResult, "IDirectInputDevice8_SetCooperativeLevel");
	g_directInputResult = m_keyboard->m_device->SetDataFormat(&c_dfDIKeyboard);
	CheckDirectInputResult(device, g_directInputResult, "IDirectInputDevice8_SetDataFormat");
	AddDevice(m_keyboard);

	m_mouse = new cMouseDevice;
	g_directInputResult = m_directInput->CreateDevice(GUID_SysMouse, &device, NULL);
	m_mouse->m_device = device;
	CheckDirectInputResult(device, g_directInputResult, "SetDeviceObject");
	g_directInputResult = m_mouse->m_device->SetCooperativeLevel(g_appState.m_hwnd, DISCL_FOREGROUND | DISCL_NONEXCLUSIVE);
	CheckDirectInputResult(device, g_directInputResult, "IDirectInputDevice8_SetCooperativeLevel");
	g_directInputResult = m_mouse->m_device->SetDataFormat(&c_dfDIMouse);
	CheckDirectInputResult(device, g_directInputResult, "IDirectInputDevice8_SetDataFormat");
	AddDevice(m_mouse);

	g_directInputResult = m_mouse->m_device->EnumObjects(EnumMouseObjectsCallback, m_mouse, DIDFT_ALL);
	CheckDirectInputResult(device, g_directInputResult, "IDirectInputDevice8_EnumObjects");
	g_directInputResult = m_directInput->EnumDevices(DI8DEVCLASS_GAMECTRL, EnumJoysticksCallback, NULL, DIEDFL_ATTACHEDONLY);
	CheckDirectInputResult(device, g_directInputResult, "IDirectInput_EnumDevices");

	m_keyboard->m_active = 1;
	m_mouse->m_active = 1;

	int i = 0;
	cInputDevice* pad = gpInputSystem->GetNextDevice(0, tJoystick);
	while (pad != 0) {
		pad->m_active = 1;
		i++;
		pad = gpInputSystem->GetNextDevice(i, tJoystick);
	}

	AcquireDevices();
	return 1;
}

// FUNCTION: LEGORACERS2 0x4af000
int cInputManager::SwitchAllForceFeedback(int p_time)
{
	for (int i = 0; i < m_numDevices; i++) {
		if (m_devices[i]->IsAForceFeedbackDevice()) {
			m_devices[i]->SwitchForceFeedBack(p_time);
		}
	}

	return 1;
}

// FUNCTION: LEGORACERS2 0x4af050
void cInputManager::Shutdown()
{
	for (unsigned int i = 0; i < m_numDevices; i++) {
		m_devices[i]->Shutdown();
		delete m_devices[i];
	}

	m_directInput->Release();
}

// FUNCTION: LEGORACERS2 0x4af090
void cInputManager::AddDevice(cInputDevice* p_device)
{
	DIDEVCAPS* caps = &p_device->m_caps;
	__asm {
		mov edx, 0x2c
		mov ecx, 0
		and ecx, 0xff
		mov eax, ecx
		shl ecx, 8
		or eax, ecx
		shl ecx, 8
		or eax, ecx
		shl ecx, 8
		or eax, ecx
		mov ecx, edx
		mov edi, caps
		shr ecx, 2
		jecxz dwords_done
		rep stosd
	dwords_done:
		mov ecx, edx
		and ecx, 3
		je bytes_done
		rep stosb
	bytes_done:
	}
	caps->dwSize = sizeof(DIDEVCAPS);

	g_directInputResult = p_device->m_device->GetCapabilities(caps);
	CheckDirectInputResult(p_device->m_device, g_directInputResult, "IDirectInputDevice8_GetCapabilities");
	p_device->ReadProductName();

	m_devices[m_numDevices] = p_device;
	m_numDevices++;
}

// FUNCTION: LEGORACERS2 0x4af130
void cInputManager::AcquireDevices()
{
	for (unsigned int i = 0; i < m_numDevices; i++) {
		if (m_devices[i]->m_active) {
			g_directInputResult = m_devices[i]->m_device->Acquire();
		}
	}
}

// FUNCTION: LEGORACERS2 0x4af170
void cInputManager::Update()
{
	for (unsigned int i = 0; i < m_numDevices; i++) {
		if (m_devices[i]->m_active) {
			m_devices[i]->UpdateFromHardware(1);
		}
	}
}

// FUNCTION: LEGORACERS2 0x4af1a0
cInputDevice* cInputManager::GetNextDevice(int p_index, eDeviceType p_type)
{
	int n = 0;
	for (unsigned int i = 0; i < m_numDevices; i++) {
		if (m_devices[i]->m_type == p_type) {
			if (n == p_index) {
				return m_devices[i];
			}
			n++;
		}
	}

	return NULL;
}

// FUNCTION: LEGORACERS2 0x4af1e0
void cInputDevice::ReadProductName()
{
	DIDEVICEINSTANCE info;
	DIDEVICEINSTANCE* p = &info;
	__asm {
		mov edx, 0x244
		mov ecx, 0
		and ecx, 0xff
		mov eax, ecx
		shl ecx, 8
		or eax, ecx
		shl ecx, 8
		or eax, ecx
		shl ecx, 8
		or eax, ecx
		mov ecx, edx
		mov edi, p
		shr ecx, 2
		jecxz dwords_done
		rep stosd
	dwords_done:
		mov ecx, edx
		and ecx, 3
		je bytes_done
		rep stosb
	bytes_done:
	}
	info.dwSize = sizeof(DIDEVICEINSTANCE);

	if (m_device->GetDeviceInfo(&info) == DI_OK) {
		strcpy(m_name, info.tszProductName);
	}
	else {
		m_name[0] = '\0';
	}
}

// GLOBAL: LEGORACERS2 0x549e80
cInputManager* gpInputSystem = &g_inputManager;
