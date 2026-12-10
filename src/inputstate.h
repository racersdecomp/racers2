#ifndef INPUTSTATE_H
#define INPUTSTATE_H

#include "inputdevice.h"

// Input device state (0x42af50 - 0x42b3a0). Four devices (0 - 3); each has a 16 byte record at
// 0x04 + 0x10 * device. Names are guesses.

// Raw input of one device as delivered by the platform layer (a mouse, or a pad's buttons and stick).
// SIZE 0x04
// PS2 cControlData (HighButtons, LowButtons, Axis[2]; Control Generic.cpp). ClearData is a header inline (PS2
// multidef; PS2 body = this SetAxis loop + the two button stores); its PC out-of-line copy 0x427470 has SetAxis
// inlined and folded (one word store). Every record is cleared by its ctor -> ClearData (cLegoRacer's records before
// its vptr store, the network packet after its type). The AI object ctors call 0x427470; the bonus AI ctor (no
// member ctor sites of its own, larger nested share) expands ClearData and calls SetAxis (inp1).
// SetAxis's inline body is visible only in units that define LR2_SETAXIS_INLINE (I9: one definition seen two ways):
// the secondary-controls units expand it (0x427470, 0x42b220); FlyCamera, the network packet and cLegoRacer's
// UpdateObject call 0x448750 although their measured nested budget (250 - 440 IL) would inline the ~72 IL body
// if it were visible. bonusai.cpp sees it so that one unit emits the out-of-line copy.
struct sRawInput {
	sRawInput() { ClearData(); }

	void SetAxis(int p_index, float p_value);
	// FUNCTION: LEGORACERS2 0x427470
	void ClearData()
	{
		for (int i = 0; i < 2; i++) {
			SetAxis(i, 0.0f);
		}
		m_buttons[0] = 0;
		m_buttons[1] = 0;
	}

	unsigned char m_buttons[2]; // 0x00 high byte first
	union {
		short m_axes;           // 0x02
		signed char m_d[2];     // 0x02 dx, dy
	};
};

#ifdef LR2_SETAXIS_INLINE
// FUNCTION: LEGORACERS2 0x448750
inline void sRawInput::SetAxis(int p_index, float p_value)
{
	if (p_value < -1.0f) {
		p_value = -1.0f;
	}
	else if (p_value > 1.0f) {
		p_value = 1.0f;
	}
	m_d[p_index] = (signed char) (int) (p_value * 127.0f);
}
#endif

// SIZE 0x10. The methods are in the engine (0x4b92b0, 0x4b9370), not decompiled.
struct sEdgeControlData {
	sEdgeControlData() { m_buttons = m_pressed = AxesBits = EdgeAxesBits = 0; }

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
	// Inline in the original (expanded in cSecondaryManager::InitialiseObject 0x4270a0): clears the mask, the four
	// records (their constructors, in the array construction loop), then the raw mouse input.
	cSecondaryControls() : m_enabled(0) {}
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
