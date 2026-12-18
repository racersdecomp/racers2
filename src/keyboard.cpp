#include "keyboard.h"

#include "maths.h"

#include "asmmem.h"

// UNSURE-NAME
// GLOBAL: LEGORACERS2 0x6e455c
HRESULT g_keyboardStateResult;

// FUNCTION: LEGORACERS2 0x4ec590
int cKeyboardDevice::UpdateFromHardware(int p_flag)
{
	if (Device) {
		g_keyboardStateResult = Device->GetDeviceState(sizeof(m_Keys), m_Keys);

		if (g_keyboardStateResult) {
			g_keyboardStateResult = Device->Acquire();

			if (!g_keyboardStateResult) {
				g_keyboardStateResult = Device->GetDeviceState(sizeof(m_Keys), m_Keys);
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
