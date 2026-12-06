#include "joystick.h"
#include "maths.h"
#include <math.h>
#include <string.h>

#pragma comment(lib, "dinput8.lib")
#pragma comment(lib, "dxguid.lib")

// LIBRARY data of dinput8/dxguid, named so reccmp pairs the original's copy.
// GLOBAL: LEGORACERS2 0x53ae04
// c_dfDIJoystick

// The DirectInput joystick and its force-feedback effects (0x4ec650 - 0x4ee6b0). The unit starts
// with the maths.h initialiser (0x4ec650 thunk, 0x4ec660).

// GLOBAL: LEGORACERS2 0x6e4634
HRESULT g_unk0x6e4634;

// The (empty) destructor of cForceEffect is the shared empty function 0x479030 in the original (D4).
// match-only: our linker does not fold it, so the destructor calls the annotated copy of that function
// (cSecondaryEffectsManager::Render, secondaryfxmanager.cpp) directly. The real class is included
// (a local one-slot redeclaration was an ODR conflict, 0x4 vs 0x5c bytes; typeaudit ta2).
#include "secondaryfxmanager.h"

inline cForceEffect::~cForceEffect()
{
	((cSecondaryEffectsManager*) this)->cSecondaryEffectsManager::Render();
}

// GLOBAL: LEGORACERS2 0x6e47d0
cJoystick* g_unk0x6e47d0;

// FUNCTION: LEGORACERS2 0x4ec670
cForceEffect::cForceEffect()
{
	m_unk0x0c = 0;
	m_effect = NULL;
	m_unk0x08 = 0;
	m_device = NULL;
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
cForceEffect::cForceEffect(LPDIRECTINPUTDEVICE8 p_device, unsigned int p_type, unsigned int p_count)
{
	if (p_count > 2) {
		p_count = 2;
	}

	m_unk0x0c = p_count;
	m_unk0xe0 = 0;
	m_effect = NULL;
	m_unk0x08 = 0;
	m_device = p_device;

	if (p_device) {
		LPCDIEFFECT effect;
		switch (p_type) {
		case 0:
			effect = FUN_004ec820(p_count, 0, 0);
			g_unk0x6e4634 = p_device->CreateEffect(GUID_ConstantForce, effect, &m_effect, NULL);
			break;
		case 1:
			effect = FUN_004ecbe0(p_count, 0);
			g_unk0x6e4634 = p_device->CreateEffect(GUID_Friction, effect, &m_effect, NULL);
			break;
		case 2:
			effect = FUN_004eca50(p_count, 0);
			g_unk0x6e4634 = p_device->CreateEffect(GUID_Spring, effect, &m_effect, NULL);
			break;
		case 3:
			effect = FUN_004ed030(p_count, 1.0f, 0);
			g_unk0x6e4634 = p_device->CreateEffect(GUID_Sine, effect, &m_effect, NULL);
			break;
		case 4:
			effect = FUN_00473140(p_count, 1.0f, 0, 0.5f);
			g_unk0x6e4634 = p_device->CreateEffect(GUID_Square, effect, &m_effect, NULL);
			break;
		case 5:
			effect = FUN_004ecd70(p_count, 0, 0);
			g_unk0x6e4634 = p_device->CreateEffect(GUID_ConstantForce, effect, &m_effect, NULL);
			break;
		case 6:
			effect = FUN_004ed250(p_count, 0, 0, 0);
			g_unk0x6e4634 = p_device->CreateEffect(GUID_Sine, effect, &m_effect, NULL);
			break;
		}
	}
}

// The DIEFFECT builders write every field through the static pointer (reloaded per store, as the
// original does) and clear the effect with a hand-written dword/byte fill.
// The DIEFFECT builders. Each keeps its effect structure in a static buffer reached through a data
// pointer plus an "initialise once" flag, with the type-specific parameters placed behind the
// 0x38-byte (DX5-sized) effect. rgdwAxes is shared (X, Y).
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
LPCDIEFFECT FUN_004ec820(int p_type, float p_x, float p_y)
{
	static char s_buf[0x44];
	static char* s_eff = s_buf;
	static int s_init = 1;
	static LONG* s_mag = (LONG*) (s_eff + 0x38);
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
		*(DWORD*) ((char*) s_eff + 0x34) = 0; // dwStartDelay
		((DIEFFECT_DX5*) s_eff)->lpvTypeSpecificParams = s_mag;
		((DIEFFECT_DX5*) s_eff)->cbTypeSpecificParams = 4;
		((DIEFFECT_DX5*) s_eff)->rgdwAxes = s_effectAxes;
		((DIEFFECT_DX5*) s_eff)->cAxes = 0;
		((DIEFFECT_DX5*) s_eff)->rglDirection = s_dir;
	}

	if (p_type == 1) {
		p_x = p_x * 10000.0f;
		((DIEFFECT_DX5*) s_eff)->cAxes = p_type;
		((DIEFFECT_DX5*) s_eff)->rglDirection[0] = 0;
		FIST(*s_mag, p_x);
		return (LPCDIEFFECT) s_eff;
	}
	((DIEFFECT_DX5*) s_eff)->cAxes = p_type;
	*s_mag = FUN_inline_FloatToInt((float) sqrt(p_y * p_y + p_x * p_x) * 10000.0f);
	((DIEFFECT_DX5*) s_eff)->rglDirection[0] = FUN_inline_FloatToInt(p_x * 10000.0f);
	((DIEFFECT_DX5*) s_eff)->rglDirection[1] = FUN_inline_FloatToInt(p_y * 10000.0f);
	return (LPCDIEFFECT) s_eff;
}

