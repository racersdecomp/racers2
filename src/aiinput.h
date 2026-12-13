#ifndef AIINPUT_H
#define AIINPUT_H

#include "inputstate.h"

// Four bytes of control state (0x5c..0x5f of the AI objects: cBonusAIObject, cCarAIObject, ...): the flag byte at +1 is written through
// separate one-bit setters (direct bitfield assignments would merge into one read-modify-write).
struct sAIInput {
	sAIInput();                                  // ClearData (0x427470): inline below

	void SetBit0(int p_v)
	{
		if (p_v) {
			m_bit0 = 1;
		}
		else {
			m_bit0 = 0;
		}
	}
	void SetBit1(int p_v)
	{
		if (p_v) {
			m_bit1 = 1;
		}
		else {
			m_bit1 = 0;
		}
	}
	void SetBit2(int p_v)
	{
		if (p_v) {
			m_bit2 = 1;
		}
		else {
			m_bit2 = 0;
		}
	}
	void SetBit3(int p_v)
	{
		if (p_v) {
			m_bit3 = 1;
		}
		else {
			m_bit3 = 0;
		}
	}
	void SetBit4(int p_v)
	{
		if (p_v) {
			m_bit4 = 1;
		}
		else {
			m_bit4 = 0;
		}
	}

	unsigned char m_unk0x00;         // 0x00
	union {
		unsigned char m_flags;       // 0x01
		struct {
			unsigned char m_bit0 : 1;
			unsigned char m_bit1 : 1;
			unsigned char m_bit2 : 1;
			unsigned char m_bit3 : 1;
			unsigned char m_bit4 : 1;
		};
	};
	union {
		unsigned char m_unk0x02;     // 0x02
		signed char m_steer;         // 0x02 -127 .. 127 (aicontroller.cpp)
	};
	unsigned char m_unk0x03;         // 0x03
};

// The same record as inputstate.h sRawInput (PS2 cControlData): its ctor is cControlData's (ClearData, 0x427470).
// VIEW until the AI field names (m_flags bits, m_steer) are folded into sRawInput (TRACK INPUT-RECORD-TWINS).

struct sRawInput;
inline sAIInput::sAIInput() { ((sRawInput*) this)->ClearData(); }

#endif // AIINPUT_H
