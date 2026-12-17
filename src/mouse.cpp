#include "mouse.h"

#include "maths.h"

// UNSURE-NAME
// GLOBAL: LEGORACERS2 0x6e4554
HRESULT g_mouseRangeResult;

// GLOBAL: LEGORACERS2 0x536e5c
const float g_mouseScale = 0.015686275f;

// FUNCTION: LEGORACERS2 0x4ec3f0
int cMouseDevice::SetAxisRange(const DIDEVICEOBJECTINSTANCE* p_object)
{
	if (p_object->dwType & 1) {
		DIPROPRANGE range;
		range.diph.dwSize = sizeof(DIPROPRANGE);
		range.diph.dwHeaderSize = sizeof(DIPROPHEADER);
		range.diph.dwObj = p_object->dwOfs;
		range.diph.dwHow = DIPH_BYOFFSET;
		range.lMin = -255;
		range.lMax = 255;
		g_mouseRangeResult = m_device->SetProperty(DIPROP_RANGE, &range.diph);
	}

	return 1;
}

// FUNCTION: LEGORACERS2 0x4ec450
BOOL CALLBACK EnumMouseObjectsCallback(LPCDIDEVICEOBJECTINSTANCE p_object, LPVOID p_ref)
{
	return ((cMouseDevice*) p_ref)->SetAxisRange(p_object);
}

// FUNCTION: LEGORACERS2 0x4ec470
int cMouseDevice::UpdateFromHardware(int p_flag)
{
	if (m_device) {
		g_mouseRangeResult = m_device->GetDeviceState(sizeof(DIMOUSESTATE), &m_state);

		if (g_mouseRangeResult) {
			g_mouseRangeResult = m_device->Acquire();

			if (!g_mouseRangeResult) {
				g_mouseRangeResult = m_device->GetDeviceState(sizeof(DIMOUSESTATE), &m_state);
			}
		}
	}

	return 1;
}

// FUNCTION: LEGORACERS2 0x4ec4d0
int cMouseDevice::IsButtonDown(unsigned int p_button)
{
	if (p_button >= m_caps.dwButtons) {
		return 0;
	}

	return m_state.rgbButtons[p_button] != 0;
}

// FUNCTION: LEGORACERS2 0x4ec500
float cMouseDevice::GetAxisPosition(int p_axis)
{
	float value = 0.0f;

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
	}

	if (value < -1.0f) {
		value = -1.0f;
	}
	else if (value > 1.0f) {
		value = 1.0f;
	}

	return value;
}
