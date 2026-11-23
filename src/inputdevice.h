#ifndef INPUTDEVICE_H
#define INPUTDEVICE_H

// Kind of an input device (PS2 Inputs.h): the input manager's device lookup, a controller binding's
// source device and a player's chosen device.
enum eDeviceType {
	tUnknownDevice = 0,
	tKeyboard = 1,
	tMouse = 2,
	tJoystick = 3,
	tVirtual = 4
};

#endif // INPUTDEVICE_H
