#include "asmmem.h" // LR2_DEAD_DEBUG_ASM
#include "joystick.h"
#include "window.h"
#include "maths.h"
#include <math.h>
#include <string.h>

#pragma comment(lib, "dinput8.lib")
#pragma comment(lib, "dxguid.lib")

// LIBRARY data of dinput8/dxguid, named so reccmp pairs the original's copy.
// GLOBAL: LEGORACERS2 0x53ae04
// c_dfDIJoystick

// The DirectInput joystick and its force-feedback effects.

// UNSURE-NAME
// GLOBAL: LEGORACERS2 0x6e4634
HRESULT g_effectResult;

// cForceEffect's destructor is empty; the original folds it with cSecondaryEffectsManager::Render, whose
// header is included for that pairing.
#include "secondaryfxmanager.h"

// match-only GUARD-PAD (rules D35, D37): 7 unused class-static declarations move 3 of 6 guards of this unit to the original
// .bss place. Likely stands in for class statics the original headers declared; remove when header work finds them.
struct sGuardPad {
	static int s_pad00, s_pad01, s_pad02, s_pad03, s_pad04, s_pad05, s_pad06;
};

// FUNCTION: LEGORACERS2 0x479030 FOLDED
cForceEffect::~cForceEffect()
{
}

// UNSURE-NAME
// GLOBAL: LEGORACERS2 0x6e47d0
cJoystick* g_pJoystick;

// FUNCTION: LEGORACERS2 0x4ec670
cForceEffect::cForceEffect()
{
	m_numAxes = 0;
	m_Effect = NULL;
	m_Playing = 0;
	m_Device = NULL;
}

// LIBRARY data of dxguid, named so reccmp pairs the original's copies.
// GLOBAL: LEGORACERS2 0x5383b8
// GUID_ConstantForce

// GLOBAL: LEGORACERS2 0x538378
// GUID_Friction

// GLOBAL: LEGORACERS2 0x538388
// GUID_Spring

// GLOBAL: LEGORACERS2 0x538398
// GUID_Sine

// GLOBAL: LEGORACERS2 0x5383a8
// GUID_Square

// FUNCTION: LEGORACERS2 0x4ec680
cForceEffect::cForceEffect(LPDIRECTINPUTDEVICE8 p_device, unsigned int p_type, unsigned int p_numAxes)
{
	if (p_numAxes > 2) {
		p_numAxes = 2;
	}

	m_numAxes = p_numAxes;
	m_unk0xe0 = 0;
	m_Effect = NULL;
	m_Playing = 0;
	m_Device = p_device;

	if (p_device) {
		LPCDIEFFECT effect;
		switch (p_type) {
		case tForceEffectConstant:
			effect = BuildConstantForceEffect(p_numAxes, 0, 0);
			g_effectResult = p_device->CreateEffect(GUID_ConstantForce, effect, &m_Effect, NULL);
			break;
		case tForceEffectFriction:
			effect = BuildFrictionEffect(p_numAxes, 0);
			g_effectResult = p_device->CreateEffect(GUID_Friction, effect, &m_Effect, NULL);
			break;
		case tForceEffectSpring:
			effect = BuildSpringEffect(p_numAxes, 0);
			g_effectResult = p_device->CreateEffect(GUID_Spring, effect, &m_Effect, NULL);
			break;
		case tForceEffectSine:
			effect = BuildSineEffect(p_numAxes, 1.0f, 0);
			g_effectResult = p_device->CreateEffect(GUID_Sine, effect, &m_Effect, NULL);
			break;
		case tForceEffectSquare:
			effect = BuildSquareEffect(p_numAxes, 1.0f, 0, 0.5f);
			g_effectResult = p_device->CreateEffect(GUID_Square, effect, &m_Effect, NULL);
			break;
		case tForceEffectJolt:
			effect = BuildJoltEffect(p_numAxes, 0, 0);
			g_effectResult = p_device->CreateEffect(GUID_ConstantForce, effect, &m_Effect, NULL);
			break;
		case tForceEffectRumble:
			effect = BuildRumbleEffect(p_numAxes, 0, 0, 0);
			g_effectResult = p_device->CreateEffect(GUID_Sine, effect, &m_Effect, NULL);
			break;
		}
	}
}

// The DIEFFECT builders. Each keeps its effect in a static buffer, initialised once, with the
// type-specific parameters behind the 0x38-byte DIEFFECT; rgdwAxes is shared (X, Y).
// The buffer ends with a three-axis direction array (the periodic builders write all three).
// Every field is written through the static pointer, which must be reloaded per store.
// GLOBAL: LEGORACERS2 0x54b0fc
static DWORD s_effectAxes[2] = {0, 4};

// round-to-nearest float -> int with a bare fistp, as the original does
#define FIST(dst, expr)                                                                                                \
	{                                                                                                                  \
		float fist_f = (expr);                                                                                         \
		int fist_i;                                                                                                    \
		__asm { fld fist_f }                                                                                           \
		__asm { fistp fist_i }                                                                                         \
		dst = fist_i;                                                                                                  \
	}

