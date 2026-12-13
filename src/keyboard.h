#ifndef KEYBOARD_H
#define KEYBOARD_H

#include "inputdevice.h"

#include "inputtail.h"

// Keyboard device (0x1bc bytes, vtable 0x53598c). Unit 0x4ec570 - 0x4ec650 (starts with the maths.h
// initialiser at 0x4ec570 / 0x4ec580); the constructor and the other slots are elsewhere.
// SIZE 0x1bc
// VTABLE: LEGORACERS2 0x53598c
class cKeyboardDevice : public cInputDevice {
public:
	cKeyboardDevice() { m_type = tKeyboard; }

	int UpdateFromHardware(int p_flag);                // poll
	int IsButtonDown(unsigned int p_key);        // key down

	unsigned char m_keys[0x100]; // 0xbc DirectInput key state
};

#endif // KEYBOARD_H
