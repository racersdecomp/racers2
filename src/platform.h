#ifndef PLATFORM_H
#define PLATFORM_H

// Platform helpers (0x4e7ac0 - 0x4e7baf): FPU control, message box, breakpoint, aligned allocation.

void InitFpu();                                             // reset the FPU to 24-bit precision
void SaveFpuControlWord();
void RestoreFpuControlWord();
void ShowErrorBox(const char* p_message);                  // MessageBoxA titled "Error"
void BreakIntoDebugger();                                  // int 3
void* AllocAligned(unsigned int p_size, unsigned int p_align); // zeroed GlobalAlloc; p_align a power of 2
void DebugOutput(const char* p_text); // STAND-IN (op290): OutputDebugStringA; discarded by the linker

extern unsigned short g_fpuControlWord;
extern int g_messageBoxOk;

#endif // PLATFORM_H
