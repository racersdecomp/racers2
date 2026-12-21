#include "Engine/Input/Keyboard Device.h"

#include "Engine/Core/maths.h"

#include "Engine/Core/Asm Memory.h"

// UNSURE-NAME (NAME-FIT)
// GLOBAL: LEGORACERS2 0x6e455c
HRESULT g_keyboardResult;

// FUNCTION: LEGORACERS2 0x4ec590
int cKeyboardDevice::UpdateFromHardware(int p_flag)
{
	if (Device) {
		g_keyboardResult = Device->GetDeviceState(sizeof(m_Keys), m_Keys);

		if (g_keyboardResult) {
			g_keyboardResult = Device->Acquire();

			if (!g_keyboardResult) {
				g_keyboardResult = Device->GetDeviceState(sizeof(m_Keys), m_Keys);
				return 1;
			} else {
				void* zeroDst = m_Keys;
				ZERO_VARS(zeroDst, 0x100, keyZero);
			}
		}
	}

	return 1;
}

// FUNCTION: LEGORACERS2 0x4ec630
int cKeyboardDevice::IsButtonDown(unsigned int p_key)
{
	return m_Keys[p_key] >> 7;
}

// FUNCTION: LEGORACERS2 0x4ee050 FOLDED
float cKeyboardDevice::GetButton(int p_button)
{
	return IsButtonDown(p_button) == 1 ? 1.0f : 0.0f;
}
