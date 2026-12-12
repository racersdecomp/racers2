#include "keyboard.h"

#include "maths.h"

#include "asmmem.h"

// GLOBAL: LEGORACERS2 0x6e455c
HRESULT g_unk0x6e455c;

// FUNCTION: LEGORACERS2 0x4ec590
int cKeyboardDevice::UpdateFromHardware(int p_flag)
{
	if (m_device) {
		g_unk0x6e455c = m_device->GetDeviceState(sizeof(m_keys), m_keys);

		if (g_unk0x6e455c) {
			g_unk0x6e455c = m_device->Acquire();

			if (!g_unk0x6e455c) {
				g_unk0x6e455c = m_device->GetDeviceState(sizeof(m_keys), m_keys);
				return 1;
			} else {
				void* zeroDst = m_keys;
				ZERO_VARS(zeroDst, 0x100, keyZero);
			}
		}
	}

	return 1;
}

// FUNCTION: LEGORACERS2 0x4ec630
int cKeyboardDevice::IsButtonDown(unsigned int p_key)
{
	return m_keys[p_key] >> 7;
}