// FUNCTION: LEGORACERS2 0x4ec820
LPCDIEFFECT BuildConstantForceEffect(int p_numAxes, float p_x, float p_y)
{
	static char s_buf[sizeof(DIEFFECT) + sizeof(DICONSTANTFORCE) + 3 * sizeof(LONG)];
	static char* s_eff = s_buf;
	static int s_init = 1;
	static LONG* s_mag = (LONG*) ((DIEFFECT*) s_eff + 1);
	static LONG* s_dir = s_mag + 1;

	if (p_x < -0.99f) {
		p_x = -0.99f;
	}
	else if (p_y > 0.99f) {
		p_x = 0.99f;
	}
	if (p_y < -0.99f) {
		p_y = -0.99f;
	}
	else if (p_y > 0.99f) {
		p_y = 0.99f;
	}

	if (s_init) {
		s_init = 0;
		__asm mov edx, 0x38 __asm mov eax, 0 __asm mov ecx, edx __asm mov edi, s_eff __asm shr ecx, 2
		__asm jecxz fill4ec820_1_bytes __asm rep stosd __asm fill4ec820_1_bytes: __asm mov ecx, edx __asm and ecx, 3 __asm je fill4ec820_1_done __asm rep stosb __asm fill4ec820_1_done:
		((DIEFFECT_DX5*) s_eff)->dwSize = 0x38;
		((DIEFFECT_DX5*) s_eff)->dwFlags = 0x12;
		((DIEFFECT_DX5*) s_eff)->dwDuration = -1;
		((DIEFFECT_DX5*) s_eff)->dwSamplePeriod = 0;
		((DIEFFECT_DX5*) s_eff)->dwGain = 10000;
		((DIEFFECT_DX5*) s_eff)->dwTriggerButton = -1;
		((DIEFFECT_DX5*) s_eff)->dwTriggerRepeatInterval = 0;
		((DIEFFECT_DX5*) s_eff)->lpEnvelope = NULL;
		((DIEFFECT*) s_eff)->dwStartDelay = 0;
		((DIEFFECT_DX5*) s_eff)->lpvTypeSpecificParams = s_mag;
		((DIEFFECT_DX5*) s_eff)->cbTypeSpecificParams = 4;
		((DIEFFECT_DX5*) s_eff)->rgdwAxes = s_effectAxes;
		((DIEFFECT_DX5*) s_eff)->cAxes = 0;
		((DIEFFECT_DX5*) s_eff)->rglDirection = s_dir;
	}

	if (p_numAxes == 1) {
		p_x = p_x * 10000.0f;
		((DIEFFECT_DX5*) s_eff)->cAxes = p_numAxes;
		((DIEFFECT_DX5*) s_eff)->rglDirection[0] = 0;
		FIST(*s_mag, p_x);
		return (LPCDIEFFECT) s_eff;
	}
	((DIEFFECT_DX5*) s_eff)->cAxes = p_numAxes;
	*s_mag = FloatToInt((float) sqrt(p_y * p_y + p_x * p_x) * 10000.0f);
	((DIEFFECT_DX5*) s_eff)->rglDirection[0] = FloatToInt(p_x * 10000.0f);
	((DIEFFECT_DX5*) s_eff)->rglDirection[1] = FloatToInt(p_y * 10000.0f);
	return (LPCDIEFFECT) s_eff;
}

// FUNCTION: LEGORACERS2 0x4eca50
LPCDIEFFECT BuildSpringEffect(int p_numAxes, float p_coefficient)
{
	static char s_buf[sizeof(DIEFFECT) + sizeof(DICONDITION) + 3 * sizeof(LONG)];
	static char* s_eff = s_buf;
	static int s_init = 1;
	static LONG* s_cond = (LONG*) ((DIEFFECT*) s_eff + 1);
	static LONG* s_dir = s_cond + 6;

	if (s_init) {
		s_init = 0;
		__asm mov edx, 0x38 __asm mov eax, 0 __asm mov ecx, edx __asm mov edi, s_eff __asm shr ecx, 2
		__asm jecxz fill4eca50_1_bytes __asm rep stosd __asm fill4eca50_1_bytes: __asm mov ecx, edx __asm and ecx, 3 __asm je fill4eca50_1_done __asm rep stosb __asm fill4eca50_1_done:
		((DIEFFECT_DX5*) s_eff)->dwSize = 0x38;
		((DIEFFECT_DX5*) s_eff)->dwFlags = 0x12;
		((DIEFFECT_DX5*) s_eff)->dwDuration = -1;
		((DIEFFECT_DX5*) s_eff)->dwSamplePeriod = 0;
		((DIEFFECT_DX5*) s_eff)->dwGain = 10000;
		((DIEFFECT_DX5*) s_eff)->dwTriggerButton = -1;
		((DIEFFECT_DX5*) s_eff)->dwTriggerRepeatInterval = 0;
		((DIEFFECT_DX5*) s_eff)->rglDirection = s_dir;
		((DIEFFECT_DX5*) s_eff)->rgdwAxes = s_effectAxes;
		((DIEFFECT_DX5*) s_eff)->cAxes = p_numAxes;
		((DIEFFECT_DX5*) s_eff)->lpEnvelope = NULL;
		((DIEFFECT*) s_eff)->dwStartDelay = 0;
		((DIEFFECT_DX5*) s_eff)->lpvTypeSpecificParams = s_cond;
		((DIEFFECT_DX5*) s_eff)->cbTypeSpecificParams = 0x18;
		s_cond[0] = 0;
		s_cond[5] = 0;
		s_cond[1] = 0;
		s_cond[2] = 0;
		s_cond[3] = 10000;
		s_cond[4] = 10000;
	}
	float coefficient = p_coefficient * 10000.0f;
	FIST(s_cond[1], coefficient);
	FIST(s_cond[2], coefficient);
	return (LPCDIEFFECT) s_eff;
}

// FUNCTION: LEGORACERS2 0x4ecbe0
LPCDIEFFECT BuildFrictionEffect(int p_numAxes, float p_coefficient)
{
	static char s_buf[sizeof(DIEFFECT) + sizeof(DICONDITION) + 3 * sizeof(LONG)];
	static char* s_eff = s_buf;
	static int s_init = 1;
	static LONG* s_cond = (LONG*) ((DIEFFECT*) s_eff + 1);
	static LONG* s_dir = s_cond + 6;

	if (s_init) {
		s_init = 0;
		__asm mov edx, 0x38 __asm mov eax, 0 __asm mov ecx, edx __asm mov edi, s_eff __asm shr ecx, 2
		__asm jecxz fill4ecbe0_1_bytes __asm rep stosd __asm fill4ecbe0_1_bytes: __asm mov ecx, edx __asm and ecx, 3 __asm je fill4ecbe0_1_done __asm rep stosb __asm fill4ecbe0_1_done:
		((DIEFFECT_DX5*) s_eff)->dwSize = 0x38;
		((DIEFFECT_DX5*) s_eff)->dwFlags = 0x12;
		((DIEFFECT_DX5*) s_eff)->dwDuration = -1;
		((DIEFFECT_DX5*) s_eff)->dwSamplePeriod = 0;
		((DIEFFECT_DX5*) s_eff)->dwGain = 10000;
		((DIEFFECT_DX5*) s_eff)->dwTriggerButton = -1;
		((DIEFFECT_DX5*) s_eff)->dwTriggerRepeatInterval = 0;
		((DIEFFECT_DX5*) s_eff)->rglDirection = s_dir;
		((DIEFFECT_DX5*) s_eff)->rgdwAxes = s_effectAxes;
		((DIEFFECT_DX5*) s_eff)->cAxes = p_numAxes;
		((DIEFFECT_DX5*) s_eff)->lpEnvelope = NULL;
		((DIEFFECT*) s_eff)->dwStartDelay = 0;
		((DIEFFECT_DX5*) s_eff)->lpvTypeSpecificParams = s_cond;
		((DIEFFECT_DX5*) s_eff)->cbTypeSpecificParams = 0x18;
		s_cond[0] = 0;
		s_cond[5] = 0;
		s_cond[1] = 0;
		s_cond[2] = 0;
		s_cond[3] = 10000;
		s_cond[4] = 10000;
	}
	float coefficient = p_coefficient * 10000.0f;
	FIST(s_cond[1], coefficient);
	FIST(s_cond[2], coefficient);
	return (LPCDIEFFECT) s_eff;
}

