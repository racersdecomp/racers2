#ifndef JOYSTICK_H
#define JOYSTICK_H

#include "inputdevice.h"


// Joystick (vtable 0x536e70, 0x2124 bytes, type 3) with force feedback, in the DirectInput unit
// 0x4ec650 - 0x4ee6b0. All names are guesses.

extern HRESULT g_effectResult;
class cJoystick;
extern cJoystick* g_pJoystick;

LPCDIEFFECT FUN_004ec820(int p_type, float p_a, float p_b);
LPCDIEFFECT FUN_004eca50(int p_type, float p_a);
LPCDIEFFECT FUN_004ecbe0(int p_type, float p_a);
LPCDIEFFECT FUN_004ecd70(int p_type, float p_a, float p_b);
LPCDIEFFECT FUN_004ed030(int p_type, float p_a, float p_b);
LPCDIEFFECT FUN_004ed250(int p_type, float p_a, float p_b, float p_c);
LPCDIEFFECT FUN_00473140(int p_type, float p_a, float p_b, float p_c);

extern cInputManager g_inputManager;
BOOL CALLBACK FUN_004edb50(const DIDEVICEINSTANCE* p_instance, void* p_ref);
BOOL CALLBACK FUN_004edbd0(const DIDEVICEOBJECTINSTANCE* p_object, void* p_ref);

int FUN_004aed00(LPDIRECTINPUTDEVICE8 p_device, HRESULT p_result, const char* p_what);

// Force effect slots: cJoystick::m_effects index and cForceEffect's p_type, named after the Apply* method that
// drives each. UNSURE-NAME
enum eForceEffectType {
	tForceEffectConstant = 0,
	tForceEffectFriction = 1,
	tForceEffectSpring = 2,
	tForceEffectSine = 3,
	tForceEffectSquare = 4,
	tForceEffectJolt = 5,
	tForceEffectRumble = 6
};

// SIZE 0xe4
class cForceEffect {
public:
	cForceEffect();
	~cForceEffect(); // empty, out of line (FOLDED 0x479030)
	cForceEffect(LPDIRECTINPUTDEVICE8 p_device, unsigned int p_type, unsigned int p_count);
	void FUN_004ed520(float p_a, float p_b);
	void FUN_004ed580(float p_a);
	void FUN_004ed5e0(float p_a);
	void FUN_004ed640(float p_a, float p_b);
	void FUN_004ed6a0(float p_a, float p_b);
	void FUN_004ed700(float p_a, float p_b, float p_c);
	void FUN_004ed760(float p_a, float p_b, float p_c);
	int FUN_004ed7c0();
	int FUN_004ed810();

	LPDIRECTINPUTDEVICE8 m_device; // 0x00
	LPDIRECTINPUTEFFECT m_effect;  // 0x04
	int m_unk0x08;                 // 0x08
	int m_unk0x0c;                 // 0x0c
	char m_unk0x10[0xd0];          // 0x10
	int m_unk0xe0;                 // 0xe0
};

// SIZE 0x1c
class cJoystickAxis {
public:
	cJoystickAxis();
	void FUN_004edc10(int p_state, int p_offset, LPDIRECTINPUTDEVICE8 p_device);
	void FUN_004edfc0();
	int FUN_004edc50(float p_min, float p_max);
	float FUN_004edcf0();
	void UpdateRange() { m_range = m_max - m_min; }

	LPDIRECTINPUTDEVICE8 m_device; // 0x00
	int m_offset;                  // 0x04
	int m_unk0x08;                 // 0x08
	int* m_value;                  // 0x0c
	float m_range;                 // 0x10
	float m_min;                   // 0x14
	float m_max;                   // 0x18
};

// VTABLE: LEGORACERS2 0x536e70
class cJoystick : public cInputDevice {
public:
	cJoystick();
	int FUN_004ed9a0(const DIDEVICEINSTANCE* p_instance);
	void FUN_004ed950();
	void FUN_004edf20();
	int FUN_004edd20(const DIDEVICEOBJECTINSTANCE* p_object);
	int FUN_004ee0c0();
	int FUN_004ee110();
	void FUN_004ee160();
	void FUN_004ee190(cJoystick* p_joystick);
	void FUN_004ee600();
	void FUN_004ee660(int p_flag);
	LPDIRECTINPUTDEVICE8 GetDevice() { return m_device; }

	virtual int UpdateFromHardware(int p_flag);
	virtual int IsButtonDown(unsigned int p_button);
	virtual float GetButton(int p_button);
	virtual float GetAxisPosition(int p_axis);
	// FUNCTION: LEGORACERS2 0x403910 FOLDED
	virtual int GetButtonsNum() { return 0; }
	virtual int GetAxesNum();
	virtual void SwitchForceFeedBack(int p_enable);
	// FUNCTION: LEGORACERS2 0x403910 FOLDED
	virtual int IsDeviceConnected() { return 0; }
	virtual void Shutdown();
	virtual int IsAForceFeedbackDevice();
	virtual void ApplyConstantForce(int p_motor, float p_value);
	virtual void ApplySpring(float p_a);
	virtual void ApplyFriction(float p_a);
	virtual void ApplyJolt(float p_a);
	virtual void ApplySinePeriodic(float p_a, float p_b);
	virtual void ApplySquarePeriodic(float p_a, float p_b, float p_c);
	virtual void ApplyRumble(float p_a, float p_b, float p_c);
	virtual void RemoveAllForces();
	virtual void RemoveConstantForce();
	virtual void RemoveSpring();
	virtual void RemoveFriction();
	virtual void RemoveSinePeriodic();
	virtual void RemoveSquarePeriodic();
	virtual void RemoveJolt();
	virtual void RemoveRumble();

	cForceEffect m_effects[0x20];  // 0xbc
	cJoystickAxis m_axes[0x20];    // 0x1d3c
	int m_numAxes;                 // 0x20bc
	int m_numForceAxes;            // 0x20c0
	DIJOYSTATE m_state;            // 0x20c4
	int m_acquired;                // 0x2114
	int m_unk0x2118;               // 0x2118
	int m_unk0x211c;               // 0x211c
	int m_forceEnabled;            // 0x2120
};

#endif // JOYSTICK_H
