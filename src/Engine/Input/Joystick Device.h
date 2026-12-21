#ifndef JOYSTICK_H
#define JOYSTICK_H

#include "Engine/Input/Input Device.h"


// DirectInput joystick (0x2124 bytes) with force feedback. The PS2 build has no counterpart, so the
// names here follow the DirectInput calls and fields each function or member feeds.

extern HRESULT g_hResult;
class cJoystick;
extern cJoystick* g_pFeedbackJoystick;

// DIEFFECT builders, one static structure each; p_numAxes is DIEFFECT::cAxes.
LPCDIEFFECT FillConstantDescription(int p_numAxes, float p_x, float p_y);
LPCDIEFFECT FillSpringForceDescription(int p_numAxes, float p_coefficient);
LPCDIEFFECT FillFrictionForceDescription(int p_numAxes, float p_coefficient);
LPCDIEFFECT FillKnockDescription(int p_numAxes, float p_x, float p_y); // short constant force with an envelope
LPCDIEFFECT FillSineDescription(int p_numAxes, float p_frequency, float p_magnitude);
LPCDIEFFECT FillTremorDescription(int p_numAxes, float p_frequency, float p_magnitude, float p_duration); // timed sine
LPCDIEFFECT FillSquareDescription(int p_numAxes, float p_a, float p_b, float p_c); // UNSURE-NAME: returns no effect

extern cInputManager gInputSystem;
BOOL CALLBACK EnumJoysticksCallback(const DIDEVICEINSTANCE* p_instance, void* p_ref);
BOOL CALLBACK EnumJoystickAxesCallback(const DIDEVICEOBJECTINSTANCE* p_object, void* p_ref);

// Returns 1 if p_result is success.
int CheckDirectInputResult(LPDIRECTINPUTDEVICE8 p_device, HRESULT p_result, const char* p_what);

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

// One DirectInput effect of a device.
// SIZE 0xe4
class cForceEffect {
public:
	cForceEffect();
	~cForceEffect(); // empty, out of line (FOLDED 0x479030)
	cForceEffect(LPDIRECTINPUTDEVICE8 p_device, unsigned int p_type, unsigned int p_numAxes);
	// Set* rebuild the DIEFFECT and SetParameters it with DIEP_START.
	void SetConstantForce(float p_x, float p_y);
	void SetSpring(float p_coefficient);
	void SetFriction(float p_coefficient);
	void SetJolt(float p_x, float p_y);
	void SetSine(float p_frequency, float p_magnitude);
	void SetRumble(float p_frequency, float p_magnitude, float p_duration);
	void SetSquare(float p_a, float p_b, float p_c);
	int Stop();
	int Release(); // unload and release the effect

	LPDIRECTINPUTDEVICE8 m_Device; // 0x00
	LPDIRECTINPUTEFFECT m_Effect;  // 0x04
	int m_Playing;                 // 0x08 started, not yet stopped
	int m_numAxes;                 // 0x0c DIEFFECT::cAxes, at most 2
	char m_unk0x10[0xd0];          // 0x10
	int m_unk0xe0;                 // 0xe0
};

// One axis of the DIJOYSTATE and its DIPROP_RANGE.
// SIZE 0x1c
class cJoystickAxis {
public:
	cJoystickAxis();
	void Initialise(int p_state, int p_offset, LPDIRECTINPUTDEVICE8 p_device);
	void ExtendRange(); // widen the range on the side the stick rests far towards. UNSURE-NAME
	int SetRange(float p_min, float p_max);
	float GetPosition(); // -1 to 1
	void UpdateRange() { m_Range = m_Max - m_Min; }

	LPDIRECTINPUTDEVICE8 m_Device; // 0x00
	int m_Offset;                  // 0x04
	int m_RangeSet;                // 0x08 SetProperty(DIPROP_RANGE) succeeded
	int* m_pValue;                  // 0x0c
	float m_Range;                 // 0x10
	float m_Min;                   // 0x14
	float m_Max;                   // 0x18
};

// VTABLE: LEGORACERS2 0x536e70
class cJoystick : public cInputDevice {
public:
	cJoystick();
	int Initialise(const DIDEVICEINSTANCE* p_instance);
	void InitialiseAxes();
	void CalibrateAxes(); // on the first non-zero input. UNSURE-NAME
	int EnumAxis(const DIDEVICEOBJECTINSTANCE* p_object); // counts force feedback actuator axes
	int Acquire();
	int Unacquire();
	void ResetForceFeedback();
	void CreateForceEffects(cJoystick* p_joystick);
	void ReleaseForceEffects();
	void SetAutoCentre(int p_flag);
	LPDIRECTINPUTDEVICE8 GetDevice() { return Device; }

	virtual int UpdateFromHardware(int p_flag);
	virtual int IsButtonDown(unsigned int p_button);
	// FUNCTION: LEGORACERS2 0x4ee050 FOLDED
	virtual float GetButton(int p_button) { return IsButtonDown(p_button) == 1 ? 1.0f : 0.0f; } // inline: folds with the mouse and keyboard copies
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

	cForceEffect m_Effects[0x20];  // 0xbc
	cJoystickAxis m_Axes[0x20];    // 0x1d3c
	int m_numAxes;                 // 0x20bc
	int m_numForceAxes;            // 0x20c0
	DIJOYSTATE m_State;            // 0x20c4
	int m_Acquired;                // 0x2114
	int m_Initialised;             // 0x2118
	int m_SeenInput;               // 0x211c an axis has read non-zero
	int m_ForceEnabled;            // 0x2120
};

#endif // JOYSTICK_H