// FUNCTION: LEGORACERS2 0x4ecd70
LPCDIEFFECT BuildJoltEffect(int p_numAxes, float p_x, float p_y)
{
	static char s_buf[sizeof(DIEFFECT) + sizeof(DICONSTANTFORCE) + sizeof(DIENVELOPE) + 3 * sizeof(LONG)];
	static char* s_eff = s_buf;
	static int s_init = 1;
	static LONG* s_mag = (LONG*) ((DIEFFECT*) s_eff + 1);
	static LONG* s_env = s_mag + 1;
	static LONG* s_dir = s_env + 5;

	if (p_x < -0.99f) {
		p_x = -0.99f;
	}
	else if (p_y > 0.99f) {
		p_x = 0.99f;
	}
	if (p_y < -0.99f) {
		p_y = -0.99f;
	}
	else if (p_y > 0.99f) {
		p_y = 0.99f;
	}

	if (s_init) {
		s_init = 0;
		__asm mov edx, 0x38 __asm mov eax, 0 __asm mov ecx, edx __asm mov edi, s_eff __asm shr ecx, 2
		__asm jecxz fill4ecd70_1_bytes __asm rep stosd __asm fill4ecd70_1_bytes: __asm mov ecx, edx __asm and ecx, 3 __asm je fill4ecd70_1_done __asm rep stosb __asm fill4ecd70_1_done:
		((DIEFFECT_DX5*) s_eff)->dwSize = 0x38;
		((DIEFFECT_DX5*) s_eff)->dwFlags = 0x12;
		((DIEFFECT_DX5*) s_eff)->dwDuration = 100000;
		((DIEFFECT_DX5*) s_eff)->dwSamplePeriod = 0;
		((DIEFFECT_DX5*) s_eff)->dwGain = 10000;
		((DIEFFECT_DX5*) s_eff)->dwTriggerButton = -1;
		((DIEFFECT_DX5*) s_eff)->dwTriggerRepeatInterval = 0;
		((DIEFFECT_DX5*) s_eff)->lpEnvelope = NULL;
		((DIEFFECT*) s_eff)->dwStartDelay = 0;
		((DIEFFECT_DX5*) s_eff)->lpvTypeSpecificParams = s_mag;
		((DIEFFECT_DX5*) s_eff)->cbTypeSpecificParams = 4;
		((DIEFFECT_DX5*) s_eff)->rgdwAxes = s_effectAxes;
		((DIEFFECT_DX5*) s_eff)->cAxes = 0;
		((DIEFFECT_DX5*) s_eff)->rglDirection = s_dir;
		__asm mov edx, 0x14 __asm mov ecx, 0 __asm and ecx, 0xff __asm mov eax, ecx __asm shl ecx, 8 __asm or eax, ecx __asm shl ecx, 8 __asm or eax, ecx __asm shl ecx, 8 __asm or eax, ecx __asm mov ecx, edx __asm mov edi, s_env __asm shr ecx, 2
		__asm jecxz fill4ecd70_2_bytes __asm rep stosd __asm fill4ecd70_2_bytes: __asm mov ecx, edx __asm and ecx, 3 __asm je fill4ecd70_2_done __asm rep stosb __asm fill4ecd70_2_done:
		s_env[0] = 0x14;
		s_env[1] = 10000;
		s_env[2] = 100000;
		s_env[4] = 300000;
		s_env[3] = 100;
	}

	if (p_numAxes == 1) {
		p_x = p_x * 10000.0f;
		((DIEFFECT_DX5*) s_eff)->cAxes = p_numAxes;
		((DIEFFECT_DX5*) s_eff)->rglDirection[0] = 0;
		FIST(*s_mag, p_x);
		return (LPCDIEFFECT) s_eff;
	}
	((DIEFFECT_DX5*) s_eff)->cAxes = p_numAxes;
	*s_mag = FloatToInt((float) sqrt(p_y * p_y + p_x * p_x) * 10000.0f);
	((DIEFFECT_DX5*) s_eff)->rglDirection[0] = FloatToInt(p_x * 10000.0f);
	((DIEFFECT_DX5*) s_eff)->rglDirection[1] = FloatToInt(p_y * 10000.0f);
	return (LPCDIEFFECT) s_eff;
}

