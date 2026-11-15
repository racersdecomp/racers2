#ifndef MOUSE_H
#define MOUSE_H

#include "inputtail.h"

// Mouse device (0xcc bytes). Unit 0x4ec3d0 - 0x4ec570; the constructor and the rest are in the
// DirectInput unit that follows (0x4ec650 onwards).
// SIZE 0xcc
// VTABLE: LEGORACERS2 0x535928 cInputDevice
class cMouseDevice : public cInputDevice {
public:
	cMouseDevice() { m_type = 2; }

	int FUN_004ec3f0(const DIDEVICEOBJECTINSTANCE* p_object); // EnumObjects callback body: axis range
	int VTable0x00(int p_flag);                                // poll
	int VTable0x04(unsigned int p_button);                     // button down
	float VTable0x0c(int p_axis);                              // axis, -1 to 1

	DIMOUSESTATE m_state; // 0xbc
};

BOOL CALLBACK FUN_004ec450(LPCDIDEVICEOBJECTINSTANCE p_object, LPVOID p_ref);

#endif // MOUSE_H
