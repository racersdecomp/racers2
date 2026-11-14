#ifndef INPUTTAIL_H
#define INPUTTAIL_H

// Tail of the DirectInput unit (that unit starts below 0x4af000; its Init, 0x4aed30, creates the
// devices and calls FUN_004af090 / FUN_004af130). These declarations belong in that unit's
// header; the names are guesses.

#define DIRECTINPUT_VERSION 0x0800
#include <dinput.h>

// Input device. The keyboard (0x1bc bytes, vtable 0x53598c) and mouse (0xcc bytes, vtable
// 0x535928) derive from it. Only the slots used here are declared.
// VTABLE: LEGORACERS2 0x536ed4
class cInputDevice {
public:
	cInputDevice() : m_active(0) {}
	virtual void VTable0x00(int p_flag) = 0;
	virtual int VTable0x04(unsigned int p_button) = 0;
	virtual float VTable0x08(int p_button) = 0;
	virtual float VTable0x0c(int p_axis) = 0;
	virtual int VTable0x10() = 0;
	virtual int VTable0x14() = 0;
	virtual void VTable0x18(int p_time) = 0;
	virtual int VTable0x1c() = 0;
	virtual void VTable0x20() = 0;
	virtual int VTable0x24() = 0;

	void FUN_004af1e0(); // read the product name

	int m_active;                  // 0x04
	int m_type;                    // 0x08
	char m_name[0x80];             // 0x0c
	LPDIRECTINPUTDEVICE8 m_device; // 0x8c
	DIDEVCAPS m_caps;              // 0x90
};

// Global instance at 0x653080.
// VTABLE: LEGORACERS2 0x535914
class cInputManager {
public:
	virtual int VTable0x00(int p_time);                       // vtable+0x00 0x4af000
	virtual int VTable0x04();                                 // vtable+0x04 0x4aed30 init
	virtual void VTable0x08();                                // vtable+0x08 0x4af050 shut down
	virtual void VTable0x0c();                                // vtable+0x0c 0x4af170
	virtual cInputDevice* VTable0x10(int p_index, int p_type); // vtable+0x10 0x4af1a0

	void FUN_004af090(cInputDevice* p_device); // add a device
	void FUN_004af130();                       // acquire the active devices

	LPDIRECTINPUT8 m_directInput;  // 0x04
	int m_numDevices;              // 0x08
	cInputDevice* m_devices[0x22]; // 0x0c size guessed: the next global is at 0x653114
};

extern HRESULT g_unk0x653114;

#endif // INPUTTAIL_H