// FUNCTION: LEGORACERS2 0x4ed030
LPCDIEFFECT BuildSineEffect(int p_numAxes, float p_frequency, float p_magnitude)
{
	static char s_buf[sizeof(DIEFFECT) + sizeof(DIPERIODIC) + 3 * sizeof(LONG)];
	static char* s_eff = s_buf;
	static int s_init = 1;
	static LONG* s_per = (LONG*) ((DIEFFECT*) s_eff + 1);
	static LONG* s_dir = s_per + 4;

	if (s_init) {
		s_init = 0;
		__asm mov edx, 0x38 __asm mov eax, 0 __asm mov ecx, edx __asm mov edi, s_eff __asm shr ecx, 2
		__asm jecxz fill4ed030_1_bytes __asm rep stosd __asm fill4ed030_1_bytes: __asm mov ecx, edx __asm and ecx, 3 __asm je fill4ed030_1_done __asm rep stosb __asm fill4ed030_1_done:
		((DIEFFECT_DX5*) s_eff)->dwSize = 0x38;
		((DIEFFECT_DX5*) s_eff)->dwFlags = 0x12;
		((DIEFFECT_DX5*) s_eff)->dwDuration = -1;
		((DIEFFECT_DX5*) s_eff)->dwSamplePeriod = 0;
		((DIEFFECT_DX5*) s_eff)->dwGain = 10000;
		((DIEFFECT_DX5*) s_eff)->dwTriggerButton = -1;
		((DIEFFECT_DX5*) s_eff)->dwTriggerRepeatInterval = 0;
		((DIEFFECT_DX5*) s_eff)->rglDirection = s_dir;
		((DIEFFECT_DX5*) s_eff)->rgdwAxes = s_effectAxes;
		((DIEFFECT_DX5*) s_eff)->cAxes = p_numAxes;
		((DIEFFECT_DX5*) s_eff)->lpEnvelope = NULL;
		((DIEFFECT*) s_eff)->dwStartDelay = 0;
		((DIEFFECT_DX5*) s_eff)->lpvTypeSpecificParams = s_per;
		((DIEFFECT_DX5*) s_eff)->cbTypeSpecificParams = 0x10;
		s_dir[2] = 1;
		s_dir[1] = 1;
		s_dir[0] = 1;
		__asm mov edx, 0x10 __asm mov ecx, 0 __asm and ecx, 0xff __asm mov eax, ecx __asm shl ecx, 8 __asm or eax, ecx __asm shl ecx, 8 __asm or eax, ecx __asm shl ecx, 8 __asm or eax, ecx __asm mov ecx, edx __asm mov edi, s_per __asm shr ecx, 2
		__asm jecxz fill4ed030_2_bytes __asm rep stosd __asm fill4ed030_2_bytes: __asm mov ecx, edx __asm and ecx, 3 __asm je fill4ed030_2_done __asm rep stosb __asm fill4ed030_2_done:
		s_per[3] = 0;
		s_per[0] = 0;
		s_per[1] = 0;
		s_per[2] = 0;
	}
	if (p_frequency > 300.0f) {
		p_frequency = 300.0f;
	}
	else if (p_frequency < 1.0f) {
		p_frequency = 1.0f;
	}
	{
		float period = (1.0f / p_frequency) * 1000.0f;
		s_per[3] = FloatToInt(period * 10000.0f);
	}
	s_per[0] = FloatToInt(p_magnitude * 10000.0f);
	return (LPCDIEFFECT) s_eff;
}

// FUNCTION: LEGORACERS2 0x4ed250
LPCDIEFFECT BuildRumbleEffect(int p_numAxes, float p_frequency, float p_magnitude, float p_duration)
{
	static char s_buf[sizeof(DIEFFECT) + sizeof(DIPERIODIC) + sizeof(DIENVELOPE) + 3 * sizeof(LONG)];
	static char* s_eff = s_buf;
	static int s_init = 1;
	static LONG* s_per = (LONG*) ((DIEFFECT*) s_eff + 1);
	static LONG* s_env = s_per + 4;
	static LONG* s_dir = s_env + 5;

	if (s_init) {
		s_init = 0;
		__asm mov edx, 0x38 __asm mov eax, 0 __asm mov ecx, edx __asm mov edi, s_eff __asm shr ecx, 2
		__asm jecxz fill4ed250_1_bytes __asm rep stosd __asm fill4ed250_1_bytes: __asm mov ecx, edx __asm and ecx, 3 __asm je fill4ed250_1_done __asm rep stosb __asm fill4ed250_1_done:
		((DIEFFECT_DX5*) s_eff)->dwSize = 0x38;
		((DIEFFECT_DX5*) s_eff)->dwFlags = 0x12;
		((DIEFFECT_DX5*) s_eff)->dwDuration = -1;
		((DIEFFECT_DX5*) s_eff)->dwSamplePeriod = 0;
		((DIEFFECT_DX5*) s_eff)->dwGain = 10000;
		((DIEFFECT_DX5*) s_eff)->dwTriggerButton = -1;
		((DIEFFECT_DX5*) s_eff)->dwTriggerRepeatInterval = 0;
		((DIEFFECT_DX5*) s_eff)->rglDirection = s_dir;
		((DIEFFECT_DX5*) s_eff)->rgdwAxes = s_effectAxes;
		((DIEFFECT_DX5*) s_eff)->cAxes = p_numAxes;
		((DIEFFECT*) s_eff)->dwStartDelay = 0;
		((DIEFFECT_DX5*) s_eff)->lpEnvelope = NULL;
		((DIEFFECT_DX5*) s_eff)->lpvTypeSpecificParams = s_per;
		((DIEFFECT_DX5*) s_eff)->cbTypeSpecificParams = 0x10;
		s_dir[2] = 1;
		s_dir[1] = 1;
		s_dir[0] = 1;
		__asm mov edx, 0x10 __asm mov ecx, 0 __asm and ecx, 0xff __asm mov eax, ecx __asm shl ecx, 8 __asm or eax, ecx __asm shl ecx, 8 __asm or eax, ecx __asm shl ecx, 8 __asm or eax, ecx __asm mov ecx, edx __asm mov edi, s_per __asm shr ecx, 2
		__asm jecxz fill4ed250_2_bytes __asm rep stosd __asm fill4ed250_2_bytes: __asm mov ecx, edx __asm and ecx, 3 __asm je fill4ed250_2_done __asm rep stosb __asm fill4ed250_2_done:
		s_per[3] = 0;
		s_per[0] = 0;
		s_per[1] = 0;
		s_per[2] = 0;
		((DIEFFECT_DX5*) s_eff)->lpEnvelope = (LPDIENVELOPE) s_env;
		s_env[0] = 0x14;
		s_env[1] = 100;
		s_env[2] = 100000;
		s_env[4] = 300000;
		s_env[3] = 100;
	}
	if (p_frequency > 300.0f) {
		p_frequency = 300.0f;
	}
	else if (p_frequency < 1.0f) {
		p_frequency = 1.0f;
	}
	{
		float period = (1.0f / p_frequency) * 1000.0f;
		s_per[3] = FloatToInt(period * 10000.0f);
	}
	s_per[0] = FloatToInt(p_magnitude * 10000.0f);
	float duration = p_duration * 1000000.0f;
	((DIEFFECT_DX5*) s_eff)->dwDuration = FloatToInt(duration);
	s_env[2] = FloatToInt(duration * 0.2f);
	s_env[4] = FloatToInt(duration * 0.33333334f);
	return (LPCDIEFFECT) s_eff;
}

