#ifndef INPUTDEVICE_H
#define INPUTDEVICE_H

#define DIRECTINPUT_VERSION 0x0800
#include <dinput.h>

// Kind of an input device (PS2 Inputs.h): the input manager's device lookup, a controller binding's
// source device and a player's chosen device.
enum eDeviceType {
	tUnknownDevice = 0,
	tKeyboard = 1,
	tMouse = 2,
	tJoystick = 3,
	tVirtual = 4
};

// PS2 Inputs.h: the device base and the manager. PS2 vtable cInputDevice::__vt = these slots + 8 (its 2-word header);
// the slot names after "PS2" are from it. The force-feedback slots are only implemented by the joystick.
// Input device. The keyboard (0x1bc bytes, vtable 0x53598c) and mouse (0xcc bytes, vtable
// 0x535928) derive from it. Only the slots used here are declared.
// VTABLE: LEGORACERS2 0x536ed4
class cInputDevice {
public:
	cInputDevice() : m_active(0) {}
	virtual int VTable0x00(int p_flag) = 0;                      // poll
	virtual int VTable0x04(unsigned int p_button) = 0;           // button down
	virtual float VTable0x08(int p_button)                       // 0x4ee050 (folded with the joystick's)
	{
		if (VTable0x04(p_button) == 1) {
			return 1.0f;
		}
		return 0.0f;
	}
	virtual float VTable0x0c(int p_axis) { return 0.0f; }        // 0x4aeff0
	// FUNCTION: LEGORACERS2 0x403910 FOLDED
	virtual int VTable0x10() { return 0; }                       // 0x403910 PS2 GetButtonsNum
	// FUNCTION: LEGORACERS2 0x403910 FOLDED
	virtual int VTable0x14() { return 0; }                       // 0x403910 PS2 GetAxesNum
	// FUNCTION: LEGORACERS2 0x403930 FOLDED
	virtual void VTable0x18(int p_time) {}                       // 0x403930 PS2 SwitchForceFeedBack
	// FUNCTION: LEGORACERS2 0x403910 FOLDED
	virtual int VTable0x1c() { return 0; }                       // 0x403910 PS2 IsDeviceConnected
	// FUNCTION: LEGORACERS2 0x4038d0 FOLDED
	virtual void VTable0x20() {}                                 // 0x4038d0 PS2 Shutdown
	// FUNCTION: LEGORACERS2 0x403910 FOLDED
	virtual int VTable0x24() { return 0; }                       // 0x403910 PS2 IsAForceFeedbackDevice
	// Force feedback slots; only the joystick implements them.
	// FUNCTION: LEGORACERS2 0x4038e0 FOLDED
	virtual void VTable0x28(int p_motor, float p_value) {}       // 0x4038e0 PS2 ApplyConstantForce
	// FUNCTION: LEGORACERS2 0x403930 FOLDED
	virtual void VTable0x2c(float p_a) {}                        // 0x403930 PS2 ApplySpring
	// FUNCTION: LEGORACERS2 0x403930 FOLDED
	virtual void VTable0x30(float p_a) {}                        // 0x403930 PS2 ApplyFriction
	// FUNCTION: LEGORACERS2 0x403930 FOLDED
	virtual void VTable0x34(float p_a) {}                        // 0x403930 PS2 ApplyJolt
	// FUNCTION: LEGORACERS2 0x4038e0 FOLDED
	virtual void VTable0x38(float p_a, float p_b) {}             // 0x4038e0 PS2 ApplySinePeriodic
	// FUNCTION: LEGORACERS2 0x4aefe0 FOLDED
	virtual void VTable0x3c(float p_a, float p_b, float p_c) {}  // 0x4aefe0 PS2 ApplySquarePeriodic
	// FUNCTION: LEGORACERS2 0x4aefe0 FOLDED
	virtual void VTable0x40(float p_a, float p_b, float p_c) {}  // 0x4aefe0 PS2 ApplyRumble
	// FUNCTION: LEGORACERS2 0x4038d0 FOLDED
	virtual void VTable0x44() {}                                 // 0x4038d0 PS2 RemoveAllForces
	// FUNCTION: LEGORACERS2 0x4038d0 FOLDED
	virtual void VTable0x48() {} // PS2 RemoveConstantForce
	// FUNCTION: LEGORACERS2 0x4038d0 FOLDED
	virtual void VTable0x4c() {} // PS2 RemoveSpring
	// FUNCTION: LEGORACERS2 0x4038d0 FOLDED
	virtual void VTable0x50() {} // PS2 RemoveFriction
	// FUNCTION: LEGORACERS2 0x4038d0 FOLDED
	virtual void VTable0x54() {} // PS2 RemoveSinePeriodic
	// FUNCTION: LEGORACERS2 0x4038d0 FOLDED
	virtual void VTable0x58() {} // PS2 RemoveSquarePeriodic
	// FUNCTION: LEGORACERS2 0x4038d0 FOLDED
	virtual void VTable0x5c() {} // PS2 RemoveJolt
	// FUNCTION: LEGORACERS2 0x4038d0 FOLDED
	virtual void VTable0x60() {} // PS2 RemoveRumble

	void FUN_004af1e0(); // read the product name

	int m_active;                  // 0x04
	eDeviceType m_type;            // 0x08
	char m_name[0x80];             // 0x0c
	LPDIRECTINPUTDEVICE8 m_device; // 0x8c
	DIDEVCAPS m_caps;              // 0x90
};

// Global instance at 0x653080.
// VTABLE: LEGORACERS2 0x535914
class cInputManager {
public:
	cInputManager() : m_directInput(0), m_numDevices(0) {}

	virtual int VTable0x00(int p_time);                       // vtable+0x00 0x4af000
	virtual int VTable0x04();                                 // vtable+0x04 0x4aed30 init
	virtual void VTable0x08();                                // vtable+0x08 0x4af050 shut down
	virtual void VTable0x0c();                                // vtable+0x0c 0x4af170
	virtual cInputDevice* VTable0x10(int p_index, eDeviceType p_type); // vtable+0x10 0x4af1a0

	void FUN_004af090(cInputDevice* p_device); // add a device
	void FUN_004af130();                       // acquire the active devices

	LPDIRECTINPUT8 m_directInput;  // 0x04
	int m_numDevices;              // 0x08
	cInputDevice* m_devices[0x20]; // 0x0c
	cInputDevice* m_keyboard;      // 0x8c (also in m_devices)
	cInputDevice* m_mouse;         // 0x90 (also in m_devices)
};

// The input manager (g_unk0x653080, inputtail.cpp).
extern cInputManager* gpInputSystem;

#endif // INPUTDEVICE_H
