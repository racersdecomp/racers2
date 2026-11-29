#include "mouse.h"

#include "maths.h"

// GLOBAL: LEGORACERS2 0x6e4554
HRESULT g_unk0x6e4554;

// GLOBAL: LEGORACERS2 0x536e5c
const float g_mouseScale = 0.015686275f;

// FUNCTION: LEGORACERS2 0x4ec3f0
int cMouseDevice::FUN_004ec3f0(const DIDEVICEOBJECTINSTANCE* p_object)
{
	if (p_object->dwType & 1) {
		DIPROPRANGE range;
		range.diph.dwSize = sizeof(DIPROPRANGE);
		range.diph.dwHeaderSize = sizeof(DIPROPHEADER);
		range.diph.dwObj = p_object->dwOfs;
		range.diph.dwHow = DIPH_BYOFFSET;
		range.lMin = -255;
		range.lMax = 255;
		g_unk0x6e4554 = m_device->SetProperty(DIPROP_RANGE, &range.diph);
	}

	return 1;
}

// FUNCTION: LEGORACERS2 0x4ec450
BOOL CALLBACK FUN_004ec450(LPCDIDEVICEOBJECTINSTANCE p_object, LPVOID p_ref)
{
	return ((cMouseDevice*) p_ref)->FUN_004ec3f0(p_object);
}

// FUNCTION: LEGORACERS2 0x4ec470
int cMouseDevice::VTable0x00(int p_flag)
{
	if (m_device) {
		g_unk0x6e4554 = m_device->GetDeviceState(sizeof(DIMOUSESTATE), &m_state);

		if (g_unk0x6e4554) {
			g_unk0x6e4554 = m_device->Acquire();

			if (!g_unk0x6e4554) {
				g_unk0x6e4554 = m_device->GetDeviceState(sizeof(DIMOUSESTATE), &m_state);
			}
		}
	}

	return 1;
}

// FUNCTION: LEGORACERS2 0x4ec4d0
int cMouseDevice::VTable0x04(unsigned int p_button)
{
	if (p_button >= m_caps.dwButtons) {
		return 0;
	}

	return m_state.rgbButtons[p_button] != 0;
}

// FUNCTION: LEGORACERS2 0x4ec500
float cMouseDevice::VTable0x0c(int p_axis)
{
	float value;
	*(int*) &value = 0; // match-only: an integer zero store (CR1); a float 0.0f initialiser changes the layout

	switch (p_axis) {
	case 0:
		value = m_state.lX * g_mouseScale;
		break;
	case 1:
		value = m_state.lY * g_mouseScale;
		break;
	case 2:
		value = m_state.lZ * g_mouseScale;
		break;
	default:
		goto done;
	}

	if (value < -1.0f) {
		return -1.0f;
	}

	if (value > 1.0f) {
		return 1.0f;
	}

done:
	return value;
}