// FUNCTION: LEGORACERS2 0x4ed520
void cForceEffect::SetConstantForce(float p_x, float p_y)
{
	LR2_DEAD_DEBUG_ASM();
	LPCDIEFFECT effect = BuildConstantForceEffect(m_numAxes, p_x, p_y);
	g_effectResult = m_Effect->SetParameters(effect, 0x20000140);
	if (g_effectResult != 0) {
		CheckDirectInputResult(m_Device, g_effectResult, "IDirectInputEffect_SetParameters");
	}
	else {
		m_Playing = 1;
	}
}

// FUNCTION: LEGORACERS2 0x4ed580
void cForceEffect::SetSpring(float p_coefficient)
{
	LR2_DEAD_DEBUG_ASM();
	if (m_Effect) {
		LPCDIEFFECT effect = BuildSpringEffect(m_numAxes, p_coefficient);
		g_effectResult = m_Effect->SetParameters(effect, 0x20000100);
		if (g_effectResult != 0) {
			CheckDirectInputResult(m_Device, g_effectResult, "IDirectInputEffect_SetParameters");
		}
		else {
			m_Playing = 1;
		}
	}
}

// FUNCTION: LEGORACERS2 0x4ed5e0
void cForceEffect::SetFriction(float p_coefficient)
{
	LR2_DEAD_DEBUG_ASM();
	if (m_Effect) {
		LPCDIEFFECT effect = BuildFrictionEffect(m_numAxes, p_coefficient);
		g_effectResult = m_Effect->SetParameters(effect, 0x20000100);
		if (g_effectResult != 0) {
			CheckDirectInputResult(m_Device, g_effectResult, "IDirectInputEffect_SetParameters");
		}
		else {
			m_Playing = 1;
		}
	}
}

// FUNCTION: LEGORACERS2 0x4ed640
void cForceEffect::SetJolt(float p_x, float p_y)
{
	if (m_Effect) {
		LPCDIEFFECT effect = BuildJoltEffect(m_numAxes, p_x, p_y);
		g_effectResult = m_Effect->SetParameters(effect, 0x20000141);
		if (g_effectResult != 0) {
			CheckDirectInputResult(m_Device, g_effectResult, "IDirectInputEffect_SetParameters");
		}
		else {
			m_Playing = 1;
		}
	}
}

// FUNCTION: LEGORACERS2 0x4ed6a0
void cForceEffect::SetSine(float p_frequency, float p_magnitude)
{
	LR2_DEAD_DEBUG_ASM();
	if (m_Effect) {
		LPCDIEFFECT effect = BuildSineEffect(m_numAxes, p_frequency, p_magnitude);
		g_effectResult = m_Effect->SetParameters(effect, 0x20000100);
		if (g_effectResult != 0) {
			CheckDirectInputResult(m_Device, g_effectResult, "IDirectInputEffect_SetParameters");
		}
		else {
			m_Playing = 1;
		}
	}
}

// FUNCTION: LEGORACERS2 0x4ed700
void cForceEffect::SetRumble(float p_frequency, float p_magnitude, float p_duration)
{
	if (m_Effect) {
		LPCDIEFFECT effect = BuildRumbleEffect(m_numAxes, p_frequency, p_magnitude, p_duration);
		g_effectResult = m_Effect->SetParameters(effect, 0x20000101);
		if (g_effectResult != 0) {
			CheckDirectInputResult(m_Device, g_effectResult, "IDirectInputEffect_SetParameters");
		}
		else {
			m_Playing = 1;
		}
	}
}

// FUNCTION: LEGORACERS2 0x4ed760
void cForceEffect::SetSquare(float p_a, float p_b, float p_c)
{
	if (m_Effect) {
		LPCDIEFFECT effect = BuildSquareEffect(m_numAxes, p_a, p_b, p_c);
		g_effectResult = m_Effect->SetParameters(effect, 0x20000140);
		if (g_effectResult != 0) {
			CheckDirectInputResult(m_Device, g_effectResult, "IDirectInputEffect_SetParameters");
		}
		else {
			m_Playing = 1;
		}
	}
}

// FUNCTION: LEGORACERS2 0x4ed7c0
int cForceEffect::Stop()
{
	if (m_Effect == NULL || m_Playing == 0) {
		return 0;
	}

	g_effectResult = m_Effect->Stop();
	m_Playing = 0;
	for (int i = 0; i < 2; i++) {
		m_unk0xe0 = 0;
	}
	return g_effectResult == 0;
}

// FUNCTION: LEGORACERS2 0x4ed810
int cForceEffect::Release()
{
	if (m_Effect) {
		m_Effect->Unload();
		m_Effect->Release();
		m_Effect = NULL;
	}

	m_Device = NULL;
	m_Playing = 0;
	m_numAxes = 0;
	return 1;
}

// FUNCTION: LEGORACERS2 0x4ed850
void cJoystick::Shutdown()
{
	SetForegroundWindow(g_appState.m_Hwnd);
	Acquire();
	ReleaseForceEffects();
	SetAutoCentre(1);
	Unacquire();
	if (Device) {
		Device->Release();
		Device = NULL;
	}

	m_Initialised = 0;
	m_numAxes = 0;
	m_numForceAxes = 0;
	m_SeenInput = 0;
	m_ForceEnabled = 0;
}

// FUNCTION: LEGORACERS2 0x4ed8c0
cJoystick::cJoystick()
	: m_numAxes(0), m_numForceAxes(0), m_Acquired(0), m_Initialised(0), m_ForceEnabled(0)
{
	Type = tJoystick;
}

