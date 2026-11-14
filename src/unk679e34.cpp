#include "unk679e34.h"

// FUNCTION: LEGORACERS2 0x4b97f0
cUnk0x4fa8f0* FUN_004b97f0(cUnk0x4fa8f0* p_buffer)
{
	FUN_004b95e0();
	return g_unk0x679e34->FUN_004f4cc0(p_buffer);
}

// FUNCTION: LEGORACERS2 0x4b9810
int FUN_004b9810(int p_a, cUnk0x54* p_b)
{
	FUN_004b95e0();
	return (int) g_unk0x679e34->FUN_004f4cf0(p_a, p_b);
}

// FUNCTION: LEGORACERS2 0x4b9830
void FUN_004b9830(cUnk0x4d7eb0* p_body)
{
	FUN_004b95e0();
	g_unk0x679e34->FUN_004f4df0(p_body);
}

// FUNCTION: LEGORACERS2 0x4b9850
void FUN_004b9850(int p_a)
{
	g_unk0x679e34->FUN_004f4e00((cUnk0x4d7eb0*) p_a);
}

// FUNCTION: LEGORACERS2 0x4b9870
void FUN_004b9870(int* p_a)
{
	FUN_004b95e0();
	g_unk0x679e34->FUN_004f4dc0((cUnk0x4d7eb0**) p_a);
}

// FUNCTION: LEGORACERS2 0x4b9890
int FUN_004b9890(cUnk0x4fa8f0** p_buffer)
{
	FUN_004b95e0();
	return g_unk0x679e34->FUN_004f4e10(p_buffer);
}

// FUNCTION: LEGORACERS2 0x4b98b0
cUnk0x4fa8f0* FUN_004b98b0(int p_source)
{
	FUN_004b95e0();
	return g_unk0x679e34->FUN_004f4d30(p_source);
}

// FUNCTION: LEGORACERS2 0x4b98d0
void FUN_004b98d0(cUnk0x4fa8f0** p_shell, int p_a, int p_b, int p_c, int p_d)
{
	FUN_004b95e0();
	g_unk0x679e34->FUN_004f4ff0(p_shell, p_a, p_b, p_c, p_d);
}

// No direct callers found; ret 8 without using ecx, so __stdcall (or a thiscall method that
// ignores this).
// FUNCTION: LEGORACERS2 0x4b9900
void __stdcall FUN_004b9900(int* p_out, int p_value)
{
	if (p_out) {
		*p_out = p_value;
	}
}