// FUNCTION: LEGORACERS2 0x4eca50
LPCDIEFFECT FUN_004eca50(int p_type, float p_coefficient)
{
	static char s_buf[0x58];
	static char* s_eff = s_buf;
	static int s_init = 1;
	static LONG* s_cond = (LONG*) (s_eff + 0x38);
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
		((DIEFFECT_DX5*) s_eff)->cAxes = p_type;
		((DIEFFECT_DX5*) s_eff)->lpEnvelope = NULL;
		*(DWORD*) ((char*) s_eff + 0x34) = 0; // dwStartDelay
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
LPCDIEFFECT FUN_004ecbe0(int p_type, float p_coefficient)
{
	static char s_buf[0x58];
	static char* s_eff = s_buf;
	static int s_init = 1;
	static LONG* s_cond = (LONG*) (s_eff + 0x38);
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
		((DIEFFECT_DX5*) s_eff)->cAxes = p_type;
		((DIEFFECT_DX5*) s_eff)->lpEnvelope = NULL;
		*(DWORD*) ((char*) s_eff + 0x34) = 0; // dwStartDelay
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
LPCDIEFFECT FUN_004ecd70(int p_type, float p_x, float p_y)
{
	static char s_buf[0x38 + 4 + 0x14 + 8];
	static char* s_eff = s_buf;
	static int s_init = 1;
	static LONG* s_mag = (LONG*) (s_eff + 0x38);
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
		*(DWORD*) ((char*) s_eff + 0x34) = 0; // dwStartDelay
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

	if (p_type == 1) {
		p_x = p_x * 10000.0f;
		((DIEFFECT_DX5*) s_eff)->cAxes = p_type;
		((DIEFFECT_DX5*) s_eff)->rglDirection[0] = 0;
		FIST(*s_mag, p_x);
		return (LPCDIEFFECT) s_eff;
	}
	((DIEFFECT_DX5*) s_eff)->cAxes = p_type;
	*s_mag = FUN_inline_FloatToInt((float) sqrt(p_y * p_y + p_x * p_x) * 10000.0f);
	((DIEFFECT_DX5*) s_eff)->rglDirection[0] = FUN_inline_FloatToInt(p_x * 10000.0f);
	((DIEFFECT_DX5*) s_eff)->rglDirection[1] = FUN_inline_FloatToInt(p_y * 10000.0f);
	return (LPCDIEFFECT) s_eff;
}

// FUNCTION: LEGORACERS2 0x4ed030
LPCDIEFFECT FUN_004ed030(int p_type, float p_frequency, float p_magnitude)
{
	static char s_buf[0x38 + 0x10 + 0xc];
	static char* s_eff = s_buf;
	static int s_init = 1;
	static LONG* s_per = (LONG*) (s_eff + 0x38);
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
		((DIEFFECT_DX5*) s_eff)->cAxes = p_type;
		((DIEFFECT_DX5*) s_eff)->lpEnvelope = NULL;
		*(DWORD*) ((char*) s_eff + 0x34) = 0; // dwStartDelay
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
		s_per[3] = FUN_inline_FloatToInt(period * 10000.0f);
	}
	s_per[0] = FUN_inline_FloatToInt(p_magnitude * 10000.0f);
	return (LPCDIEFFECT) s_eff;
}

// FUNCTION: LEGORACERS2 0x4ed250
LPCDIEFFECT FUN_004ed250(int p_type, float p_frequency, float p_magnitude, float p_duration)
{
	static char s_buf[0x38 + 0x10 + 0x14 + 0xc];
	static char* s_eff = s_buf;
	static int s_init = 1;
	static LONG* s_per = (LONG*) (s_eff + 0x38);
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
		((DIEFFECT_DX5*) s_eff)->cAxes = p_type;
		*(DWORD*) ((char*) s_eff + 0x34) = 0; // dwStartDelay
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
		s_per[3] = FUN_inline_FloatToInt(period * 10000.0f);
	}
	s_per[0] = FUN_inline_FloatToInt(p_magnitude * 10000.0f);
	float duration = p_duration * 1000000.0f;
	((DIEFFECT_DX5*) s_eff)->dwDuration = FUN_inline_FloatToInt(duration);
	s_env[2] = FUN_inline_FloatToInt(duration * 0.2f);
	s_env[4] = FUN_inline_FloatToInt(duration * 0.33333334f);
	return (LPCDIEFFECT) s_eff;
}