// FUNCTION: LEGORACERS2 0x4ed940
int cJoystick::IsAForceFeedbackDevice()
{
	return 0 < m_numForceAxes;
}

// FUNCTION: LEGORACERS2 0x4ed950
void cJoystick::InitialiseAxes()
{
	m_numAxes = 6;
	for (int i = 0; i < m_numAxes; i++) {
		m_Axes[i].Initialise((int) &m_State, i * 4, Device);
	}
}

// FUNCTION: LEGORACERS2 0x4ed9a0
int cJoystick::Initialise(const DIDEVICEINSTANCE* p_instance)
{
	LPDIRECTINPUTDEVICE8 device;
	DIDEVCAPS* caps;

	SetForegroundWindow(g_appState.m_Hwnd);
	if (m_Initialised) {
		Shutdown();
	}

	Type = tJoystick;
	m_Initialised = 1;
	m_SeenInput = 0;
	m_ForceEnabled = 0;

	caps = &Caps;
	g_effectResult = gInputSystem.m_DirectInput->CreateDevice(p_instance->guidInstance, &device, NULL);
	CheckDirectInputResult(device, g_effectResult, "CreateDevice");
	Device = device;

	g_effectResult = Device->SetDataFormat(&c_dfDIJoystick);
	CheckDirectInputResult(Device, g_effectResult, "IDirectInputDevice8_SetDataFormat");

	g_effectResult = Device->SetCooperativeLevel(g_appState.m_Hwnd, DISCL_EXCLUSIVE | DISCL_FOREGROUND);
	CheckDirectInputResult(Device, g_effectResult, "IDirectInputDevice8_SetCooperativeLevel");

	__asm {
		mov edx, 0x2c
		mov ecx, 0
		and ecx, 0xff
		mov eax, ecx
		shl ecx, 8
		or eax, ecx
		shl ecx, 8
		or eax, ecx
		shl ecx, 8
		or eax, ecx
		mov ecx, edx
		mov edi, caps
		shr ecx, 2
		jecxz dwords_done
		rep stosd
	dwords_done:
		mov ecx, edx
		and ecx, 3
		je bytes_done
		rep stosb
	bytes_done:
	}
	caps->dwSize = sizeof(DIDEVCAPS);

	g_effectResult = Device->GetCapabilities(caps);
	CheckDirectInputResult(Device, g_effectResult, "IDirectInputDevice8_GetCapabilities");

	m_numAxes = 0;
	m_numForceAxes = 0;
	Acquire();

	g_effectResult = Device->EnumObjects(EnumJoystickAxesCallback, this, DIDFT_AXIS);
	CheckDirectInputResult(Device, g_effectResult, "IDirectInputDevice8_EnumObjects");

	g_pJoystick = this;
	InitialiseAxes();
	if (caps->dwFlags & DIDC_FORCEFEEDBACK) {
		CreateForceEffects(this);
	}

	return 1;
}

// FUNCTION: LEGORACERS2 0x4edb50
BOOL CALLBACK EnumJoysticksCallback(const DIDEVICEINSTANCE* p_instance, void* p_ref)
{
	cJoystick* joystick = new cJoystick();
	if (joystick->Initialise(p_instance) == 1) {
		gInputSystem.AddDevice(joystick);
	}
	else if (joystick) {
		delete joystick;
	}

	return 1;
}

// FUNCTION: LEGORACERS2 0x4edbd0
BOOL CALLBACK EnumJoystickAxesCallback(const DIDEVICEOBJECTINSTANCE* p_object, void* p_ref)
{
	return ((cJoystick*) p_ref)->EnumAxis(p_object);
}

// FUNCTION: LEGORACERS2 0x4edbf0
cJoystickAxis::cJoystickAxis()
{
	m_Offset = 0;
	m_RangeSet = 0;
	m_pValue = NULL;
	m_Device = NULL;
	m_Range = 1.0f;
	m_Min = 0.0f;
	m_Max = 0.0f;
}

// FUNCTION: LEGORACERS2 0x4edc10
void cJoystickAxis::Initialise(int p_state, int p_offset, LPDIRECTINPUTDEVICE8 p_device)
{
	m_Device = p_device;
	m_Offset = p_offset;
	m_pValue = (int*) (p_state + p_offset);
	m_RangeSet = SetRange(-255.0f, 255.0f);
}

// FUNCTION: LEGORACERS2 0x4edc50
int cJoystickAxis::SetRange(float p_min, float p_max)
{
	DIPROPRANGE range;
	int tmp;
	range.diph.dwSize = sizeof(DIPROPRANGE);
	range.diph.dwHeaderSize = sizeof(DIPROPHEADER);
	range.diph.dwObj = m_Offset;
	range.diph.dwHow = DIPH_BYOFFSET;
	__asm {
		fld p_min
		fistp tmp
	}
	range.lMin = tmp;
	__asm {
		fld p_max
		fistp tmp
	}
	range.lMax = tmp;

	g_effectResult = m_Device->SetProperty(DIPROP_RANGE, &range.diph);
	if (g_effectResult != 0) {
		m_Min = p_min;
		m_Max = p_max;
		m_RangeSet = 0;
	}
	else {
		m_Min = (float) range.lMin;
		m_Max = (float) range.lMax;
		m_RangeSet = 1;
	}
	UpdateRange();
	return m_RangeSet;
}

// FUNCTION: LEGORACERS2 0x4edcf0
float cJoystickAxis::GetPosition()
{
	if (m_RangeSet == 0) {
		return 0.0f;
	}

	float pos = ((float) *m_pValue - m_Min) / m_Range;
	return (pos + pos) - 1.0f;
}

// FUNCTION: LEGORACERS2 0x4edd20
int cJoystick::EnumAxis(const DIDEVICEOBJECTINSTANCE* p_object)
{
	if (m_numAxes >= 0x20) {
		return 0;
	}

	if (p_object->dwFlags & 1) {
		m_numForceAxes++;
	}
	return 1;
}

