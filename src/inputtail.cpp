#include "inputtail.h"

#include <string.h>

int FUN_004aed00(LPDIRECTINPUTDEVICE8 p_device, HRESULT p_result, const char* p_what);

// FUNCTION: LEGORACERS2 0x4af000
int cInputManager::VTable0x00(int p_time)
{
	for (int i = 0; i < m_numDevices; i++) {
		if (m_devices[i]->VTable0x24()) {
			m_devices[i]->VTable0x18(p_time);
		}
	}

	return 1;
}

// FUNCTION: LEGORACERS2 0x4af050
void cInputManager::VTable0x08()
{
	for (unsigned int i = 0; i < m_numDevices; i++) {
		m_devices[i]->VTable0x20();
		delete m_devices[i];
	}

	m_directInput->Release();
}

// FUNCTION: LEGORACERS2 0x4af090
void cInputManager::FUN_004af090(cInputDevice* p_device)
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

	g_unk0x653114 = p_device->m_device->GetCapabilities(caps);
	FUN_004aed00(p_device->m_device, g_unk0x653114, "IDirectInputDevice8_GetCapabilities");
	p_device->FUN_004af1e0();

	m_devices[m_numDevices] = p_device;
	m_numDevices++;
}

// FUNCTION: LEGORACERS2 0x4af130
void cInputManager::FUN_004af130()
{
	for (unsigned int i = 0; i < m_numDevices; i++) {
		if (m_devices[i]->m_active) {
			g_unk0x653114 = m_devices[i]->m_device->Acquire();
		}
	}
}

// FUNCTION: LEGORACERS2 0x4af170
void cInputManager::VTable0x0c()
{
	for (unsigned int i = 0; i < m_numDevices; i++) {
		if (m_devices[i]->m_active) {
			m_devices[i]->VTable0x00(1);
		}
	}
}

// FUNCTION: LEGORACERS2 0x4af1a0
cInputDevice* cInputManager::VTable0x10(int p_index, int p_type)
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
void cInputDevice::FUN_004af1e0()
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

extern cInputManager g_unk0x653080; // 0x653080 (joystick.h)
class cControllerInputManager;       // controller.h's view of the same object

// GLOBAL: LEGORACERS2 0x549e80
cControllerInputManager* g_unk0x549e80 = (cControllerInputManager*) &g_unk0x653080;