// FUNCTION: LEGORACERS2 0x4ed520
void cForceEffect::FUN_004ed520(float p_x, float p_y)
{
	__asm { } // match-only: an asm block that emits nothing forces the ebp frame (notes/unfixable_audit.md)
	LPCDIEFFECT effect = FUN_004ec820(m_unk0x0c, p_x, p_y);
	g_unk0x6e4634 = m_effect->SetParameters(effect, 0x20000140);
	if (g_unk0x6e4634 != 0) {
		FUN_004aed00(m_device, g_unk0x6e4634, "IDirectInputEffect_SetParameters");
	}
	else {
		m_unk0x08 = 1;
	}
}

// FUNCTION: LEGORACERS2 0x4ed580
void cForceEffect::FUN_004ed580(float p_coefficient)
{
	__asm { } // match-only: an asm block that emits nothing forces the ebp frame (notes/unfixable_audit.md)
	if (m_effect) {
		LPCDIEFFECT effect = FUN_004eca50(m_unk0x0c, p_coefficient);
		g_unk0x6e4634 = m_effect->SetParameters(effect, 0x20000100);
		if (g_unk0x6e4634 != 0) {
			FUN_004aed00(m_device, g_unk0x6e4634, "IDirectInputEffect_SetParameters");
		}
		else {
			m_unk0x08 = 1;
		}
	}
}

// FUNCTION: LEGORACERS2 0x4ed5e0
void cForceEffect::FUN_004ed5e0(float p_coefficient)
{
	__asm { } // match-only: an asm block that emits nothing forces the ebp frame (notes/unfixable_audit.md)
	if (m_effect) {
		LPCDIEFFECT effect = FUN_004ecbe0(m_unk0x0c, p_coefficient);
		g_unk0x6e4634 = m_effect->SetParameters(effect, 0x20000100);
		if (g_unk0x6e4634 != 0) {
			FUN_004aed00(m_device, g_unk0x6e4634, "IDirectInputEffect_SetParameters");
		}
		else {
			m_unk0x08 = 1;
		}
	}
}

// FUNCTION: LEGORACERS2 0x4ed640
void cForceEffect::FUN_004ed640(float p_x, float p_y)
{
	if (m_effect) {
		LPCDIEFFECT effect = FUN_004ecd70(m_unk0x0c, p_x, p_y);
		g_unk0x6e4634 = m_effect->SetParameters(effect, 0x20000141);
		if (g_unk0x6e4634 != 0) {
			FUN_004aed00(m_device, g_unk0x6e4634, "IDirectInputEffect_SetParameters");
		}
		else {
			m_unk0x08 = 1;
		}
	}
}

