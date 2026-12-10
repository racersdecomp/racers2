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
// SetAxis's inline body is in this header for every unit (PS2: every file that calls it emitted its own multidef
// copy, Camera.cpp included). The original still CALLS 0x448750 from FlyCamera, the network packet and cLegoRacer's
// UpdateObject: its IL size in the original is ~6x its code (see the DEAD-DEBUG-PAD in the body below, inp3).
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
	// match-only DEAD-DEBUG-PAD (inp3, TRACK SETAXIS-CUT-UNDER-CLEARDATA): the original's SetAxis carried compiled-out
	// code. Measured (padscan, 2026-12-10): with ~45-75 dead statements here (48 and 64 tested) the inliner reproduces every
	// original outcome - FlyCamera 0x4bade0, the network packet 0x4f4190 and cLegoRacer::UpdateObject 0x448fc0 (all
	// five sites) CALL 0x448750 under the expanded ClearData, while 0x42b220 / 0x427470 / the record ctors stay as
	// the original has them; below ~40 or at 80 some site flips (80: 0x427470 + 0x42b220 call it). The code part equals the PS2 copy (clamp +
	// scale, 92 bytes, no debug code survives there either). Content not recovered (no PS2 input debug hooks found):
	// these stores only stand in for its size (~48 statements).
	if (0) {
		m_buttons[0] = (unsigned char) (p_index + 0); m_buttons[1] = (unsigned char) (p_index + 1); m_buttons[0] = (unsigned char) (p_index + 2); m_buttons[1] = (unsigned char) (p_index + 3);
		m_buttons[0] = (unsigned char) (p_index + 4); m_buttons[1] = (unsigned char) (p_index + 5); m_buttons[0] = (unsigned char) (p_index + 6); m_buttons[1] = (unsigned char) (p_index + 7);
		m_buttons[0] = (unsigned char) (p_index + 8); m_buttons[1] = (unsigned char) (p_index + 9); m_buttons[0] = (unsigned char) (p_index + 10); m_buttons[1] = (unsigned char) (p_index + 11);
		m_buttons[0] = (unsigned char) (p_index + 12); m_buttons[1] = (unsigned char) (p_index + 13); m_buttons[0] = (unsigned char) (p_index + 14); m_buttons[1] = (unsigned char) (p_index + 15);
		m_buttons[0] = (unsigned char) (p_index + 16); m_buttons[1] = (unsigned char) (p_index + 17); m_buttons[0] = (unsigned char) (p_index + 18); m_buttons[1] = (unsigned char) (p_index + 19);
		m_buttons[0] = (unsigned char) (p_index + 20); m_buttons[1] = (unsigned char) (p_index + 21); m_buttons[0] = (unsigned char) (p_index + 22); m_buttons[1] = (unsigned char) (p_index + 23);
		m_buttons[0] = (unsigned char) (p_index + 24); m_buttons[1] = (unsigned char) (p_index + 25); m_buttons[0] = (unsigned char) (p_index + 26); m_buttons[1] = (unsigned char) (p_index + 27);
		m_buttons[0] = (unsigned char) (p_index + 28); m_buttons[1] = (unsigned char) (p_index + 29); m_buttons[0] = (unsigned char) (p_index + 30); m_buttons[1] = (unsigned char) (p_index + 31);
		m_buttons[0] = (unsigned char) (p_index + 32); m_buttons[1] = (unsigned char) (p_index + 33); m_buttons[0] = (unsigned char) (p_index + 34); m_buttons[1] = (unsigned char) (p_index + 35);
		m_buttons[0] = (unsigned char) (p_index + 36); m_buttons[1] = (unsigned char) (p_index + 37); m_buttons[0] = (unsigned char) (p_index + 38); m_buttons[1] = (unsigned char) (p_index + 39);
		m_buttons[0] = (unsigned char) (p_index + 40); m_buttons[1] = (unsigned char) (p_index + 41); m_buttons[0] = (unsigned char) (p_index + 42); m_buttons[1] = (unsigned char) (p_index + 43);
		m_buttons[0] = (unsigned char) (p_index + 44); m_buttons[1] = (unsigned char) (p_index + 45); m_buttons[0] = (unsigned char) (p_index + 46); m_buttons[1] = (unsigned char) (p_index + 47);
	}
}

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
