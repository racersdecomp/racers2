#ifndef INPUTSTATE_H
#define INPUTSTATE_H

#include "inputdevice.h"

// Input device state (0x42af50 - 0x42b3a0). Four devices (0 - 3); each has a 16 byte record at
// 0x04 + 0x10 * device. Names are guesses.

// Raw input of one device as delivered by the platform layer (a mouse, or a pad's buttons and stick).
// SIZE 0x04
struct sRawInput {
	void FUN_00427470(); // clear (0x427470, gameflow.cpp)

	unsigned char m_buttons[2]; // 0x00 high byte first
	union {
		short m_axes;           // 0x02
		signed char m_d[2];     // 0x02 dx, dy
	};
};

// SIZE 0x10. The methods are in the engine (0x4b92b0, 0x4b9370), not decompiled.
struct sEdgeControlData {
	void CalculateEdgeValues(const sRawInput* p_raw);       // update from the raw input
	void MergeControlData(const sEdgeControlData* p_other); // or the other record in

	unsigned int m_buttons;      // 0x00
	unsigned int m_pressed;      // 0x04 newly pressed buttons
	unsigned int AxesBits;        // 0x08 bits 0 / 1: x < / > 0, 2 / 3: y < / > 0
	unsigned int EdgeAxesBits; // 0x0c
};

class cSecondaryControls {
public:
	void ShutDown(); // PS2 name (no PC body; return type not attested)
	// Inline in the original (expanded in cSecondaryManager::InitialiseObject 0x4270a0): clears the mask and the four records,
	// then the raw mouse input. The records are cleared here in a pointer loop and not through a record constructor:
	// one more declaration in this header flips a symbol tie in 0x446790 (G10; same code in 0x4270a0).
	cSecondaryControls() : m_enabled(0)
	{
		sEdgeControlData* r = m_devices;
		for (int i = 4; i != 0; i--, r++) {
			r->EdgeAxesBits = 0;
			r->AxesBits = 0;
			r->m_pressed = 0;
			r->m_buttons = 0;
		}

		MouseControlData.FUN_00427470();
	}
	void Initialise();                        // 0x42af70 (608 bytes): sets up the devices; not decompiled
	cSecondaryControls& SetControllerActive(int p_device);    // enable a device
	int IsControllerActive(int p_device);             // is a device enabled
	void ReadSecondaryControllerData(int p_mask);              // poll the devices in the mask
	sEdgeControlData* GetEdgeControlData(int p_device);
	int AnyControllerActivity();                         // any input from an enabled device
	int KeyboardPauseButtonPressed();                         // bit 6 of device 2's pressed buttons after polling
	unsigned int ReadButtons();                // buttons of the devices 0 - 2 ored
	int GetPauseButton(eDeviceType p_set);     // a count from one of two key tables

	unsigned int m_enabled; // 0x00 bit mask of enabled devices
	sEdgeControlData m_devices[4]; // 0x04
	sRawInput MouseControlData;                // 0x44 raw input of device 3 (the mouse)
};

#endif // INPUTSTATE_H
