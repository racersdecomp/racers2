#include "platform.h"

#include "maths.h"

#include "objectlist.h"
#include "stubs.h"

#include <windows.h>

// 0x4e7ac0 / 0x4e7ad0: compiler-generated dynamic initialiser (a float global at 0x6843a8 set to
// pi + pi, from a header shared by many units).

// GLOBAL: LEGORACERS2 0x6843ac
unsigned short g_fpuControlWord;

// Set when the error message box was answered with OK.
// GLOBAL: LEGORACERS2 0x6843b0
int g_unk0x6843b0;

// FUNCTION: LEGORACERS2 0x4e7ae0
void cObjectList::FUN_004e7ae0(int* p_frame)
{
	if (!FUN_0049a760()->VTable0x14()) {
		gpControlInterface->m_unk0x18 = *p_frame;
	}
}

// FUNCTION: LEGORACERS2 0x4e7b10
void FUN_004e7b10()
{
	unsigned short cw;

	__asm {
		finit
		fstcw cw
		mov ax, cw
		and ax, 0xfcff
		mov cw, ax
		fldcw cw
		fwait
	}
}

// FUNCTION: LEGORACERS2 0x4e7b30
void FUN_004e7b30()
{
	__asm fstcw g_fpuControlWord
}

// FUNCTION: LEGORACERS2 0x4e7b40
void FUN_004e7b40()
{
	__asm fldcw g_fpuControlWord
}

// FUNCTION: LEGORACERS2 0x4e7b50
void FUN_004e7b50(const char* p_message)
{
	g_unk0x6843b0 = MessageBoxA(NULL, p_message, "Error", MB_OKCANCEL | MB_ICONINFORMATION | MB_SYSTEMMODAL | MB_SETFOREGROUND) == IDOK;
}

// FUNCTION: LEGORACERS2 0x4e7b80
void FUN_004e7b80()
{
	__asm int 3
}

// FUNCTION: LEGORACERS2 0x4e7b90
void* FUN_004e7b90(unsigned int p_size, unsigned int p_align)
{
	return (void*) (((unsigned int) GlobalAlloc(GMEM_ZEROINIT, p_size + p_align) + p_align - 1) & ~(p_align - 1));
}