// FUNCTION: LEGORACERS2 0x4ed6a0
void cForceEffect::FUN_004ed6a0(float p_frequency, float p_magnitude)
{
	__asm { } // match-only: an asm block that emits nothing forces the ebp frame (notes/unfixable_audit.md)
	if (m_effect) {
		LPCDIEFFECT effect = FUN_004ed030(m_unk0x0c, p_frequency, p_magnitude);
		g_unk0x6e4634 = m_effect->SetParameters(effect, 0x20000100);
		if (g_unk0x6e4634 != 0) {
			FUN_004aed00(m_device, g_unk0x6e4634, "IDirectInputEffect_SetParameters");
		}
		else {
			m_unk0x08 = 1;
		}
	}
}

// FUNCTION: LEGORACERS2 0x4ed700
void cForceEffect::FUN_004ed700(float p_frequency, float p_magnitude, float p_duration)
{
	if (m_effect) {
		LPCDIEFFECT effect = FUN_004ed250(m_unk0x0c, p_frequency, p_magnitude, p_duration);
		g_unk0x6e4634 = m_effect->SetParameters(effect, 0x20000101);
		if (g_unk0x6e4634 != 0) {
			FUN_004aed00(m_device, g_unk0x6e4634, "IDirectInputEffect_SetParameters");
		}
		else {
			m_unk0x08 = 1;
		}
	}
}

// FUNCTION: LEGORACERS2 0x4ed760
void cForceEffect::FUN_004ed760(float p_a, float p_b, float p_c)
{
	if (m_effect) {
		LPCDIEFFECT effect = FUN_00473140(m_unk0x0c, p_a, p_b, p_c);
		g_unk0x6e4634 = m_effect->SetParameters(effect, 0x20000140);
		if (g_unk0x6e4634 != 0) {
			FUN_004aed00(m_device, g_unk0x6e4634, "IDirectInputEffect_SetParameters");
		}
		else {
			m_unk0x08 = 1;
		}
	}
}

// FUNCTION: LEGORACERS2 0x4ed7c0
int cForceEffect::FUN_004ed7c0()
{
	if (m_effect == NULL || m_unk0x08 == 0) {
		return 0;
	}

	g_unk0x6e4634 = m_effect->Stop();
	m_unk0x08 = 0;
	for (int i = 0; i < 2; i++) {
		m_unk0xe0 = 0;
	}
	return g_unk0x6e4634 == 0;
}

// FUNCTION: LEGORACERS2 0x4ed810
int cForceEffect::FUN_004ed810()
{
	if (m_effect) {
		m_effect->Unload();
		m_effect->Release();
		m_effect = NULL;
	}

	m_device = NULL;
	m_unk0x08 = 0;
	m_unk0x0c = 0;
	return 1;
}

// FUNCTION: LEGORACERS2 0x4ed850
void cJoystick::VTable0x20()
{
	SetForegroundWindow(g_unk0x67a4a0.m_hwnd);
	FUN_004ee0c0();
	FUN_004ee600();
	FUN_004ee660(1);
	FUN_004ee110();
	if (m_device) {
		m_device->Release();
		m_device = NULL;
	}

	m_unk0x2118 = 0;
	m_numAxes = 0;
	m_numForceAxes = 0;
	m_unk0x211c = 0;
	m_forceEnabled = 0;
}

// FUNCTION: LEGORACERS2 0x4ed8c0
cJoystick::cJoystick()
	: m_numAxes(0), m_numForceAxes(0), m_acquired(0), m_unk0x2118(0), m_forceEnabled(0)
{
	m_type = tJoystick;
}

// FUNCTION: LEGORACERS2 0x4ed940
int cJoystick::VTable0x24()
{
	return 0 < m_numForceAxes;
}

// FUNCTION: LEGORACERS2 0x4ed950
void cJoystick::FUN_004ed950()
{
	m_numAxes = 6;
	for (int i = 0; i < m_numAxes; i++) {
		m_axes[i].FUN_004edc10((int) &m_state, i * 4, m_device);
	}
}