// FUNCTION: LEGORACERS2 0x4edd50
int cJoystick::UpdateFromHardware(int p_flag)
{
	DIDEVCAPS* caps = &Caps;
	DWORD flags;
	void* state;

	if (Device) {
		__asm {
			mov edx, 0x2c
			mov ecx, 0
			and ecx, 0xff
			mov eax, ecx
			shl ecx, 8
			or eax, ecx
			shl ecx, 8
			or eax, ecx
			shl ecx, 8
			or eax, ecx
			mov ecx, edx
			mov edi, caps
			shr ecx, 2
			jecxz dwords_done
			rep stosd
		dwords_done:
			mov ecx, edx
			and ecx, 3
			je bytes_done
			rep stosb
		bytes_done:
		}
		caps->dwSize = sizeof(DIDEVCAPS);

		g_effectResult = Device->GetCapabilities(caps);
		if (g_effectResult == 0 && ((flags = caps->dwFlags) & DIDC_ATTACHED)) {
			if ((flags & DIDC_POLLEDDEVICE) && (flags & DIDC_POLLEDDATAFORMAT)) {
				g_effectResult = Device->Poll();
				if (g_effectResult != 0) {
					g_effectResult = Device->Acquire();
					if (g_effectResult != 0) {
						goto done;
					}

					g_effectResult = Device->Poll();
					if (g_effectResult != 0) {
						goto done;
					}
				}
			}

			g_effectResult = Device->GetDeviceState(sizeof(DIJOYSTATE), &m_State);
			if (g_effectResult != 0) {
				g_effectResult = Device->Acquire();
				if (g_effectResult != 0) {
					goto done;
				}

				g_effectResult = Device->GetDeviceState(sizeof(DIJOYSTATE), &m_State);
			}
		}
		else {
			state = &m_State;
			__asm {
				mov edx, 0x50
				mov ecx, 0
				and ecx, 0xff
				mov eax, ecx
				shl ecx, 8
				or eax, ecx
				shl ecx, 8
				or eax, ecx
				shl ecx, 8
				or eax, ecx
				mov ecx, edx
				mov edi, state
				shr ecx, 2
				jecxz dwords_done2
				rep stosd
			dwords_done2:
				mov ecx, edx
				and ecx, 3
				je bytes_done2
				rep stosb
			bytes_done2:
			}
		}
	}

done:
	CalibrateAxes();
	return 1;
}

// FUNCTION: LEGORACERS2 0x4edec0
void cJoystick::RemoveAllForces()
{
	for (int i = 0; i < 7; i++) {
		m_Effects[i].Stop();
	}
}

// FUNCTION: LEGORACERS2 0x4edee0
void cJoystick::SwitchForceFeedBack(int p_enable)
{
	if (p_enable == 0) {
		m_ForceEnabled = 0;
		RemoveAllForces();
	}
	else {
		m_ForceEnabled = 1;
	}
}

// FUNCTION: LEGORACERS2 0x4edf10
int cJoystick::GetAxesNum()
{
	return m_numAxes;
}

// FUNCTION: LEGORACERS2 0x4edf20
void cJoystick::CalibrateAxes()
{
	DIDEVCAPS* caps = &Caps;

	if (m_SeenInput == 0 && Device != NULL) {
		if (m_State.lX | m_State.lY | m_State.lZ | m_State.lRx | m_State.lRy | m_State.lRz | m_State.rglSlider[0] | m_State.rglSlider[1]) {
			m_SeenInput = 1;
			if (caps->dwAxes > 2) {
				if (m_numAxes > 1) {
					int i = 1;
					do {
						m_Axes[i].ExtendRange();
						i++;
					} while (i < m_numAxes);
				}
			}
		}
	}
}

// FUNCTION: LEGORACERS2 0x4edfc0
void cJoystickAxis::ExtendRange()
{
	if (m_RangeSet != 0) {
		float pos = ((float) *m_pValue - m_Min) / m_Range;
		pos = (pos + pos) - 1.0f;
		if (pos > 0.5f) {
			float max = m_Max;
			m_Max = max + m_Range;
			m_Range = m_Max - m_Min;
		}
		else if (pos < -0.5f) {
			m_Min = m_Min - m_Range;
			m_Range = m_Max - m_Min;
		}
	}
}

// FUNCTION: LEGORACERS2 0x4ee020
int cJoystick::IsButtonDown(unsigned int p_button)
{
	if (p_button >= Caps.dwButtons) {
		return 0;
	}

	return m_State.rgbButtons[p_button] != 0;
}

// FUNCTION: LEGORACERS2 0x4ee080
float cJoystick::GetAxisPosition(int p_axis)
{
	if (p_axis < m_numAxes && p_axis >= 0) {
		return m_Axes[p_axis].GetPosition();
	}

	return 0.0f;
}

// FUNCTION: LEGORACERS2 0x4ee0c0
int cJoystick::Acquire()
{
	g_effectResult = Device->Acquire();
	m_Acquired = 1;
	CheckDirectInputResult(Device, g_effectResult, "IDirectInputDevice8_Acquire");
	return g_effectResult == 0;
}

// FUNCTION: LEGORACERS2 0x4ee110
int cJoystick::Unacquire()
{
	m_Acquired = 0;
	g_effectResult = Device->Unacquire();
	CheckDirectInputResult(Device, g_effectResult, "IDirectInputDevice8_Unacquire");
	return g_effectResult == 0;
}

// FUNCTION: LEGORACERS2 0x4ee160
void cJoystick::ResetForceFeedback()
{
	g_effectResult = Device->SendForceFeedbackCommand(1);
	CheckDirectInputResult(Device, g_effectResult, "IDirectInputDevice8_SendForceFeedbackCommand");
}

