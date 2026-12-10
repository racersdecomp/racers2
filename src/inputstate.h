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
// UpdateObject (the DEAD-DEBUG-PAD in the body below covers FlyCamera and, with its real extra site, the network
// packet; UpdateObject's 5th record is open, inp3 / inp4).
struct sRawInput {
	sRawInput() { ClearData(); }
	// No user-declared dtor (inp3 NEG: `~sRawInput() {}` adds a site per record and flips 0x497300 / 0x4c8030 /
	// 0x408850 / 0x42b220 / 0x4f4600 to calls; ReadController's static NullData stays at 100 without it).

	void SetAxis(int p_index, float p_value);
	// Axis as a float in [-1, 1] and one bit of the low button byte (cln2). PS2 FlyCamera scales the axis in two
	// steps (* 1/127, then * 1/64: the axis read, then the turn rate); VC6 folds the pair into the PC's single
	// 1/8128 constant. In FlyCamera these 4 calls are the inline sites after its record that make it call SetAxis
	// like the original.
	float GetAxis(int p_index) const { return m_d[p_index] * (1.0f / 127.0f); }
	int GetLowButton(int p_bit) const { return (m_buttons[1] >> p_bit) & 1; }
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
	// match-only DEAD-DEBUG-PAD (inp3, TRACK SETAXIS-CUT-UNDER-CLEARDATA): stands for IL the original's SetAxis may
	// have carried as compiled-out code (the code part equals the PS2 copy: clamp + scale, 92 bytes). Measured
	// 2026-12-10: dead IL here moves every caller's inline decision; 20 stores give FlyCamera 0x4bade0 = 100 (calls
	// SetAxis like the original), 0x4e2850 = 100, UpdateObject 0x448fc0 97.78 (3 of its 5 original calls) while the
	// cController ctor 0x4b7b80, StatePressWhenReady 0x497300, 0x42b220, 0x427470 keep inlining. The network
	// packet 0x4f4190 calls too since inp4 gave it its missing real site (sDpnPlayer::LatestSent); inp3's ordering
	// contradiction came from that missing site. NEG (inp4): Clamp / Min / Max / accessor helpers inside SetAxis do
	// not replace this pad (a nested inline call is only a call node in SetAxis's size: measured smaller, and every
	// caller's threshold shifts equally). Content not recovered.
	// cln2: FlyCamera (GetAxis / GetLowButton sites) and the network packet (sDpnPlayer WasSent / AddSent sites)
	// now call SetAxis WITHOUT this pad. Still needing it: UpdateObject 0x448fc0 (85.06 without it; needs >= 16
	// more inline sites after its 5th record) and the G10 row 0x4e2850 (the pad's `if` is one header symbol).
	if (0) {
		m_buttons[0] = (unsigned char) (p_index + 0); m_buttons[1] = (unsigned char) (p_index + 1); m_buttons[0] = (unsigned char) (p_index + 2); m_buttons[1] = (unsigned char) (p_index + 3);
		m_buttons[0] = (unsigned char) (p_index + 4); m_buttons[1] = (unsigned char) (p_index + 5); m_buttons[0] = (unsigned char) (p_index + 6); m_buttons[1] = (unsigned char) (p_index + 7);
		m_buttons[0] = (unsigned char) (p_index + 8); m_buttons[1] = (unsigned char) (p_index + 9); m_buttons[0] = (unsigned char) (p_index + 10); m_buttons[1] = (unsigned char) (p_index + 11);
		m_buttons[0] = (unsigned char) (p_index + 12); m_buttons[1] = (unsigned char) (p_index + 13); m_buttons[0] = (unsigned char) (p_index + 14); m_buttons[1] = (unsigned char) (p_index + 15);
		m_buttons[0] = (unsigned char) (p_index + 16); m_buttons[1] = (unsigned char) (p_index + 17); m_buttons[0] = (unsigned char) (p_index + 18); m_buttons[1] = (unsigned char) (p_index + 19);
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