// FUNCTION: LEGORACERS2 0x4ed9a0
int cJoystick::FUN_004ed9a0(const DIDEVICEINSTANCE* p_instance)
{
	LPDIRECTINPUTDEVICE8 device;
	DIDEVCAPS* caps;

	SetForegroundWindow(g_unk0x67a4a0.m_hwnd);
	if (m_unk0x2118) {
		VTable0x20();
	}

	m_type = tJoystick;
	m_unk0x2118 = 1;
	m_unk0x211c = 0;
	m_forceEnabled = 0;

	caps = &m_caps;
	g_unk0x6e4634 = g_unk0x653080.m_directInput->CreateDevice(p_instance->guidInstance, &device, NULL);
	FUN_004aed00(device, g_unk0x6e4634, "CreateDevice");
	m_device = device;

	g_unk0x6e4634 = m_device->SetDataFormat(&c_dfDIJoystick);
	FUN_004aed00(m_device, g_unk0x6e4634, "IDirectInputDevice8_SetDataFormat");

	g_unk0x6e4634 = m_device->SetCooperativeLevel(g_unk0x67a4a0.m_hwnd, DISCL_EXCLUSIVE | DISCL_FOREGROUND);
	FUN_004aed00(m_device, g_unk0x6e4634, "IDirectInputDevice8_SetCooperativeLevel");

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

	g_unk0x6e4634 = m_device->GetCapabilities(caps);
	FUN_004aed00(m_device, g_unk0x6e4634, "IDirectInputDevice8_GetCapabilities");

	m_numAxes = 0;
	m_numForceAxes = 0;
	FUN_004ee0c0();

	g_unk0x6e4634 = m_device->EnumObjects(FUN_004edbd0, this, DIDFT_AXIS);
	FUN_004aed00(m_device, g_unk0x6e4634, "IDirectInputDevice8_EnumObjects");

	g_unk0x6e47d0 = this;
	FUN_004ed950();
	if (caps->dwFlags & DIDC_FORCEFEEDBACK) {
		FUN_004ee190(this);
	}

	return 1;
}

// FUNCTION: LEGORACERS2 0x4edb50
BOOL CALLBACK FUN_004edb50(const DIDEVICEINSTANCE* p_instance, void* p_ref)
{
	cJoystick* joystick = new cJoystick();
	if (joystick->FUN_004ed9a0(p_instance) == 1) {
		g_unk0x653080.FUN_004af090(joystick);
	}
	else if (joystick) {
		delete joystick;
	}

	return 1;
}

// FUNCTION: LEGORACERS2 0x4edbd0
BOOL CALLBACK FUN_004edbd0(const DIDEVICEOBJECTINSTANCE* p_object, void* p_ref)
{
	return ((cJoystick*) p_ref)->FUN_004edd20(p_object);
}

// FUNCTION: LEGORACERS2 0x4edbf0
cJoystickAxis::cJoystickAxis()
{
	m_offset = 0;
	m_unk0x08 = 0;
	m_value = NULL;
	m_device = NULL;
	m_range = 1.0f;
	m_min = 0.0f;
	m_max = 0.0f;
}

// FUNCTION: LEGORACERS2 0x4edc10
void cJoystickAxis::FUN_004edc10(int p_state, int p_offset, LPDIRECTINPUTDEVICE8 p_device)
{
	m_device = p_device;
	m_offset = p_offset;
	m_value = (int*) (p_state + p_offset);
	m_unk0x08 = FUN_004edc50(-255.0f, 255.0f);
}

// FUNCTION: LEGORACERS2 0x4edc50
int cJoystickAxis::FUN_004edc50(float p_min, float p_max)
{
	DIPROPRANGE range;
	int tmp;
	range.diph.dwSize = sizeof(DIPROPRANGE);
	range.diph.dwHeaderSize = sizeof(DIPROPHEADER);
	range.diph.dwObj = m_offset;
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

	g_unk0x6e4634 = m_device->SetProperty(DIPROP_RANGE, &range.diph);
	// match-only: the original re-reads m_min / m_max / m_unk0x08 after storing them, so the range on the
	// failure path is the difference of the FLOAT-ROUNDED limits (a forwarded 80-bit difference of the
	// integer limits differs above 2^24). The volatile view reproduces the re-reads; the plain stores and the
	// early read of m_unk0x08 follow the original's schedule (b245).
	// fw1: on the failure path the limits are copied as DWORDs (int stores, float re-read = not forwarded, and
	// the scheduler then hoists the m_max chain: orig `mov ecx,[p_max]; mov eax,[p_min]` with IL order min, max);
	// a volatile access is a scheduling barrier in BOTH directions, so only the final m_unk0x08 read stays volatile.
	if (g_unk0x6e4634 != 0) {
		*(int*) &m_min = *(int*) &p_min;
		*(int*) &m_max = *(int*) &p_max;
		UpdateRange();
		*(float*) &m_unk0x08 = 0.0f; // match-only: same bytes as `= 0`, but the int read below is not forwarded
		return m_unk0x08;
	}

	volatile cJoystickAxis* self = this;
	m_min = (float) range.lMin;
	m_unk0x08 = 1;
	int ret = self->m_unk0x08;
	self->m_max = (float) range.lMax;
	self->m_range = self->m_max - self->m_min;
	return ret;
}