// FUNCTION: LEGORACERS2 0x4ee190
void cJoystick::CreateForceEffects(cJoystick* p_joystick)
{
	ResetForceFeedback();

	m_Effects[tForceEffectConstant] = cForceEffect(GetDevice(), tForceEffectConstant, m_numForceAxes);
	CheckDirectInputResult(GetDevice(), g_effectResult, "IDirectInputDevice8_CreateEffect");
	m_Effects[tForceEffectSine] = cForceEffect(GetDevice(), tForceEffectSine, m_numForceAxes);
	CheckDirectInputResult(GetDevice(), g_effectResult, "IDirectInputDevice8_CreateEffect");
	m_Effects[tForceEffectFriction] = cForceEffect(GetDevice(), tForceEffectFriction, m_numForceAxes);
	CheckDirectInputResult(GetDevice(), g_effectResult, "IDirectInputDevice8_CreateEffect");
	m_Effects[tForceEffectSpring] = cForceEffect(GetDevice(), tForceEffectSpring, m_numForceAxes);
	CheckDirectInputResult(GetDevice(), g_effectResult, "IDirectInputDevice8_CreateEffect");
	m_Effects[tForceEffectSquare] = cForceEffect(GetDevice(), tForceEffectSquare, m_numForceAxes);
	CheckDirectInputResult(GetDevice(), g_effectResult, "IDirectInputDevice8_CreateEffect");
	m_Effects[tForceEffectJolt] = cForceEffect(GetDevice(), tForceEffectJolt, m_numForceAxes);
	CheckDirectInputResult(GetDevice(), g_effectResult, "IDirectInputDevice8_CreateEffect");
	m_Effects[tForceEffectRumble] = cForceEffect(GetDevice(), tForceEffectRumble, m_numForceAxes);
	CheckDirectInputResult(GetDevice(), g_effectResult, "IDirectInputDevice8_CreateEffect");

	Unacquire();
	SetAutoCentre(0);
}

// FUNCTION: LEGORACERS2 0x4ee3d0
void cJoystick::ApplyConstantForce(int p_motor, float p_value)
{
	if (m_ForceEnabled) {
		switch (p_motor) {
		case 0:
			if (m_numAxes > 0) {
				m_Effects[tForceEffectConstant].SetConstantForce(p_value, 0);
			}
			break;
		case 1:
			if (m_numAxes > 1) {
				m_Effects[tForceEffectConstant].SetConstantForce(0, p_value);
			}
			break;
		}
	}
}

// FUNCTION: LEGORACERS2 0x4ee430
void cJoystick::ApplySpring(float p_coefficient)
{
	if (m_ForceEnabled) {
		m_Effects[tForceEffectSpring].SetSpring(p_coefficient);
	}
}

// FUNCTION: LEGORACERS2 0x4ee450
void cJoystick::ApplyFriction(float p_coefficient)
{
	if (m_ForceEnabled) {
		m_Effects[tForceEffectFriction].SetFriction(p_coefficient);
	}
}

// FUNCTION: LEGORACERS2 0x4ee470
void cJoystick::ApplySinePeriodic(float p_frequency, float p_magnitude)
{
	if (m_ForceEnabled) {
		m_Effects[tForceEffectSine].SetSine(p_frequency, p_magnitude);
	}
}

// FUNCTION: LEGORACERS2 0x4ee4a0
void cJoystick::ApplyJolt(float p_strength)
{
	if (m_ForceEnabled) {
		m_Effects[tForceEffectJolt].SetJolt(p_strength, p_strength);
	}
}

// FUNCTION: LEGORACERS2 0x4ee4c0
void cJoystick::ApplySquarePeriodic(float p_a, float p_b, float p_c)
{
	if (m_ForceEnabled) {
		m_Effects[tForceEffectSquare].SetSquare(p_a, p_b, p_c);
	}
}

// FUNCTION: LEGORACERS2 0x4ee4f0
void cJoystick::ApplyRumble(float p_frequency, float p_magnitude, float p_duration)
{
	if (m_ForceEnabled) {
		m_Effects[tForceEffectRumble].SetRumble(p_frequency, p_magnitude, p_duration);
	}
}

// FUNCTION: LEGORACERS2 0x4ee520
void cJoystick::RemoveConstantForce()
{
	if (m_ForceEnabled) {
		m_Effects[tForceEffectConstant].Stop();
	}
}

// FUNCTION: LEGORACERS2 0x4ee540
void cJoystick::RemoveRumble()
{
	if (m_ForceEnabled) {
		m_Effects[tForceEffectRumble].Stop();
	}
}

// FUNCTION: LEGORACERS2 0x4ee560
void cJoystick::RemoveSpring()
{
	if (m_ForceEnabled) {
		m_Effects[tForceEffectSpring].Stop();
	}
}

// FUNCTION: LEGORACERS2 0x4ee580
void cJoystick::RemoveFriction()
{
	if (m_ForceEnabled) {
		m_Effects[tForceEffectFriction].Stop();
	}
}

// FUNCTION: LEGORACERS2 0x4ee5a0
void cJoystick::RemoveSinePeriodic()
{
	if (m_ForceEnabled) {
		m_Effects[tForceEffectSine].Stop();
	}
}

// FUNCTION: LEGORACERS2 0x4ee5c0
void cJoystick::RemoveSquarePeriodic()
{
	if (m_ForceEnabled) {
		m_Effects[tForceEffectSquare].Stop();
	}
}

// FUNCTION: LEGORACERS2 0x4ee5e0
void cJoystick::RemoveJolt()
{
	if (m_ForceEnabled) {
		m_Effects[tForceEffectJolt].Stop();
	}
}

// FUNCTION: LEGORACERS2 0x4ee600
void cJoystick::ReleaseForceEffects()
{
	g_effectResult = Device->SendForceFeedbackCommand(2);
	CheckDirectInputResult(Device, g_effectResult, "IDirectInputDevice8_SendForceFeedbackCommand");
	for (int i = 0; i < 7; i++) {
		m_Effects[i].Release();
	}

	ResetForceFeedback();
}

// FUNCTION: LEGORACERS2 0x4ee660
void cJoystick::SetAutoCentre(int p_flag)
{
	DIPROPDWORD prop;
	prop.diph.dwSize = sizeof(DIPROPDWORD);
	prop.diph.dwHeaderSize = sizeof(DIPROPHEADER);
	prop.diph.dwObj = 0;
	prop.diph.dwHow = DIPH_DEVICE;
	prop.dwData = p_flag != 0;

	g_effectResult = Device->SetProperty(DIPROP_AUTOCENTER, &prop.diph);
}

// The square-wave builder returns no effect (folded with the other `return 0` functions).
// FUNCTION: LEGORACERS2 0x473140 FOLDED
const DIEFFECT* BuildSquareEffect(int, float, float, float)
{
	return 0;
}