// FUNCTION: LEGORACERS2 0x4edcf0
float cJoystickAxis::FUN_004edcf0()
{
	if (m_unk0x08 == 0) {
		return 0.0f;
	}

	float pos = ((float) *m_value - m_min) / m_range;
	return (pos + pos) - 1.0f;
}

// FUNCTION: LEGORACERS2 0x4edd20
int cJoystick::FUN_004edd20(const DIDEVICEOBJECTINSTANCE* p_object)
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
int cJoystick::VTable0x00(int p_flag)
{
	DIDEVCAPS* caps = &m_caps;
	DWORD flags;
	void* state;

	if (m_device) {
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

		g_unk0x6e4634 = m_device->GetCapabilities(caps);
		if (g_unk0x6e4634 == 0 && ((flags = caps->dwFlags) & DIDC_ATTACHED)) {
			if ((flags & DIDC_POLLEDDEVICE) && (flags & DIDC_POLLEDDATAFORMAT)) {
				g_unk0x6e4634 = m_device->Poll();
				if (g_unk0x6e4634 != 0) {
					g_unk0x6e4634 = m_device->Acquire();
					if (g_unk0x6e4634 != 0) {
						goto done;
					}

					g_unk0x6e4634 = m_device->Poll();
					if (g_unk0x6e4634 != 0) {
						goto done;
					}
				}
			}

			g_unk0x6e4634 = m_device->GetDeviceState(sizeof(DIJOYSTATE), &m_state);
			if (g_unk0x6e4634 != 0) {
				g_unk0x6e4634 = m_device->Acquire();
				if (g_unk0x6e4634 != 0) {
					goto done;
				}

				g_unk0x6e4634 = m_device->GetDeviceState(sizeof(DIJOYSTATE), &m_state);
			}
		}
		else {
			state = &m_state;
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
	FUN_004edf20();
	return 1;
}

// FUNCTION: LEGORACERS2 0x4edec0
void cJoystick::VTable0x44()
{
	for (int i = 0; i < 7; i++) {
		m_effects[i].FUN_004ed7c0();
	}
}

// FUNCTION: LEGORACERS2 0x4edee0
void cJoystick::VTable0x18(int p_enable)
{
	if (p_enable == 0) {
		m_forceEnabled = 0;
		VTable0x44();
	}
	else {
		m_forceEnabled = 1;
	}
}

// FUNCTION: LEGORACERS2 0x4edf10
int cJoystick::VTable0x14()
{
	return m_numAxes;
}

// The device's capabilities (cInputDevice::m_caps) through the base pointer.
// match-only: the accessor's returned pointer keeps the caps load below the m_unk0x211c store (Q6)
static inline const DIDEVCAPS* FUN_inline_Caps(cInputDevice* p_device)
{
	return &p_device->m_caps;
}

// FUNCTION: LEGORACERS2 0x4edf20
void cJoystick::FUN_004edf20()
{
	if (m_unk0x211c == 0 && m_device != NULL) {
		if (m_state.lX | m_state.lY | m_state.lZ | m_state.lRx | m_state.lRy | m_state.lRz | m_state.rglSlider[0] | m_state.rglSlider[1]) {
			m_unk0x211c = 1;
			if (FUN_inline_Caps(this)->dwAxes > 2) {
				if (m_numAxes > 1) {
					int i = 1;
					do {
						m_axes[i].FUN_004edfc0();
						i++;
					} while (i < m_numAxes);
				}
			}
		}
	}
}

// FUNCTION: LEGORACERS2 0x4edfc0
void cJoystickAxis::FUN_004edfc0()
{
	if (m_unk0x08 != 0) {
		float pos = ((float) *m_value - m_min) / m_range;
		pos = (pos + pos) - 1.0f;
		if (pos > 0.5f) {
			float max = m_max;
			m_max = max + m_range;
			m_range = m_max - m_min;
		}
		else if (pos < -0.5f) {
			m_min = m_min - m_range;
			m_range = m_max - m_min;
		}
	}
}

// FUNCTION: LEGORACERS2 0x4ee020
int cJoystick::VTable0x04(unsigned int p_button)
{
	if (p_button >= m_caps.dwButtons) {
		return 0;
	}

	return m_state.rgbButtons[p_button] != 0;
}

// FUNCTION: LEGORACERS2 0x4ee050
float cJoystick::VTable0x08(int p_button)
{
	if (VTable0x04(p_button) == 1) {
		return 1.0f;
	}

	return 0.0f;
}

// FUNCTION: LEGORACERS2 0x4ee080
float cJoystick::VTable0x0c(int p_axis)
{
	if (p_axis < m_numAxes && p_axis >= 0) {
		return m_axes[p_axis].FUN_004edcf0();
	}

	return 0.0f;
}

// FUNCTION: LEGORACERS2 0x4ee0c0
int cJoystick::FUN_004ee0c0()
{
	g_unk0x6e4634 = m_device->Acquire();
	m_acquired = 1;
	FUN_004aed00(m_device, g_unk0x6e4634, "IDirectInputDevice8_Acquire");
	return g_unk0x6e4634 == 0;
}

// FUNCTION: LEGORACERS2 0x4ee110
int cJoystick::FUN_004ee110()
{
	m_acquired = 0;
	g_unk0x6e4634 = m_device->Unacquire();
	FUN_004aed00(m_device, g_unk0x6e4634, "IDirectInputDevice8_Unacquire");
	return g_unk0x6e4634 == 0;
}

// FUNCTION: LEGORACERS2 0x4ee160
void cJoystick::FUN_004ee160()
{
	g_unk0x6e4634 = m_device->SendForceFeedbackCommand(1);
	FUN_004aed00(m_device, g_unk0x6e4634, "IDirectInputDevice8_SendForceFeedbackCommand");
}

// FUNCTION: LEGORACERS2 0x4ee190
void cJoystick::FUN_004ee190(cJoystick* p_joystick)
{
	FUN_004ee160();

	m_effects[0] = cForceEffect(GetDevice(), 0, m_numForceAxes);
	FUN_004aed00(GetDevice(), g_unk0x6e4634, "IDirectInputDevice8_CreateEffect");
	m_effects[3] = cForceEffect(GetDevice(), 3, m_numForceAxes);
	FUN_004aed00(GetDevice(), g_unk0x6e4634, "IDirectInputDevice8_CreateEffect");
	m_effects[1] = cForceEffect(GetDevice(), 1, m_numForceAxes);
	FUN_004aed00(GetDevice(), g_unk0x6e4634, "IDirectInputDevice8_CreateEffect");
	m_effects[2] = cForceEffect(GetDevice(), 2, m_numForceAxes);
	FUN_004aed00(GetDevice(), g_unk0x6e4634, "IDirectInputDevice8_CreateEffect");
	m_effects[4] = cForceEffect(GetDevice(), 4, m_numForceAxes);
	FUN_004aed00(GetDevice(), g_unk0x6e4634, "IDirectInputDevice8_CreateEffect");
	m_effects[5] = cForceEffect(GetDevice(), 5, m_numForceAxes);
	FUN_004aed00(GetDevice(), g_unk0x6e4634, "IDirectInputDevice8_CreateEffect");
	m_effects[6] = cForceEffect(GetDevice(), 6, m_numForceAxes);
	FUN_004aed00(GetDevice(), g_unk0x6e4634, "IDirectInputDevice8_CreateEffect");

	FUN_004ee110();
	FUN_004ee660(0);
}

// FUNCTION: LEGORACERS2 0x4ee3d0
void cJoystick::VTable0x28(int p_motor, float p_value)
{
	if (m_forceEnabled) {
		switch (p_motor) {
		case 0:
			if (m_numAxes > 0) {
				m_effects[0].FUN_004ed520(p_value, 0);
			}
			break;
		case 1:
			if (m_numAxes > 1) {
				m_effects[0].FUN_004ed520(0, p_value);
			}
			break;
		}
	}
}

// FUNCTION: LEGORACERS2 0x4ee430
void cJoystick::VTable0x2c(float p_coefficient)
{
	if (m_forceEnabled) {
		m_effects[2].FUN_004ed580(p_coefficient);
	}
}

// FUNCTION: LEGORACERS2 0x4ee450
void cJoystick::VTable0x30(float p_coefficient)
{
	if (m_forceEnabled) {
		m_effects[1].FUN_004ed5e0(p_coefficient);
	}
}

// FUNCTION: LEGORACERS2 0x4ee470
void cJoystick::VTable0x38(float p_frequency, float p_magnitude)
{
	if (m_forceEnabled) {
		m_effects[3].FUN_004ed6a0(p_frequency, p_magnitude);
	}
}

// FUNCTION: LEGORACERS2 0x4ee4a0
void cJoystick::VTable0x34(float p_strength)
{
	if (m_forceEnabled) {
		m_effects[5].FUN_004ed640(p_strength, p_strength);
	}
}

// FUNCTION: LEGORACERS2 0x4ee4c0
void cJoystick::VTable0x3c(float p_a, float p_b, float p_c)
{
	if (m_forceEnabled) {
		m_effects[4].FUN_004ed760(p_a, p_b, p_c);
	}
}

// FUNCTION: LEGORACERS2 0x4ee4f0
void cJoystick::VTable0x40(float p_frequency, float p_magnitude, float p_duration)
{
	if (m_forceEnabled) {
		m_effects[6].FUN_004ed700(p_frequency, p_magnitude, p_duration);
	}
}

// FUNCTION: LEGORACERS2 0x4ee520
void cJoystick::VTable0x48()
{
	if (m_forceEnabled) {
		m_effects[0].FUN_004ed7c0();
	}
}

// FUNCTION: LEGORACERS2 0x4ee540
void cJoystick::VTable0x60()
{
	if (m_forceEnabled) {
		m_effects[6].FUN_004ed7c0();
	}
}

// FUNCTION: LEGORACERS2 0x4ee560
void cJoystick::VTable0x4c()
{
	if (m_forceEnabled) {
		m_effects[2].FUN_004ed7c0();
	}
}

// FUNCTION: LEGORACERS2 0x4ee580
void cJoystick::VTable0x50()
{
	if (m_forceEnabled) {
		m_effects[1].FUN_004ed7c0();
	}
}

// FUNCTION: LEGORACERS2 0x4ee5a0
void cJoystick::VTable0x54()
{
	if (m_forceEnabled) {
		m_effects[3].FUN_004ed7c0();
	}
}

// FUNCTION: LEGORACERS2 0x4ee5c0
void cJoystick::VTable0x58()
{
	if (m_forceEnabled) {
		m_effects[4].FUN_004ed7c0();
	}
}

// FUNCTION: LEGORACERS2 0x4ee5e0
void cJoystick::VTable0x5c()
{
	if (m_forceEnabled) {
		m_effects[5].FUN_004ed7c0();
	}
}

// FUNCTION: LEGORACERS2 0x4ee600
void cJoystick::FUN_004ee600()
{
	g_unk0x6e4634 = m_device->SendForceFeedbackCommand(2);
	FUN_004aed00(m_device, g_unk0x6e4634, "IDirectInputDevice8_SendForceFeedbackCommand");
	for (int i = 0; i < 7; i++) {
		m_effects[i].FUN_004ed810();
	}

	FUN_004ee160();
}

// FUNCTION: LEGORACERS2 0x4ee660
void cJoystick::FUN_004ee660(int p_flag)
{
	DIPROPDWORD prop;
	prop.diph.dwSize = sizeof(DIPROPDWORD);
	prop.diph.dwHeaderSize = sizeof(DIPROPHEADER);
	prop.diph.dwObj = 0;
	prop.diph.dwHow = DIPH_DEVICE;
	prop.dwData = p_flag != 0;

	g_unk0x6e4634 = m_device->SetProperty(DIPROP_AUTOCENTER, &prop.diph);
}

// Effect table lookup that returns no effect: the shared `return 0` 0x473140 (folded; annotated in
// third_party/strmbase/library_folds.txt).
const DIEFFECT* FUN_00473140(int, float, float, float)
{
	return 0;
}
